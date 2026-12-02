// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/ThemeDraw.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

namespace {
namespace Theme = TVTest::Theme;
namespace MacOS = TVTest::MacOS;
using Color = Theme::ThemeColor;
constexpr int Width = 240, Height = 60;

bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}

struct Bitmap
{
	std::vector<unsigned char> Bytes = std::vector<unsigned char>(Width * Height * 4);
	CGContextRef Context = nullptr;
	explicit Bitmap(int scale = 1)
	{
		auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
		Context = CGBitmapContextCreate(Bytes.data(), Width, Height, 8, Width * 4,
			space, kCGImageAlphaPremultipliedLast);
		CGColorSpaceRelease(space);
		CGContextTranslateCTM(Context, 0, Height);
		CGContextScaleCTM(Context, scale, -scale);
		CGContextSetShouldSmoothFonts(Context, false);
	}
	~Bitmap() { CGContextRelease(Context); }
	Bitmap(const Bitmap &) = delete;
	Bitmap &operator=(const Bitmap &) = delete;
	bool Empty() const { return std::all_of(Bytes.begin(), Bytes.end(), [](auto b) { return b == 0; }); }
	bool ClippedTo(CGRect rect) const
	{
		for (int y = 0; y < Height; ++y)
			for (int x = 0; x < Width; ++x)
				if (Bytes[(y * Width + x) * 4 + 3] && !CGRectContainsPoint(rect, CGPointMake(x + .5, y + .5)))
					return false;
		return true;
	}
};

