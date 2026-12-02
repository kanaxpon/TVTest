// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_THEME_FONT_H
#define TVTEST_MACOS_THEME_FONT_H
#include <CoreText/CoreText.h>
#include "../../StyleFont.h"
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
// Apply original point/unit scaling to the shared request, once (DPI includes
// the intended physical scale; no backing multiplier is applied here).
// Initial GDI negative EM-height/default charset/precision/pitch/quality only.
// Positive cell heights, decorations, width/rotation and other GDI constraints
// are rejected rather than silently dropped. Does not mutate Font.
CTFontRef CreateThemeFont(const Style::Font &Font, int DPI, std::error_code &Error,
	bool ScaleFont = true);
}
#endif
