// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/ThemeDraw.h"
#include "StyleScaling.h"
#include <array>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace TVTest;
using Color = Theme::ThemeColor;
using Direction = Theme::GradientDirection;
using Kind = Theme::GradientType;

bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}

class Bitmap
{
public:
	Bitmap(int width, int height, int scale)
		: m_Width(width * scale), m_Scale(scale), m_Bytes(m_Width * height * scale * 4)
	{
		const auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
		if (!space)
			throw std::runtime_error("Cannot create bitmap color space");
		m_Context = CGBitmapContextCreate(m_Bytes.data(), m_Width, height * scale, 8, m_Width * 4,
			space, static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast)
				| static_cast<CGBitmapInfo>(kCGBitmapByteOrder32Big));
		CGColorSpaceRelease(space);
		if (!m_Context)
			throw std::runtime_error("Cannot create bitmap context");
		// Bitmap storage is top-down; supply the same y-down logical coordinate
		// system that the eventual flipped AppKit view will provide.
		CGContextTranslateCTM(m_Context, 0, height * scale);
		CGContextScaleCTM(m_Context, scale, -scale);
	}
	~Bitmap() { CGContextRelease(m_Context); }
	Bitmap(const Bitmap &) = delete;
	Bitmap &operator=(const Bitmap &) = delete;
	CGContextRef Context() const { return m_Context; }
	const std::vector<std::uint8_t> &Bytes() const { return m_Bytes; }
	Color Pixel(int x, int y) const
	{
		return DevicePixel(x * m_Scale + m_Scale / 2, y * m_Scale + m_Scale / 2);
	}
	Color DevicePixel(int x, int y) const
	{
		const auto offset = (y * m_Width + x) * 4;
		return Color(m_Bytes.at(offset), m_Bytes.at(offset + 1), m_Bytes.at(offset + 2), m_Bytes.at(offset + 3));
	}
private:
	int m_Width, m_Scale;
	std::vector<std::uint8_t> m_Bytes;
	CGContextRef m_Context = nullptr;
};

bool DrawingAtScale(int scale)
{
	bool ok = true;
	const Color red(255, 0, 0), blue(0, 0, 255);
	for (auto direction : {Direction::Horz, Direction::Vert, Direction::HorzMirror, Direction::VertMirror}) {
		Bitmap bitmap(16, 16, scale);
		const CGRect rect = CGRectMake(2, 2, 10, 10);
		Theme::GradientStyle gradient(Kind::Normal, direction, red, blue);
		ok &= Check(MacOS::DrawTheme(bitmap.Context(), rect, gradient), "Normal gradient rejected");
		ok &= Check(bitmap.Pixel(0, 0).Alpha == 0 && bitmap.Pixel(13, 13).Alpha == 0, "Gradient escaped rectangle");
		const bool horizontal = direction == Direction::Horz || direction == Direction::HorzMirror;
		const auto first = bitmap.Pixel(horizontal ? 2 : 6, horizontal ? 6 : 2);
		const auto last = bitmap.Pixel(horizontal ? 11 : 6, horizontal ? 6 : 11);
		ok &= Check(first.Red > first.Blue && first.Alpha == 255, "Gradient first endpoint reversed");
		if (direction == Direction::Horz || direction == Direction::Vert)
			ok &= Check(last.Blue > last.Red, "Gradient last endpoint reversed");
		else {
			const auto middle = bitmap.Pixel(6, 6);
			ok &= Check(last.Red > last.Blue && middle.Blue > middle.Red, "Mirror gradient center/edge differs");
		}
	}
	Bitmap solid(8, 8, scale);
	ok &= Check(MacOS::DrawTheme(solid.Context(), CGRectMake(2, 2, 3, 3), Theme::SolidStyle(Color(20, 40, 60, 0))),
		"Solid style rejected");
	ok &= Check(solid.Pixel(3, 3) == Color(20, 40, 60), "Solid must ignore style alpha like GDI Fill");
	for (auto direction : {Direction::Horz, Direction::Vert, Direction::HorzMirror, Direction::VertMirror}) {
		Bitmap narrow(8, 8, scale);
		const bool horizontal = direction == Direction::Horz || direction == Direction::HorzMirror;
		ok &= Check(MacOS::DrawTheme(narrow.Context(), CGRectMake(2, 2, horizontal ? 1 : 4, horizontal ? 4 : 1),
			Theme::GradientStyle(Kind::Normal, direction, red, blue)), "Narrow gradient rejected");
		ok &= Check(narrow.Pixel(2, 2) == Color(128, 0, 127), "One-pixel MixColor fallback differs");
	}
	Bitmap odd(10, 4, scale);
	ok &= Check(MacOS::DrawTheme(odd.Context(), CGRectMake(2, 0, 5, 4),
		Theme::GradientStyle(Kind::Normal, Direction::HorzMirror, red, blue)), "Odd mirror rejected");
	ok &= Check(odd.Pixel(3, 1).Blue > odd.Pixel(3, 1).Red
		&& odd.Pixel(4, 1).Blue > odd.Pixel(4, 1).Red, "Mirror division ignored logical integer midpoint");

	Bitmap clipped(8, 8, scale);
	auto context = clipped.Context();
	CGContextSetRGBFillColor(context, 0, 1, 0, 1);
	CGContextClipToRect(context, CGRectMake(1, 1, 5, 5));
	const auto transform = CGContextGetCTM(context);
	const auto clip = CGContextGetClipBoundingBox(context);
	ok &= Check(MacOS::DrawTheme(context, CGRectMake(0, 0, 8, 8),
		Theme::GradientStyle(Kind::Normal, Direction::Horz, red, blue)), "Clipped gradient rejected");
	ok &= Check(CGAffineTransformEqualToTransform(transform, CGContextGetCTM(context))
		&& CGRectEqualToRect(clip, CGContextGetClipBoundingBox(context)), "Drawing changed caller CTM/clip");
	CGContextFillRect(context, CGRectMake(2, 2, 1, 1));
	ok &= Check(clipped.Pixel(2, 2) == Color(0, 255, 0) && clipped.Pixel(0, 0).Alpha == 0,
		"Drawing changed caller fill color or clip");
	return ok;
}

