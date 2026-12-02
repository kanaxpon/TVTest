// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/ThemeFont.h"
#include "Platform/macOS/ThemeDraw.h"
#include <memory>
#include <type_traits>
#include <iostream>
#include <cmath>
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
	if (!ok) std::cerr << "Theme font selection/traits/substitution differ\n";
	return ok ? 0 : 1;
}
