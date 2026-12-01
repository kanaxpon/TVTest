// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/ThemeDraw.h"
#include "StyleScaling.h"
#include <array>
#include <cstdint>
#include <cstdlib>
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

bool BorderDrawing()
{
	using Type = Theme::BorderType;
	bool ok = true;
	const Color base(128, 128, 128, 0), highlight(172, 172, 172), shadow(80, 80, 80);
	ok &= Check(Theme::RGBIntensity(Color(255, 0, 0)) == 76
		&& Theme::GetHighlightColor(Color(255, 0, 0)) == Color(255, 73, 73)
		&& Theme::GetShadowColor(Color(255, 0, 0)) == Color(134, 0, 0), "Original border color formula differs");
	for (auto type : {Type::Solid, Type::Sunken, Type::Raised}) {
		Theme::BorderStyle style(type, base);
		Bitmap one(16, 16, 1), two(16, 16, 2);
		auto first = CGRectMake(2, 2, 7, 6), second = first;
		const auto transform = CGContextGetCTM(two.Context());
		ok &= Check(MacOS::DrawThemeBorderPixels(one.Context(), &first, 1, style, 96)
			&& MacOS::DrawThemeBorderPixels(two.Context(), &second, 2, style, 96), "1px border rejected");
		ok &= Check(CGRectEqualToRect(first, CGRectMake(3, 3, 5, 4)) && CGRectEqualToRect(first, second),
			"Border interior differs");
		for (int y = 0; y < 12; ++y)
			for (int x = 0; x < 12; ++x)
				ok &= Check(one.DevicePixel(x, y) == two.DevicePixel(x, y), "Border changed with backing scale");
		const Color plain(128, 128, 128);
		const auto topLeft = type == Type::Solid ? plain : type == Type::Sunken ? shadow : highlight;
		const auto bottomRight = type == Type::Solid ? plain : type == Type::Sunken ? highlight : shadow;
		ok &= Check(one.DevicePixel(2, 2) == topLeft && one.DevicePixel(8, 7) == bottomRight,
			"Border bevel colors differ");
		ok &= Check(one.DevicePixel(8, 2) == (type == Type::Solid ? plain : shadow)
			&& one.DevicePixel(2, 7) == (type == Type::Solid ? plain : shadow), "1px GDI corner ownership differs");
		ok &= Check(one.DevicePixel(3, 3).Alpha == 0 && one.DevicePixel(1, 1).Alpha == 0,
			"Border overwrote interior or outside area");
		ok &= Check(CGAffineTransformEqualToTransform(transform, CGContextGetCTM(two.Context())), "Border leaked CTM");
	}
	for (int scale : {1, 2}) {
		Bitmap wide(16, 16, scale);
		Theme::BorderStyle style(Type::Raised, base);
		using Value = TVTest::Style::IntValue;
		using Unit = TVTest::Style::UnitType;
		style.Width.Left = Value(2, Unit::PhysicalPixel);
		style.Width.Top = Value(1, Unit::PhysicalPixel);
		style.Width.Right = Value(3, Unit::PhysicalPixel);
		style.Width.Bottom = Value(2, Unit::PhysicalPixel);
		auto rect = CGRectMake(2, 2, 10, 8);
		CGContextSetRGBFillColor(wide.Context(), 0, 1, 0, 1);
		CGContextClipToRect(wide.Context(), CGRectMake(0, 0, 14, 14));
		const auto clip = CGContextGetClipBoundingBox(wide.Context());
		ok &= Check(MacOS::DrawThemeBorderPixels(wide.Context(), &rect, scale, style, 192)
			&& CGRectEqualToRect(rect, CGRectMake(4, 3, 5, 5)), "Mixed physical widths were scaled again");
		ok &= Check(wide.DevicePixel(11, 2) == highlight && wide.DevicePixel(2, 9) == shadow
			&& wide.DevicePixel(2, 4) == highlight && wide.DevicePixel(11, 4) == shadow,
			"Variable border order/corners differ");
		ok &= Check(wide.DevicePixel(5, 4).Alpha == 0, "Wide border filled interior");
		ok &= Check(CGRectEqualToRect(clip, CGContextGetClipBoundingBox(wide.Context())), "Border leaked clipping");
		CGContextFillRect(wide.Context(), CGRectMake(0, 0, 1, 1));
		ok &= Check(wide.DevicePixel(0, 0) == Color(0, 255, 0), "Border leaked fill state");
		Bitmap scaled(16, 16, scale);
		style.Width = Theme::BorderWidth(1);
		rect = CGRectMake(2, 2, 10, 8);
		ok &= Check(MacOS::DrawThemeBorderPixels(scaled.Context(), &rect, scale, style, 192)
			&& CGRectEqualToRect(rect, CGRectMake(4, 4, 6, 4)), "Logical border DPI conversion differs");
		ok &= Check(scaled.DevicePixel(3, 4) == highlight && scaled.DevicePixel(4, 4).Alpha == 0,
			"Logical border DPI/backing scale applied twice");
	}
	return ok;
}