bool PhysicalPixels()
{
	bool ok = true;
	const Theme::GradientStyle mirror(Kind::Normal, Direction::HorzMirror, Color(255, 0, 0), Color(0, 0, 255));
	for (auto direction : {Direction::Horz, Direction::Vert, Direction::HorzMirror, Direction::VertMirror}) {
		const Theme::GradientStyle style(Kind::Normal, direction, Color(255, 0, 0), Color(0, 0, 255));
		Bitmap one(16, 16, 1), two(16, 16, 2);
		const CGRect pixels = CGRectMake(2, 2, 5, 7);
		const auto transform = CGContextGetCTM(two.Context());
		ok &= Check(MacOS::DrawThemePixels(one.Context(), pixels, 1, style)
			&& MacOS::DrawThemePixels(two.Context(), pixels, 2, style), "Physical gradient drawing failed");
		for (int y = 0; y < 12; ++y)
			for (int x = 0; x < 12; ++x)
				ok &= Check(one.DevicePixel(x, y) == two.DevicePixel(x, y), "Physical pixel geometry depends on backing scale");
		ok &= Check(CGAffineTransformEqualToTransform(transform, CGContextGetCTM(two.Context())), "Pixel adapter leaked CTM");
	}
	const CGRect pixels = CGRectMake(2, 2, 5, 7);
	Bitmap narrow(8, 8, 2);
	const Theme::GradientStyle gradient(Kind::Normal, Direction::Horz, Color(255, 0, 0), Color(0, 0, 255));
	ok &= Check(MacOS::DrawThemePixels(narrow.Context(), CGRectMake(4, 4, 1, 4), 2, gradient), "1-device-pixel gradient failed");
	ok &= Check(narrow.DevicePixel(4, 4) == Color(128, 0, 127) && narrow.DevicePixel(5, 4).Alpha == 0,
		"Physical-pixel fallback expanded to a logical point");
	const auto width = TVTest::Style::ToPhysicalPixels(TVTest::Style::IntValue(4), 192);
	Bitmap layout(8, 8, 2);
	ok &= Check(width && MacOS::DrawThemePixels(layout.Context(), CGRectMake(0, 0, *width, 4), 2,
		Theme::SolidStyle(Color(10, 20, 30))), "Scaled Style to drawing integration failed");
	ok &= Check(layout.DevicePixel(7, 1) == Color(10, 20, 30) && layout.DevicePixel(8, 1).Alpha == 0,
		"Style DPI/backing scale applied twice");
	const auto original = layout.Bytes();
	for (CGFloat scale : {CGFloat{0}, CGFloat{-1}, CGFloat{1}, std::numeric_limits<CGFloat>::infinity()})
		ok &= Check(!MacOS::DrawThemePixels(layout.Context(), pixels, scale, mirror), "Invalid/mismatched backing scale accepted");
	ok &= Check(!MacOS::DrawThemePixels(layout.Context(), CGRectMake(0.5, 0, 4, 4), 2, mirror), "Fractional pixel rectangle accepted");
	CGContextTranslateCTM(layout.Context(), 0.25, 0);
	ok &= Check(!MacOS::DrawThemePixels(layout.Context(), pixels, 2, mirror), "Fractional device translation accepted");
	ok &= Check(layout.Bytes() == original, "Rejected pixel adapter modified pixels");
	Bitmap transformed(8, 8, 2);
	const auto empty = transformed.Bytes();
	for (auto change : {CGAffineTransformMakeRotation(0.3), CGAffineTransformMakeScale(1.5, 1),
		CGAffineTransformMake(1, 0.25, 0, 1, 0, 0)}) {
		CGContextSaveGState(transformed.Context());
		CGContextConcatCTM(transformed.Context(), change);
		ok &= Check(!MacOS::DrawThemePixels(transformed.Context(), pixels, 2, mirror), "Non-pixel-aligned transform accepted");
		CGContextRestoreGState(transformed.Context());
	}
	ok &= Check(transformed.Bytes() == empty, "Rejected transform modified pixels");
	return ok;
}