bool TextCases(CTFontRef font)
{
	bool ok = true;
	const CGRect rect = CGRectMake(10, 10, 180, 36);
	const Theme::ForegroundStyle red(Theme::FillStyle(Theme::SolidStyle(Color(255, 0, 0, 0))));
	Bitmap first, second(2);
	CGContextSetTextMatrix(first.Context, CGAffineTransformMake(2, 0, 0, 3, 5, 7));
	CGContextSetTextPosition(first.Context, 11, 13);
	const auto matrix = CGContextGetTextMatrix(first.Context);
	const auto transform = CGContextGetCTM(first.Context);
	const auto clip = CGContextGetClipBoundingBox(first.Context);
	ok &= Check(MacOS::DrawThemeTextPixels(first.Context, rect, 1, red, font, u"TVTest & 日本語"), "Text rejected");
	ok &= Check(!first.Empty() && first.ClippedTo(rect), "Text empty or outside rectangle");
	ok &= Check(CGAffineTransformEqualToTransform(CGContextGetTextMatrix(first.Context), matrix)
		&& CGPointEqualToPoint(CGContextGetTextPosition(first.Context), CGPointMake(11, 13))
		&& CGAffineTransformEqualToTransform(CGContextGetCTM(first.Context), transform)
		&& CGRectEqualToRect(CGContextGetClipBoundingBox(first.Context), clip), "Text changed caller state");
	ok &= Check(MacOS::DrawThemeTextPixels(second.Context, rect, 2, red, font, u"TVTest & 日本語")
		&& first.Bytes == second.Bytes, "Physical font/rectangle scaled twice");
	Bitmap opaque;
	const Theme::ForegroundStyle opaqueRed(Theme::FillStyle(Theme::SolidStyle(Color(255, 0, 0))));
	ok &= Check(MacOS::DrawThemeTextPixels(opaque.Context, rect, 1, opaqueRed, font, u"TVTest & 日本語")
		&& opaque.Bytes == first.Bytes, "Foreground alpha was not ignored");
	Bitmap prefix;
	MacOS::DrawThemeTextPixels(prefix.Context, rect, 1, red, font, u"TVTest  日本語");
	ok &= Check(prefix.Bytes != first.Bytes, "Ampersand interpreted as mnemonic");
	Bitmap nul;
	const char16_t terminated[] = {u'A', 0, 0xd800};
	MacOS::DrawThemeTextPixels(nul.Context, rect, 1, red, font, {terminated, 3});
	Bitmap plain;
	MacOS::DrawThemeTextPixels(plain.Context, rect, 1, red, font, u"A");
	ok &= Check(nul.Bytes == plain.Bytes, "Text did not stop at NUL");
	Bitmap gradient, solid;
	Theme::GradientStyle gradientStyle(Theme::GradientType::Glossy, Theme::GradientDirection::Vert,
		Color(255, 0, 0, 0), Color(0, 0, 255, 0));
	const Theme::ForegroundStyle mixed(Theme::FillStyle(Theme::SolidStyle(Color(128, 0, 127))));
	MacOS::DrawThemeTextPixels(gradient.Context, rect, 1, Theme::ForegroundStyle(Theme::FillStyle(gradientStyle)), font, u"ABC");
	MacOS::DrawThemeTextPixels(solid.Context, rect, 1, mixed, font, u"ABC");
	ok &= Check(!gradient.Empty() && gradient.Bytes == solid.Bytes, "Foreground mix differs from original 128:127");
	Bitmap centered;
	MacOS::DrawThemeTextPixels(centered.Context, rect, 1, red, font, u"A", {true, false});
	ok &= Check(!centered.Empty() && centered.Bytes != plain.Bytes && centered.ClippedTo(rect), "Horizontal center failed");
	Bitmap clipped, ellipsis;
	const auto narrow = CGRectMake(10, 10, 55, 36);
	MacOS::DrawThemeTextPixels(clipped.Context, narrow, 1, red, font, u"ABCDEFGHIJKLMNOPQRSTUVWXYZ", {false, false});
	MacOS::DrawThemeTextPixels(ellipsis.Context, narrow, 1, red, font, u"ABCDEFGHIJKLMNOPQRSTUVWXYZ");
	ok &= Check(!clipped.Empty() && !ellipsis.Empty() && clipped.Bytes != ellipsis.Bytes
		&& clipped.ClippedTo(narrow) && ellipsis.ClippedTo(narrow), "Ellipsis missing or escaped clip");
	Bitmap noOp;
	ok &= Check(MacOS::DrawThemeTextPixels(noOp.Context, rect, 1, {}, nullptr, u"unused") && noOp.Empty(), "None drew text");
	ok &= Check(MacOS::DrawThemeTextPixels(noOp.Context, rect, 1, red, font, u"") && noOp.Empty(), "Empty text drew pixels");
	Theme::ForegroundStyle invalid = red;
	invalid.Fill.Type = static_cast<Theme::FillType>(99);
	ok &= Check(!MacOS::DrawThemeTextPixels(noOp.Context, rect, 1, invalid, font, u"A"), "Unknown fill accepted");
	for (const auto text : {std::u16string_view(u"a\nb"), std::u16string_view(u"a\tb"), std::u16string_view(u"\u2028")})
		ok &= Check(!MacOS::DrawThemeTextPixels(noOp.Context, rect, 1, red, font, text), "Unsupported control accepted");
	for (const char16_t ch : {char16_t(0xd800), char16_t(0xdc00)})
		ok &= Check(!MacOS::DrawThemeTextPixels(noOp.Context, rect, 1, red, font, {&ch, 1}), "Malformed UTF-16 accepted");
	ok &= Check(!MacOS::DrawThemeTextPixels(nullptr, rect, 1, red, font, u"A")
		&& !MacOS::DrawThemeTextPixels(noOp.Context, rect, 1, red, nullptr, u"A")
		&& !MacOS::DrawThemeTextPixels(noOp.Context, rect, 2, red, font, u"A")
		&& !MacOS::DrawThemeTextPixels(noOp.Context, CGRectMake(0, 0, -1, 10), 1, red, font, u"A")
		&& !MacOS::DrawThemeTextPixels(noOp.Context, CGRectMake(NAN, 0, 10, 10), 1, red, font, u"A")
		&& noOp.Empty(), "Invalid text inputs changed bitmap");
	return ok;
}
}

int main()
{
	const auto font = CTFontCreateWithName(CFSTR("Helvetica"), 18, nullptr);
	if (!font)
		return 1;
	const bool ok = TextCases(font);
	CFRelease(font);
	return ok ? 0 : 1;
}