bool BorderValidation()
{
	using Type = Theme::BorderType;
	using Value = TVTest::Style::IntValue;
	using Unit = TVTest::Style::UnitType;
	bool ok = true;
	Bitmap bitmap(12, 12, 2);
	const auto original = bitmap.Bytes();
	const auto outer = CGRectMake(2, 2, 4, 3);
	auto rect = outer;
	Theme::BorderStyle style(Type::None, Color(128, 128, 128));
	ok &= Check(MacOS::DrawThemeBorderPixels(bitmap.Context(), &rect, 2, style, 0)
		&& CGRectEqualToRect(rect, outer) && bitmap.Bytes() == original, "None border is not a no-op");
	style.Type = Type::Solid;
	ok &= Check(!MacOS::DrawThemeBorderPixels(bitmap.Context(), nullptr, 2, style, 96)
		&& !MacOS::DrawThemeBorderPixels(nullptr, &rect, 2, style, 96), "Null border target accepted");
	style.Width = Theme::BorderWidth(0);
	ok &= Check(MacOS::DrawThemeBorderPixels(bitmap.Context(), &rect, 2, style, 96)
		&& CGRectEqualToRect(rect, outer) && bitmap.Bytes() == original, "Zero-width border modified output");
	style.Width.Left = Value(-1);
	ok &= Check(!MacOS::DrawThemeBorderPixels(bitmap.Context(), &rect, 2, style, 96), "Negative border accepted");
	style.Width.Left = Value{};
	ok &= Check(!MacOS::DrawThemeBorderPixels(bitmap.Context(), &rect, 2, style, 96), "Undefined width unit accepted");
	style.Width.Left = Value((std::numeric_limits<int>::max)());
	ok &= Check(!MacOS::DrawThemeBorderPixels(bitmap.Context(), &rect, 2, style, (std::numeric_limits<int>::max)()),
		"Border scaling overflow accepted");
	style.Width = Theme::BorderWidth(1);
	ok &= Check(!MacOS::DrawThemeBorderPixels(bitmap.Context(), &rect, 2, style, 0), "Invalid border DPI accepted");
	ok &= Check(!MacOS::DrawThemeBorderPixels(bitmap.Context(), &rect, 1, style, 96), "Wrong border backing scale accepted");
	style.Type = static_cast<Type>(99);
	ok &= Check(!MacOS::DrawThemeBorderPixels(bitmap.Context(), &rect, 2, style, 96), "Unknown border type accepted");
	ok &= Check(CGRectEqualToRect(rect, outer) && bitmap.Bytes() == original, "Rejected border changed output");
	style.Type = Type::Sunken;
	style.Width.Left = Value(3, Unit::PhysicalPixel);
	style.Width.Top = Value(5, Unit::PhysicalPixel);
	style.Width.Right = Value(6, Unit::PhysicalPixel);
	style.Width.Bottom = Value(4, Unit::PhysicalPixel);
	ok &= Check(MacOS::DrawThemeBorderPixels(bitmap.Context(), &rect, 2, style, 96), "Oversized border rejected");
	ok &= Check(rect.origin.x == 5 && rect.origin.y == 7 && rect.size.width == -5 && rect.size.height == -6,
		"Oversized border did not preserve SubtractBorderRect interior");
	ok &= Check(bitmap.DevicePixel(2, 2) == Color(80, 80, 80) && bitmap.DevicePixel(1, 2).Alpha == 0
		&& bitmap.DevicePixel(6, 2).Alpha == 0, "Oversized border escaped outer rectangle");
	return ok;
}

