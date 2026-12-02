// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_THEME_FONT_H
#define TVTEST_MACOS_THEME_FONT_H
#include <CoreText/CoreText.h>
#include <string_view>
#include <system_error>
namespace TVTest::MacOS
{
// Create-owned font; caller releases it. Size is physical pixels, like the
// text renderer. No default family or silent replacement for missing fonts.
// Initial supported GDI weights: 0 (family default), 400 (normal), 700 (bold), with italic.
// Other weights/aliases and per-glyph fallback parity remain unverified.
CTFontRef CreateThemeFont(std::u16string_view Family, CGFloat PixelSize, int Weight,
	bool Italic, std::error_code &Error);
}
#endif
