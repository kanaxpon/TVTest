// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/ThemeFont.h"
#include "Platform/macOS/ThemeDraw.h"
#include <memory>
#include <type_traits>
#include <iostream>
#include <cmath>
#include <limits>
int main()
{
	using namespace TVTest::MacOS;
	using Font = std::unique_ptr<std::remove_pointer_t<CTFontRef>, decltype(&CFRelease)>;
	bool ok = true;
	std::error_code error;
	for (int weight : {0, 400, 700}) for (bool italic : {false,true}) {
		Font font(CreateThemeFont(u"Arial", 18, weight, italic, error), CFRelease);
		ok &= font && !error;
		if (font) {
			const auto traits = CTFontGetSymbolicTraits(font.get());
			ok &= CTFontGetSize(font.get()) == 18 && bool(traits & kCTFontBoldTrait) == (weight == 700)
				&& bool(traits & kCTFontItalicTrait) == italic;
			ThemeTextMetrics metrics;
			ok &= MeasureThemeTextPixels(font.get(), u"TVTest 日本語", &metrics) && metrics.Width > 0;
		}
	}
	Font missing(CreateThemeFont(u"TVTest-Missing-Family-53927", 18, 400, false, error), CFRelease);
	ok &= !missing && error == std::errc::not_supported;
	Font unsupported(CreateThemeFont(u"Arial", 18, 500, false, error), CFRelease);
	ok &= !unsupported && error == std::errc::not_supported;
	for (auto family : {std::u16string_view(), std::u16string_view(u"A\0B", 3)}) {
		Font font(CreateThemeFont(family, 18, 400, false, error), CFRelease);
		ok &= !font && error == std::errc::invalid_argument;
	}
	const char16_t invalid[] = {0xd800};
	Font malformed(CreateThemeFont({invalid,1}, 18, 400, false, error), CFRelease);
	ok &= !malformed && error == std::errc::invalid_argument;
	for (CGFloat size : {0.0, -1.0, static_cast<double>(NAN)}) {
		Font font(CreateThemeFont(u"Arial", size, 400, false, error), CFRelease);
		ok &= !font && error == std::errc::invalid_argument;
	}
	TVTest::Style::Font settings;
	TVTest::Style::AssignFontFace(settings.LogFont,std::u16string_view(u"Arial"),true);
	settings.LogFont.lfHeight = -16;
	settings.Size = TVTest::Style::IntValue(12,TVTest::Style::UnitType::Point);
	for (int dpi : {96,192}) {
		Font selected(CreateThemeFont(settings,dpi,error),CFRelease);
		ok &= selected && !error && CTFontGetSize(selected.get()) == dpi / 6;
	}
	Font noScale(CreateThemeFont(settings,192,error,false),CFRelease);
	ok &= noScale && CTFontGetSize(noScale.get()) == 16;
	settings.Size = TVTest::Style::IntValue();
	Font rawHeight(CreateThemeFont(settings,192,error),CFRelease);
	ok &= rawHeight && CTFontGetSize(rawHeight.get()) == 16;
	settings.Size = TVTest::Style::IntValue(0,TVTest::Style::UnitType::Point);
	Font zeroSize(CreateThemeFont(settings,96,error),CFRelease);
	ok &= zeroSize && CTFontGetSize(zeroSize.get()) == 16;
	settings.Size = TVTest::Style::IntValue();
	settings.Size = TVTest::Style::IntValue(32,TVTest::Style::UnitType::PhysicalPixel);
	Font physical(CreateThemeFont(settings,192,error),CFRelease);
	ok &= physical && CTFontGetSize(physical.get()) == 32;
	settings.Size = TVTest::Style::IntValue(-12,TVTest::Style::UnitType::Point);
	Font flippedCell(CreateThemeFont(settings,192,error),CFRelease);
	ok &= !flippedCell && error == std::errc::not_supported;
	settings.Size = TVTest::Style::IntValue();
	const auto valid = settings;
	for (int constraint = 0; constraint < 7; ++constraint) {
		settings = valid;
		switch (constraint) {
		case 0: settings.LogFont.lfHeight = 16; break;
		case 1: settings.LogFont.lfWidth = 3; break;
		case 2: settings.LogFont.lfUnderline = 1; break;
		case 3: settings.LogFont.lfStrikeOut = 1; break;
		case 4: settings.LogFont.lfOrientation = 10; break;
		case 5: settings.LogFont.lfCharSet = 2; break;
		case 6: settings.LogFont.lfQuality = 5; break;
		}
		Font rejected(CreateThemeFont(settings,96,error),CFRelease);
		ok &= !rejected && error == std::errc::not_supported;
	}
	settings = valid;
	settings.LogFont.lfHeight = (std::numeric_limits<int>::min)();
	Font tooLarge(CreateThemeFont(settings,96,error),CFRelease);
	ok &= !tooLarge && error == std::errc::result_out_of_range;
	Font badDpi(CreateThemeFont(valid,0,error),CFRelease);
	ok &= !badDpi && error == std::errc::invalid_argument;
	if (!ok) std::cerr << "Theme font selection/traits/substitution differ\n";
	return ok ? 0 : 1;
}