bool BackgroundDrawing()
{
	bool ok = true;
	const Theme::FillStyle solid(Theme::SolidStyle(Color(10, 30, 50, 0)));
	for (int scale : {1, 2}) {
		Bitmap bitmap(16, 16, scale);
		Theme::BackgroundStyle style(solid, Theme::BorderStyle(Theme::BorderType::Raised, Color(128, 128, 128)));
		auto rect = CGRectMake(2, 2, 10, 8);
		const auto transform = CGContextGetCTM(bitmap.Context());
		CGContextSetRGBFillColor(bitmap.Context(), 0, 1, 0, 1);
		CGContextClipToRect(bitmap.Context(), CGRectMake(0, 0, 14, 14));
		const auto clip = CGContextGetClipBoundingBox(bitmap.Context());
		ok &= Check(MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, scale, style, 192)
			&& CGRectEqualToRect(rect, CGRectMake(4, 4, 6, 4)), "Background border/DPI interior differs");
		ok &= Check(bitmap.DevicePixel(2, 2) == Color(172, 172, 172)
			&& bitmap.DevicePixel(11, 9) == Color(80, 80, 80), "Fill overwrote background border");
		ok &= Check(bitmap.DevicePixel(4, 4) == Color(10, 30, 50)
			&& bitmap.DevicePixel(9, 7) == Color(10, 30, 50), "Solid interior fill missing");
		ok &= Check(bitmap.DevicePixel(1, 1).Alpha == 0, "Background escaped outer rectangle");
		ok &= Check(CGAffineTransformEqualToTransform(transform, CGContextGetCTM(bitmap.Context())), "Background leaked CTM");
		ok &= Check(CGRectEqualToRect(clip, CGContextGetClipBoundingBox(bitmap.Context())), "Background leaked clip");
		CGContextFillRect(bitmap.Context(), CGRectMake(0, 0, 1, 1));
		ok &= Check(bitmap.DevicePixel(0, 0) == Color(0, 255, 0), "Background leaked fill state");
		Bitmap gradient(16, 16, scale);
		style.Fill = Theme::FillStyle(Theme::GradientStyle(Kind::Normal, Direction::Vert, Color(255, 0, 0), Color(0, 0, 255)));
		rect = CGRectMake(2, 2, 10, 8);
		ok &= Check(MacOS::DrawThemeBackgroundPixels(gradient.Context(), &rect, scale, style, 192), "Gradient background rejected");
		ok &= Check(gradient.DevicePixel(4, 4).Red > gradient.DevicePixel(4, 4).Blue
			&& gradient.DevicePixel(4, 7).Blue > gradient.DevicePixel(4, 7).Red, "Gradient not placed inside border");
		ok &= Check(gradient.DevicePixel(2, 2) == Color(172, 172, 172), "Gradient covered border");
		Bitmap borderOnly(16, 16, scale);
		style.Fill = Theme::FillStyle();
		rect = CGRectMake(2, 2, 10, 8);
		ok &= Check(MacOS::DrawThemeBackgroundPixels(borderOnly.Context(), &rect, scale, style, 96)
			&& borderOnly.DevicePixel(3, 3).Alpha == 0, "None fill changed border interior");
		Bitmap fillOnly(16, 16, scale);
		style.Border.Type = Theme::BorderType::None;
		style.Fill = solid;
		rect = CGRectMake(2, 2, 10, 8);
		ok &= Check(MacOS::DrawThemeBackgroundPixels(fillOnly.Context(), &rect, scale, style, 0)
			&& CGRectEqualToRect(rect, CGRectMake(2, 2, 10, 8))
			&& fillOnly.DevicePixel(2, 2) == Color(10, 30, 50), "Border-free background inset the fill");
	}
	return ok;
}

bool BackgroundValidation()
{
	bool ok = true;
	Bitmap bitmap(12, 12, 2);
	const auto empty = bitmap.Bytes();
	const auto outer = CGRectMake(2, 2, 6, 6);
	auto rect = outer;
	Theme::BackgroundStyle style;
	ok &= Check(!MacOS::DrawThemeBackgroundPixels(nullptr, &rect, 2, style, 96)
		&& !MacOS::DrawThemeBackgroundPixels(bitmap.Context(), nullptr, 2, style, 96), "Null background target accepted");
	ok &= Check(MacOS::DrawThemePixels(bitmap.Context(), outer, 2, style.Fill) && bitmap.Bytes() == empty,
		"Direct None fill modified pixels");
	ok &= Check(MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, 2, style, 0)
		&& bitmap.Bytes() == empty && CGRectEqualToRect(rect, outer), "Empty background is not a no-op");
	style.Border = Theme::BorderStyle(Theme::BorderType::Solid, Color(128, 128, 128));
	style.Fill = Theme::FillStyle(Theme::GradientStyle(Kind::Glossy, Direction::Horz, Color(255, 0, 0), Color(0, 0, 255)));
	for (auto type : {static_cast<Kind>(-1), static_cast<Kind>(99)}) {
		style.Fill.Gradient.Type = type;
		ok &= Check(!MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, 2, style, 96), "Unsupported background falsely succeeded");
	}
	style.Fill.Gradient.Type = Kind::Normal;

	style.Fill.Gradient.Direction = static_cast<Direction>(99);
	ok &= Check(!MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, 2, style, 96), "Unknown fill direction accepted");
	style.Fill.Type = static_cast<Theme::FillType>(99);
	ok &= Check(!MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, 2, style, 96), "Unknown fill type accepted");
	ok &= Check(bitmap.Bytes() == empty && CGRectEqualToRect(rect, outer), "Rejected fill left a partial border");
	style.Fill = Theme::FillStyle(Theme::SolidStyle(Color(0, 255, 0)));
	style.Border.Width.Top = TVTest::Style::IntValue(-1);
	ok &= Check(!MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, 2, style, 96)
		&& bitmap.Bytes() == empty && CGRectEqualToRect(rect, outer), "Rejected border still filled background");
	style.Border.Width = Theme::BorderWidth(10);
	ok &= Check(MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, 2, style, 96)
		&& rect.size.width == -14 && rect.size.height == -14, "Empty interior did not retain border result");
	ok &= Check(bitmap.DevicePixel(1, 1).Alpha == 0 && bitmap.DevicePixel(2, 2) == Color(128, 128, 128),
		"Empty interior fill drew a normalized inverted rectangle");
	return ok;
}

