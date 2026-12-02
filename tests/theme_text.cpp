// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/ThemeDraw.h"
#include "Platform/macOS/ThemeInput.h"
#include "text_reference_samples.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <type_traits>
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
	Bitmap taller;
	MacOS::DrawThemeTextPixels(taller.Context, CGRectMake(10, 0, 180, 56), 1, red, font, u"A");
	ok &= Check(taller.Bytes == plain.Bytes, "Vertical centering changed with an unchanged center");
	Bitmap existingClip;
	const auto smallClip = CGRectMake(12, 22, 24, 8);
	CGContextClipToRect(existingClip.Context, smallClip);
	const auto savedClip = CGContextGetClipBoundingBox(existingClip.Context);
	MacOS::DrawThemeTextPixels(existingClip.Context, rect, 1, red, font, u"ABC");
	ok &= Check(!existingClip.Empty() && existingClip.ClippedTo(smallClip)
		&& CGRectEqualToRect(savedClip, CGContextGetClipBoundingBox(existingClip.Context)), "Existing clip lost");
	Bitmap unicode;
	ok &= Check(MacOS::DrawThemeTextPixels(unicode.Context, rect, 1, red, font, u"e\u0301 \U0001f4fa")
		&& !unicode.Empty(), "Combining/supplementary text rejected");
	Bitmap clipped, ellipsis;
	const auto narrow = CGRectMake(10, 10, 55, 36);
	MacOS::DrawThemeTextPixels(clipped.Context, narrow, 1, red, font, u"ABCDEFGHIJKLMNOPQRSTUVWXYZ", {false, false});
	MacOS::DrawThemeTextPixels(ellipsis.Context, narrow, 1, red, font, u"ABCDEFGHIJKLMNOPQRSTUVWXYZ");
	ok &= Check(!clipped.Empty() && !ellipsis.Empty() && clipped.Bytes != ellipsis.Bytes
		&& clipped.ClippedTo(narrow) && ellipsis.ClippedTo(narrow), "Ellipsis missing or escaped clip");
	for (auto sample : {std::u16string_view(u"ABCDE"), std::u16string_view(u"e\u0301ABCDE"),
		std::u16string_view(u"\U0001f4faABCDE")}) {
		Bitmap actual, expected;
		const auto tiny = CGRectMake(10, 10, 20, 36);
		std::u16string minimum(sample.substr(0, sample[0] == u'A' ? 1 : 2));
		minimum += u"...";
		ok &= Check(MacOS::DrawThemeTextPixels(actual.Context, tiny, 1, red, font, sample)
			&& MacOS::DrawThemeTextPixels(expected.Context, tiny, 1, red, font, minimum, {false, false})
			&& !actual.Empty() && actual.Bytes == expected.Bytes, "Minimum ellipsis split a cluster or lost the prefix");
	}
	Bitmap periods, expectedPeriods;
	MacOS::ThemeTextMetrics periodsMetrics;
	ok &= Check(MacOS::MeasureThemeTextPixels(font, u"ABC...", &periodsMetrics), "Period reference measure failed");
	const auto periodRect = CGRectMake(10, 10, std::ceil(periodsMetrics.Width), 36);
	MacOS::DrawThemeTextPixels(periods.Context, periodRect, 1, red, font, u"ABCDEFGHIJKLMNOPQRSTUVWXYZ");
	MacOS::DrawThemeTextPixels(expectedPeriods.Context, periodRect, 1, red, font, u"ABC...", {false, false});
	ok &= Check(!periods.Empty() && periods.Bytes == expectedPeriods.Bytes, "End ellipsis does not use three periods");
	Bitmap noOp;
	ok &= Check(MacOS::DrawThemeTextPixels(noOp.Context, rect, 1, {}, nullptr, u"unused") && noOp.Empty(), "None drew text");
	ok &= Check(MacOS::DrawThemeTextPixels(noOp.Context, rect, 1, red, font, u"") && noOp.Empty(), "Empty text drew pixels");
	Theme::ForegroundStyle invalid = red;
	invalid.Fill.Type = static_cast<Theme::FillType>(99);
	ok &= Check(!MacOS::DrawThemeTextPixels(noOp.Context, rect, 1, invalid, font, u"A"), "Unknown fill accepted");
	for (const auto text : {std::u16string_view(u"a\nb"), std::u16string_view(u"a\tb"),
		std::u16string_view(u"\u0090"), std::u16string_view(u"\u2028")})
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

