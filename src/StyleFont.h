// SPDX-License-Identifier: GPL-2.0-or-later
// Font type from Style.h, Copyright(c) 2008-2020 DBCTRADO.
#ifndef TVTEST_STYLE_FONT_H
#define TVTEST_STYLE_FONT_H
#include "StyleValue.h"
#include <cstdint>
#include <cstddef>
#include <iterator>
#include <cstring>
#include <algorithm>
#include <string_view>
#ifdef _WIN32
#include <windows.h>
namespace TVTest { bool CompareLogFont(const LOGFONT *, const LOGFONT *); }
#endif
namespace TVTest::Style
{
#ifdef _WIN32
using FontDescription = LOGFONT;
#else
// Data required by the original font settings. Not a Win32 API/ABI shim;
// OS font creation is kept in the CoreText boundary.
struct FontDescription
{
	std::int32_t lfHeight = 0, lfWidth = 0, lfEscapement = 0, lfOrientation = 0, lfWeight = 0;
	std::uint8_t lfItalic = 0, lfUnderline = 0, lfStrikeOut = 0, lfCharSet = 0;
	std::uint8_t lfOutPrecision = 0, lfClipPrecision = 0, lfQuality = 0, lfPitchAndFamily = 0;
	char16_t lfFaceName[32]{};
};
static_assert(offsetof(FontDescription, lfFaceName) == 28);
#endif
// Original Settings/StyleUtil face initialization. Legacy Name preserves
// width, weight and italic; primary Font resets them. Height always survives.
// Face must not alias the destination buffer; copy at most 31 code units.
template<typename CharT>
void AssignFontFace(FontDescription &Font, std::basic_string_view<CharT> Face, bool Primary)
{
#ifdef _WIN32
	static_assert(DEFAULT_CHARSET == 1 && DRAFT_QUALITY == 1 && FW_NORMAL == 400);
	static_assert(OUT_DEFAULT_PRECIS == 0 && CLIP_DEFAULT_PRECIS == 0 && (DEFAULT_PITCH | FF_DONTCARE) == 0);
#endif
	const auto count = (std::min)(Face.size(), std::size(Font.lfFaceName) - 1);
	std::copy_n(Face.begin(), count, Font.lfFaceName);
	Font.lfFaceName[count] = 0;
	Font.lfEscapement = 0; Font.lfOrientation = 0;
	Font.lfUnderline = 0; Font.lfStrikeOut = 0;
	Font.lfCharSet = 1;
	Font.lfOutPrecision = 0; Font.lfClipPrecision = 0;
	Font.lfQuality = 1; Font.lfPitchAndFamily = 0;
	if (Primary) { Font.lfWidth = 0; Font.lfWeight = 400; Font.lfItalic = 0; }
}
struct Font
{
	FontDescription LogFont {};
	IntValue Size;
	Font() = default;
	Font(const FontDescription &lf, int s, UnitType u = UnitType::Point)
		: LogFont(lf), Size(s, u) {}
	bool operator==(const Font &o) const {
#ifdef _WIN32
		return CompareLogFont(&LogFont, &o.LogFont) && Size == o.Size;
#else
		const auto end = std::find(std::begin(LogFont.lfFaceName), std::end(LogFont.lfFaceName), char16_t(0));
		const auto otherEnd = std::find(std::begin(o.LogFont.lfFaceName), std::end(o.LogFont.lfFaceName), char16_t(0));
		return std::memcmp(&LogFont, &o.LogFont, 28) == 0 && Size == o.Size
			&& std::equal(std::begin(LogFont.lfFaceName), end, std::begin(o.LogFont.lfFaceName), otherEnd);
#endif
	}
};
}
#endif