bool GlossyDrawing()
{
	bool ok = true;
	const Color red(255, 0, 0), blue(0, 0, 255);
	for (auto direction : {Direction::Horz, Direction::Vert, Direction::HorzMirror, Direction::VertMirror}) {
		const bool horizontal = direction == Direction::Horz || direction == Direction::HorzMirror;
		const bool mirror = direction == Direction::HorzMirror || direction == Direction::VertMirror;
		const Theme::GradientStyle style(Kind::Glossy, direction, red, blue);
		for (int extent : {1, 2, 3, 7, 8}) {
			Bitmap one(16, 16, 1), two(16, 16, 2), reference(16, 16, 1);
			const auto rect = CGRectMake(2, 2, horizontal ? extent : 4, horizontal ? 4 : extent);
			ok &= Check(MacOS::DrawThemePixels(one.Context(), rect, 1, style)
				&& MacOS::DrawThemePixels(two.Context(), rect, 2, style), "Glossy pixel gradient rejected");
			// Independent red/blue fixtures for the default white highlights.
			// Test geometry against existing Normal drawing, not a GDI golden image.
			const Color highlightStart(255, 96, 96);
			const Color highlightEnd = mirror ? Color(48, 48, 255) : Color(151, 48, 151);
			const Color center = mirror ? blue : Color(128, 0, 127);
			const Color end = mirror ? red : blue;
			auto first = rect, second = rect;
			const int firstSize = extent / 2;
			if (horizontal) {
				first.size.width = firstSize;
				second.origin.x += firstSize;
				second.size.width -= firstSize;
			} else {
				first.size.height = firstSize;
				second.origin.y += firstSize;
				second.size.height -= firstSize;
			}
			const auto plain = horizontal ? Direction::Horz : Direction::Vert;
			if (firstSize > 0)
				ok &= Check(MacOS::DrawThemePixels(reference.Context(), first, 1,
					Theme::GradientStyle(Kind::Normal, plain, highlightStart, highlightEnd)), "Glossy reference first half failed");
			ok &= Check(MacOS::DrawThemePixels(reference.Context(), second, 1,
				Theme::GradientStyle(Kind::Normal, plain, center, end)), "Glossy reference second half failed");
			ok &= Check(one.Bytes() == reference.Bytes(), "Glossy half geometry or highlight colors differ");
			for (int y = 0; y < 16; ++y)
				for (int x = 0; x < 16; ++x)
					ok &= Check(one.DevicePixel(x, y) == two.DevicePixel(x, y), "Glossy changed with backing scale");
			if (extent <= 2) {
				const auto sample = one.DevicePixel(horizontal ? 2 + extent - 1 : 3, horizontal ? 3 : 2 + extent - 1);
				ok &= Check(sample == (mirror ? Color(127, 0, 128) : Color(64, 0, 190)),
					"Glossy narrow second-half midpoint differs");
				if (extent == 2)
					ok &= Check(one.DevicePixel(2, 2) == (mirror ? Color(151, 72, 175) : Color(203, 72, 123)),
						"Glossy narrow highlight midpoint differs");
			}
			Bitmap alpha(16, 16, 1);
			auto transparent = style;
			transparent.Color1.Alpha = 0;
			transparent.Color2.Alpha = 128;
			ok &= Check(MacOS::DrawThemePixels(alpha.Context(), rect, 1, transparent)
				&& alpha.Bytes() == one.Bytes(), "Glossy must ignore input alpha like the COLORREF path");
		}
		for (int scale : {1, 2}) {
			Bitmap negative(16, 16, scale);
			CGContextTranslateCTM(negative.Context(), 6.0 / scale, 6.0 / scale);
			// (-1 + 0) / 2 truncates toward zero: the single pixel is in the
			// highlighted first half, unlike a positive-origin narrow rectangle.
			ok &= Check(MacOS::DrawThemePixels(negative.Context(), CGRectMake(-1, -1, 1, 1), scale, style),
				"Negative-origin glossy rejected");
			ok &= Check(negative.DevicePixel(5, 5) == (mirror ? Color(151, 72, 175) : Color(203, 72, 123)),
				"Glossy split lost signed integer division");
		}
	}
	for (int scale : {1, 2}) {
		Bitmap bitmap(16, 16, scale), reference(16, 16, scale);
		Theme::BackgroundStyle style(Theme::FillStyle(Theme::GradientStyle(Kind::Glossy, Direction::Vert,
			red, blue)), Theme::BorderStyle(Theme::BorderType::Raised, Color(128, 128, 128)));
		auto rect = CGRectMake(2, 2, 10, 9), inner = rect;
		CGContextSetRGBFillColor(bitmap.Context(), 0, 1, 0, 1);
		CGContextClipToRect(bitmap.Context(), CGRectMake(0, 0, 6, 12));
		CGContextClipToRect(reference.Context(), CGRectMake(0, 0, 6, 12));
		const auto transform = CGContextGetCTM(bitmap.Context());
		const auto clip = CGContextGetClipBoundingBox(bitmap.Context());
		ok &= Check(MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, scale, style, 96), "Glossy background rejected");
		ok &= Check(MacOS::DrawThemeBorderPixels(reference.Context(), &inner, scale, style.Border, 96)
			&& MacOS::DrawThemePixels(reference.Context(), inner, scale, style.Fill.Gradient)
			&& CGRectEqualToRect(rect, inner) && bitmap.Bytes() == reference.Bytes(), "Glossy background damaged border or clip");
		ok &= Check(CGAffineTransformEqualToTransform(transform, CGContextGetCTM(bitmap.Context()))
			&& CGRectEqualToRect(clip, CGContextGetClipBoundingBox(bitmap.Context())), "Glossy leaked graphics state");
		CGContextFillRect(bitmap.Context(), CGRectMake(0, 0, 1, 1));
		ok &= Check(bitmap.DevicePixel(0, 0) == Color(0, 255, 0), "Glossy leaked fill color");
	}
	return ok;
}