bool Measurements(CTFontRef font)
{
	bool ok = true;
	MacOS::ThemeTextMetrics metrics{123, 4, 5, 6};
	ok &= Check(MacOS::MeasureThemeTextPixels(font, u"M", &metrics), "Measurement failed");
	const UniChar character = 'M';
	CGGlyph glyph = 0;
	CGSize advance{};
	ok &= Check(CTFontGetGlyphsForCharacters(font, &character, &glyph, 1), "Reference glyph missing");
	CTFontGetAdvancesForGlyphs(font, kCTFontOrientationHorizontal, &glyph, &advance, 1);
	ok &= Check(std::abs(metrics.Width - advance.width) < 0.000001 && metrics.Ascent > 0
		&& metrics.Descent >= 0 && std::isfinite(metrics.Leading), "Measured width differs from native glyph advance");
	for (auto text : TextReferenceSamples)
		ok &= Check(MacOS::MeasureThemeTextPixels(font, text, &metrics) && metrics.Width > 0, "Sample measurement failed");
	ok &= Check(MacOS::MeasureThemeTextPixels(font, u"", &metrics) && metrics.Width == 0
		&& metrics.Ascent == 0 && metrics.Descent == 0 && metrics.Leading == 0, "Empty measurement differs");
	const char16_t nul[] = {u'M', 0, 0xd800};
	ok &= Check(MacOS::MeasureThemeTextPixels(font, {nul, 3}, &metrics)
		&& std::abs(metrics.Width - advance.width) < 0.000001, "Measured NUL rule differs");
	metrics = {123, 4, 5, 6};
	const char16_t invalid[] = {0xd800};
	ok &= Check(!MacOS::MeasureThemeTextPixels(font, {invalid, 1}, &metrics)
		&& !MacOS::MeasureThemeTextPixels(font, u"a\nb", &metrics)
		&& !MacOS::MeasureThemeTextPixels(nullptr, u"M", &metrics)
		&& !MacOS::MeasureThemeTextPixels(font, u"M", nullptr)
		&& metrics.Width == 123 && metrics.Ascent == 4 && metrics.Descent == 5 && metrics.Leading == 6,
		"Failed measurement changed output");
	return ok;
}

bool MetricReference(const char *path)
{
	const auto font = CTFontCreateWithName(CFSTR("Arial"), 18, nullptr);
	if (!font) return false;
	const std::unique_ptr<std::remove_pointer_t<CTFontRef>, decltype(&CFRelease)> owned(font, CFRelease);
	const auto name = CTFontCopyPostScriptName(font);
	if (!name) return false;
	const std::unique_ptr<std::remove_pointer_t<CFStringRef>, decltype(&CFRelease)> ownedName(name, CFRelease);
	char actual[256]{};
	if (!CFStringGetCString(name, actual, sizeof(actual), kCFStringEncodingUTF8)) return false;
	std::ofstream output(path);
	output << "# requested=Arial; size=18 physical pixels; actual-postscript=" << actual << '\n';
	output << "case\twidth\tascent\tdescent\tleading\tinput_utf16\n";
	output << std::setprecision(17);
	int index = 0;
	for (auto text : TextReferenceSamples) {
		MacOS::ThemeTextMetrics metrics;
		if (!MacOS::MeasureThemeTextPixels(font, text, &metrics)) return false;
		output << index++ << '\t' << metrics.Width << '\t' << metrics.Ascent << '\t'
			<< metrics.Descent << '\t' << metrics.Leading << '\t';
		output << std::hex << std::setfill('0');
		for (char16_t ch : text) output << std::setw(4) << static_cast<unsigned>(ch);
		output << std::dec << '\n';
	}
	output.flush();
	return static_cast<bool>(output);
}

bool ThemeFiles(const std::filesystem::path &directory, CTFontRef font)
{
	namespace D = TVTest::ColorSchemeData;
	bool ok = true;
	int count = 0;
	for (const auto &entry : std::filesystem::directory_iterator(directory)) {
		if (entry.path().extension() != ".httheme")
			continue;
		std::array<Color, D::NUM_COLORS> colors;
		std::array<Theme::FillStyle, D::NUM_GRADIENTS> fills;
		std::array<Theme::BorderType, D::NUM_BORDERS> borders;
		std::bitset<D::NUM_COLORS> loaded;
		D::StateView<Color, Theme::FillStyle> state{colors, loaded, fills, borders};
		D::SetDefaultValues(state, D::ToThemeColor);
		std::u16string name;
		bool light = false;
		std::filesystem::path loadedPath;
		std::error_code error;
		if (!MacOS::ReadColorSchemeFile(entry.path(), state, name, light, loadedPath, error))
			return Check(false, "Text theme file load failed");
		const auto color = colors[D::COLOR_STATUSTEXT];
		if (entry.path().filename() == "Classic.httheme")
			ok &= Check(color == Color(0x33, 0x33, 0x33), "Classic text color changed");
		const Theme::ForegroundStyle foreground(Theme::FillStyle(Theme::SolidStyle{color}));
		Bitmap reference, doubled(2);
		const auto rect = CGRectMake(10, 10, 180, 36);
		ok &= Check(MacOS::DrawThemeTextPixels(reference.Context, rect, 1, foreground, font, u"TVTest 日本語")
			&& MacOS::DrawThemeTextPixels(doubled.Context, rect, 2, foreground, font, u"TVTest 日本語")
			&& !reference.Empty() && reference.Bytes == doubled.Bytes, "File text differs across backing scales");
		bool foundOpaque = false;
		for (std::size_t i = 0; i < reference.Bytes.size(); i += 4) {
			if (reference.Bytes[i + 3] == 255) {
				foundOpaque = true;
				ok &= Check(reference.Bytes[i] == color.Red && reference.Bytes[i + 1] == color.Green
					&& reference.Bytes[i + 2] == color.Blue, "Loaded text RGB changed");
			}
		}
		ok &= Check(foundOpaque, "Loaded text has no opaque glyph pixels");
		++count;
	}
	return Check(count == 21, "Expected 21 text themes") && ok;
}
}

int main(int argc, char **argv)
{
	if (argc != 3)
		return 2;
	const auto font = CTFontCreateWithName(CFSTR("Helvetica"), 18, nullptr);
	if (!font)
		return 1;
	bool ok = TextCases(font);
	ok &= Measurements(font);
	ok &= MetricReference(argv[2]);
	ok &= ThemeFiles(argv[1], font);
	CFRelease(font);
	return ok ? 0 : 1;
}