bool RejectionAndRotation()
{
	bool ok = true;
	Bitmap bitmap(8, 8, 1);
	const auto empty = bitmap.Bytes();
	Theme::GradientStyle gradient(Kind::Glossy, Direction::Horz, Color(255, 0, 0), Color(0, 0, 255));
	ok &= Check(!MacOS::DrawTheme(bitmap.Context(), CGRectMake(0, 0, 8, 8), gradient), "Glossy falsely supported");
	gradient.Type = Kind::Interlaced;
	ok &= Check(!MacOS::DrawTheme(bitmap.Context(), CGRectMake(0, 0, 8, 8), gradient), "Interlaced falsely supported");
	gradient.Type = Kind::Normal;
	gradient.Color1.Alpha = 128;
	ok &= Check(!MacOS::DrawTheme(bitmap.Context(), CGRectMake(0, 0, 8, 8), gradient), "Alpha gradient falsely supported");
	gradient.Color1.Alpha = 255;
	gradient.Direction = static_cast<Direction>(99);
	ok &= Check(!MacOS::DrawTheme(bitmap.Context(), CGRectMake(0, 0, 8, 8), gradient), "Invalid direction accepted");
	gradient.Direction = Direction::Horz;
	for (auto rect : {CGRectMake(0, 0, 0, 8), CGRectMake(0, 0, -1, 8),
		CGRectMake(std::numeric_limits<double>::quiet_NaN(), 0, 8, 8),
		CGRectMake(0, 0, std::numeric_limits<double>::infinity(), 8)})
		ok &= Check(!MacOS::DrawTheme(bitmap.Context(), rect, gradient), "Invalid rectangle accepted");
	ok &= Check(!MacOS::DrawTheme(nullptr, CGRectMake(0, 0, 8, 8), gradient), "Null context accepted");
	ok &= Check(bitmap.Bytes() == empty, "Rejected drawing modified pixels");
	const auto original = gradient;
	gradient.Rotate(Theme::GradientStyle::RotateType::Left);
	ok &= Check(gradient.Direction == Direction::Vert && gradient.Color1 == original.Color2,
		"Original gradient rotation not reused");
	for (int i = 0; i < 3; ++i)
		gradient.Rotate(Theme::GradientStyle::RotateType::Left);
	ok &= Check(gradient == original, "Four rotations failed to restore style");
	return ok;
}
}

int main()
{
	try {
		bool ok = DrawingAtScale(1);
		ok &= DrawingAtScale(2);
		ok &= RejectionAndRotation();
		ok &= PhysicalPixels();
		return ok ? 0 : 1;
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