bool InterlacedDrawing()
{
	bool ok = true;
	// Fixed integer RGB fixtures from DrawUtil's 255-ratio interpolation and
	// black/48 darkening; no CoreGraphics gradient interpolation is involved.
	const std::vector<Color> normal5 = {Color(255, 0, 0), Color(155, 0, 51), Color(127, 0, 128), Color(51, 0, 155), Color(0, 0, 255)};
	const std::vector<Color> mirror5 = {Color(255, 0, 0), Color(103, 0, 103), Color(0, 0, 255), Color(103, 0, 103), Color(255, 0, 0)};
	const std::vector<Color> normal4 = {Color(255, 0, 0), Color(138, 0, 69), Color(85, 0, 170), Color(0, 0, 207)};
	const std::vector<Color> mirror4 = {Color(255, 0, 0), Color(69, 0, 138), Color(85, 0, 170), Color(207, 0, 0)};
	for (auto direction : {Direction::Horz, Direction::Vert, Direction::HorzMirror, Direction::VertMirror}) {
		const bool horizontal = direction == Direction::Horz || direction == Direction::HorzMirror;
		const bool mirror = direction == Direction::HorzMirror || direction == Direction::VertMirror;
		const Theme::GradientStyle style(Kind::Interlaced, direction, Color(255, 0, 0, 0), Color(0, 0, 255, 128));
		for (int extent : {1, 2, 4, 5}) {
			Bitmap one(16, 16, 1), two(16, 16, 2);
			const auto rect = CGRectMake(3, 3, horizontal ? extent : 3, horizontal ? 3 : extent);
			ok &= Check(MacOS::DrawThemePixels(one.Context(), rect, 1, style)
				&& MacOS::DrawThemePixels(two.Context(), rect, 2, style), "Interlaced rejected");
			for (int y = 0; y < 16; ++y)
				for (int x = 0; x < 16; ++x)
					ok &= Check(one.DevicePixel(x, y) == two.DevicePixel(x, y), "Interlaced backing scale changed stripes");
			for (int pos = 0; pos < extent; ++pos) {
				const auto expected = extent == 1 ? Color(128, 0, 127) : extent == 2
					? (pos == 0 ? Color(255, 0, 0) : mirror ? Color(207, 0, 0) : Color(0, 0, 207))
					: extent == 4 ? (mirror ? mirror4 : normal4)[pos] : (mirror ? mirror5 : normal5)[pos];
				ok &= Check(one.DevicePixel(horizontal ? 3 + pos : 4, horizontal ? 4 : 3 + pos) == expected,
					"Interlaced RGB/phase fixture differs");
			}
			ok &= Check(one.DevicePixel(2, 3).Alpha == 0 && one.DevicePixel(8, 8).Alpha == 0,
				"Interlaced escaped rectangle");
		}
		for (int scale : {1, 2}) {
			Bitmap thin(16, 16, scale);
			ok &= Check(MacOS::DrawThemePixels(thin.Context(), CGRectMake(2, 2, horizontal ? 5 : 1, horizontal ? 1 : 5), scale, style),
				"Interlaced cross-axis one-pixel fallback rejected");
			for (int pos = 0; pos < 5; ++pos)
				ok &= Check(thin.DevicePixel(horizontal ? 2 + pos : 2, horizontal ? 2 : 2 + pos) == Color(128, 0, 127),
					"Interlaced cross-axis fallback drew stripes");
			Bitmap clipped(16, 16, scale);
			// Translate negative user coordinates into the visible bitmap, then
			// clip away the first stripe. Phase must remain relative to the rect.
			CGContextTranslateCTM(clipped.Context(), 6.0 / scale, 6.0 / scale);
			CGContextClipToRect(clipped.Context(), horizontal ? CGRectMake(-2.0 / scale, -6.0 / scale, 4.0 / scale, 16.0 / scale)
				: CGRectMake(-6.0 / scale, -2.0 / scale, 16.0 / scale, 4.0 / scale));
			const auto transform = CGContextGetCTM(clipped.Context());
			const auto clip = CGContextGetClipBoundingBox(clipped.Context());
			CGContextSetRGBFillColor(clipped.Context(), 0, 1, 0, 1);
			ok &= Check(MacOS::DrawThemePixels(clipped.Context(), CGRectMake(-3, -3, horizontal ? 5 : 3, horizontal ? 3 : 5), scale, style),
				"Negative-origin clipped interlaced rejected");
			for (int pos = 1; pos < 5; ++pos)
				ok &= Check(clipped.DevicePixel(horizontal ? 3 + pos : 4, horizontal ? 4 : 3 + pos) == (mirror ? mirror5 : normal5)[pos],
					"Clipping shifted interlaced phase");
			ok &= Check(CGAffineTransformEqualToTransform(transform, CGContextGetCTM(clipped.Context()))
				&& CGRectEqualToRect(clip, CGContextGetClipBoundingBox(clipped.Context())), "Interlaced leaked graphics state");
			CGContextFillRect(clipped.Context(), CGRectMake(0, 0, 1.0 / scale, 1.0 / scale));
			ok &= Check(clipped.DevicePixel(6, 6) == Color(0, 255, 0), "Interlaced leaked fill color");
		}
	}
	for (int scale : {1, 2}) {
		Bitmap background(16, 16, scale);
		Theme::BackgroundStyle style(Theme::FillStyle(Theme::GradientStyle(Kind::Interlaced, Direction::Horz,
			Color(255, 0, 0), Color(0, 0, 255))), Theme::BorderStyle(Theme::BorderType::Solid, Color(10, 20, 30)));
		auto rect = CGRectMake(2, 2, 7, 5);
		ok &= Check(MacOS::DrawThemeBackgroundPixels(background.Context(), &rect, scale, style, 96)
			&& CGRectEqualToRect(rect, CGRectMake(3, 3, 5, 3)), "Interlaced background interior differs");
		ok &= Check(background.DevicePixel(2, 2) == Color(10, 20, 30) && background.DevicePixel(4, 4) == normal5[1],
			"Interlaced background lost border or local stripe phase");
	}
	return ok;
}

bool InterlacedValidation()
{
	bool ok = true;
	Bitmap bitmap(16, 16, 1);
	const auto empty = bitmap.Bytes();
	const Theme::GradientStyle style(Kind::Interlaced, Direction::Horz, Color(200, 100, 50), Color(200, 100, 50));
	for (auto rect : {CGRectMake(0.5, 0, 4, 4), CGRectMake(0, 0, 4.5, 4),
		CGRectMake(0, 0, double((std::numeric_limits<int>::max)()) + 1, 4), CGRectMake(-1e20, 0, 4, 4),
		CGRectMake(2000000000, 0, 1e-9, 4)}) {
		ok &= Check(!MacOS::DrawTheme(bitmap.Context(), rect, style), "Unsafe interlaced coordinate accepted");
		Theme::BackgroundStyle back(Theme::FillStyle(style), Theme::BorderStyle(Theme::BorderType::Solid, Color(10, 20, 30)));
		const auto original = rect;
		ok &= Check(!MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, 1, back, 96)
			&& CGRectEqualToRect(rect, original) && bitmap.Bytes() == empty, "Invalid interlaced left partial background");
	}
	// A huge but valid extent must iterate only visible stripes; 64-bit color
	// arithmetic must also work near its far endpoint, without a huge buffer.
	const int extent = (std::numeric_limits<int>::max)();
	CGContextTranslateCTM(bitmap.Context(), -(double(extent) - 8), 0);
	ok &= Check(MacOS::DrawThemePixels(bitmap.Context(), CGRectMake(0, 2, extent, 4), 1, style),
		"Large clipped interlaced rejected");
	ok &= Check(bitmap.DevicePixel(0, 3) == Color(162, 81, 40) && bitmap.DevicePixel(1, 3) == Color(200, 100, 50)
		&& bitmap.DevicePixel(8, 3).Alpha == 0, "Large interlaced overflowed or lost stripe phase");
	return ok;
}

bool AlphaDrawing()
{
	bool ok = true;
	const auto near = [](Color actual, Color expected) {
		return std::abs(int(actual.Red) - expected.Red) <= 1 && std::abs(int(actual.Green) - expected.Green) <= 1
			&& std::abs(int(actual.Blue) - expected.Blue) <= 1 && actual.Alpha == expected.Alpha;
	};
	for (auto direction : {Direction::Horz, Direction::Vert, Direction::HorzMirror, Direction::VertMirror}) {
		const bool horizontal = direction == Direction::Horz || direction == Direction::HorzMirror;
		const bool mirror = direction == Direction::HorzMirror || direction == Direction::VertMirror;
		for (int extent : {1, 2, 4, 5}) {
			const std::vector<int> alphas = extent == 1 ? std::vector<int>{127}
				: extent == 2 ? (mirror ? std::vector<int>{127, 127} : std::vector<int>{0, 255})
				: extent == 4 ? (mirror ? std::vector<int>{0, 255, 255, 0} : std::vector<int>{0, 85, 170, 255})
				: (mirror ? std::vector<int>{0, 255, 255, 127, 0} : std::vector<int>{0, 63, 127, 191, 255});
			Bitmap one(16, 16, 1), two(16, 16, 2), varied(16, 16, 1), opaque(16, 16, 1);
			const auto rect = CGRectMake(3, 3, horizontal ? extent : 3, horizontal ? 3 : extent);
			const Theme::GradientStyle red(Kind::Normal, direction, Color(255, 0, 0, 0), Color(255, 0, 0, 255));
			for (auto *bitmap : {&one, &two})
				ok &= Check(MacOS::DrawTheme(bitmap->Context(), CGRectMake(0, 0, 16, 16), Theme::SolidStyle(Color(0, 0, 255))),
					"Alpha backdrop failed");
			ok &= Check(MacOS::DrawThemePixels(one.Context(), rect, 1, red)
				&& MacOS::DrawThemePixels(two.Context(), rect, 2, red), "Alpha Normal rejected");
			for (int pos = 0; pos < extent; ++pos) {
				const auto actual = one.DevicePixel(horizontal ? 3 + pos : 4, horizontal ? 4 : 3 + pos);
				ok &= Check(near(actual, Color(alphas[pos], 0, 255 - alphas[pos])), "Alpha endpoint/stripe fixture differs");
			}
			for (int y = 0; y < 16; ++y)
				for (int x = 0; x < 16; ++x)
					ok &= Check(one.DevicePixel(x, y) == two.DevicePixel(x, y), "Alpha changed with backing scale");
			auto style = red;
			style.Color2 = Color(0, 0, 255, 255);
			auto full = style;
			full.Color1.Alpha = 255;
			ok &= Check(MacOS::DrawThemePixels(varied.Context(), rect, 1, style)
				&& MacOS::DrawThemePixels(opaque.Context(), rect, 1, full), "RGB/alpha gradient rejected");
			for (int pos = 0; pos < extent; ++pos) {
				const int x = horizontal ? 3 + pos : 4, y = horizontal ? 4 : 3 + pos;
				// RGB interpolation remains the existing opaque path; alpha is
				// independently quantized per stripe. Bitmap bytes are premultiplied.
				auto color = opaque.DevicePixel(x, y);
				ok &= Check(near(varied.DevicePixel(x, y), Color(color.Red * alphas[pos] / 255,
					0, color.Blue * alphas[pos] / 255, alphas[pos])), "Alpha incorrectly interpolated premultiplied endpoints");
			}
		}
	}
	for (int scale : {1, 2}) {
		Bitmap bitmap(16, 16, scale);
		CGContextClipToRect(bitmap.Context(), CGRectMake(4.0 / scale, 0, 2.0 / scale, 16));
		CGContextSetAlpha(bitmap.Context(), 0.5);
		CGContextSetBlendMode(bitmap.Context(), kCGBlendModeCopy);
		CGContextSetRGBFillColor(bitmap.Context(), 0, 1, 0, 1);
		const auto transform = CGContextGetCTM(bitmap.Context());
		const auto clip = CGContextGetClipBoundingBox(bitmap.Context());
		Theme::BackgroundStyle style(Theme::FillStyle(Theme::GradientStyle(Kind::Normal, Direction::Horz,
			Color(255, 0, 0, 0), Color(255, 0, 0, 255))), Theme::BorderStyle(Theme::BorderType::None, Color()));
		auto rect = CGRectMake(3, 3, 5, 3);
		ok &= Check(MacOS::DrawThemeBackgroundPixels(bitmap.Context(), &rect, scale, style, 96)
			&& near(bitmap.DevicePixel(4, 4), Color(63, 0, 0, 63))
			&& bitmap.DevicePixel(3, 4).Alpha == 0, "Alpha clip reset stripe position or inherited global alpha");
		ok &= Check(CGAffineTransformEqualToTransform(transform, CGContextGetCTM(bitmap.Context()))
			&& CGRectEqualToRect(clip, CGContextGetClipBoundingBox(bitmap.Context())), "Alpha leaked CTM/clip");
		CGContextFillRect(bitmap.Context(), CGRectMake(4.0 / scale, 4.0 / scale, 1.0 / scale, 1.0 / scale));
		ok &= Check(near(bitmap.DevicePixel(4, 4), Color(0, 128, 0, 128)), "Alpha leaked global alpha/blend mode/fill");
		const auto before = bitmap.Bytes();
		style.Fill.Gradient.Color2.Alpha = 0;
		ok &= Check(MacOS::DrawThemePixels(bitmap.Context(), rect, scale, style.Fill)
			&& bitmap.Bytes() == before, "Zero-alpha gradient modified destination");
	}
	Bitmap invalid(16, 16, 1);
	const auto empty = invalid.Bytes();
	Theme::BackgroundStyle style(Theme::FillStyle(Theme::GradientStyle(Kind::Normal, Direction::Horz,
		Color(255, 0, 0, 0), Color(0, 0, 255))), Theme::BorderStyle(Theme::BorderType::Solid, Color(10, 20, 30)));
	auto rect = CGRectMake(0, 0, double((std::numeric_limits<int>::max)()) + 1, 4), original = rect;
	ok &= Check(!MacOS::DrawThemeBackgroundPixels(invalid.Context(), &rect, 1, style, 96)
		&& CGRectEqualToRect(rect, original) && invalid.Bytes() == empty, "Invalid alpha geometry left border");
	ok &= Check(!MacOS::DrawTheme(invalid.Context(), CGRectMake(0.5, 0, 4, 4), style.Fill.Gradient),
		"Fractional alpha stripe geometry accepted");
	Bitmap negative(16, 16, 1);
	CGContextTranslateCTM(negative.Context(), 6, 6);
	ok &= Check(MacOS::DrawThemePixels(negative.Context(), CGRectMake(-3, -3, 3, 3), 1,
		Theme::GradientStyle(Kind::Normal, Direction::HorzMirror, Color(255, 0, 0, 0), Color(255, 0, 0, 255)))
		&& negative.DevicePixel(3, 4).Alpha == 0 && negative.DevicePixel(4, 4).Alpha == 255
		&& negative.DevicePixel(5, 4).Alpha == 127, "Negative-origin alpha mirror split differs");
	Bitmap large(16, 16, 1);
	const int extent = (std::numeric_limits<int>::max)();
	CGContextTranslateCTM(large.Context(), -(double(extent) - 8), 0);
	ok &= Check(MacOS::DrawThemePixels(large.Context(), CGRectMake(0, 2, extent, 3), 1,
		Theme::GradientStyle(Kind::Normal, Direction::Horz, Color(255, 0, 0, 0), Color(255, 0, 0, 255)))
		&& large.DevicePixel(0, 3) == Color(254, 0, 0, 254)
		&& large.DevicePixel(7, 3) == Color(255, 0, 0, 255), "Large clipped alpha overflowed or lost endpoint");
	Bitmap framed(16, 16, 1);
	rect = CGRectMake(2, 2, 7, 5);
	ok &= Check(MacOS::DrawThemeBackgroundPixels(framed.Context(), &rect, 1, style, 96)
		&& CGRectEqualToRect(rect, CGRectMake(3, 3, 5, 3))
		&& framed.DevicePixel(2, 2) == Color(10, 20, 30)
		&& framed.DevicePixel(3, 4).Alpha == 0 && framed.DevicePixel(7, 4).Alpha == 255,
		"Alpha background changed border or interior endpoints");
	return ok;
}

bool RejectionAndRotation()
{
	bool ok = true;
	Bitmap bitmap(8, 8, 1);
	const auto empty = bitmap.Bytes();
	Theme::GradientStyle gradient(static_cast<Kind>(99), Direction::Horz, Color(255, 0, 0), Color(0, 0, 255));
	ok &= Check(!MacOS::DrawTheme(bitmap.Context(), CGRectMake(0, 0, 8, 8), gradient), "Unknown gradient kind accepted");
	gradient.Type = static_cast<Kind>(-1);
	ok &= Check(!MacOS::DrawTheme(bitmap.Context(), CGRectMake(0, 0, 8, 8), gradient), "Negative gradient kind accepted");
	gradient.Type = Kind::Normal;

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
		ok &= BorderDrawing();
		ok &= BorderValidation();
		ok &= BackgroundDrawing();
		ok &= BackgroundValidation();
		ok &= GlossyDrawing();
		ok &= InterlacedDrawing();
		ok &= InterlacedValidation();
		ok &= AlphaDrawing();
		return ok ? 0 : 1;
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
