/*
  TVTest
  Copyright(c) 2008-2020 DBCTRADO

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/


#ifndef TVTEST_COLOR_SCHEME_DATA_H
#define TVTEST_COLOR_SCHEME_DATA_H
#include "ThemeStyle.h"
#include <cstdint>
#include <iterator>

namespace TVTest::ColorSchemeData
{
enum {
#include "ColorSchemeColors.inc"
};
enum {
#include "ColorSchemeGradients.inc"
};
enum {
#include "ColorSchemeBorders.inc"
};

// Preserve COLORREF's packed 0x00BBGGRR metadata and invalid-light sentinel.
// These are stored table values, not a replacement for ThemeColor pixels.
inline constexpr std::uint32_t InvalidColor = 0xffffffffU;
constexpr std::uint32_t PackRGB(std::uint32_t Hex)
{
	return ((Hex >> 16) & 0xff) | (Hex & 0xff00) | ((Hex & 0xff) << 16);
}

// COLORREF byte extraction; metadata sentinels must be handled before use.
inline Theme::ThemeColor ToThemeColor(std::uint32_t Packed)
{
	return Theme::ThemeColor(Packed & 255, (Packed >> 8) & 255, (Packed >> 16) & 255);
}

template<typename Color>
struct BasicColorInfo
{
	Color DefaultColor;
	Color DefaultLightColor;
	const wchar_t *pszText;
	const wchar_t *pszName;
};
using ColorInfo = BasicColorInfo<std::uint32_t>;
struct GradientInfo
{
	const wchar_t *pszText;
	Theme::GradientDirection Direction;
	bool fEnableDirection;
	int Color1;
	int Color2;
};
struct BorderInfo
{
	const wchar_t *pszText;
	Theme::BorderType DefaultType;
	int Color;
};

inline constexpr ColorInfo Colors[] = {
#include "ColorSchemeColorInfo.inc"
};
inline constexpr GradientInfo Gradients[] = {
#include "ColorSchemeGradientInfo.inc"
};
inline constexpr BorderInfo Borders[] = {
#include "ColorSchemeBorderInfo.inc"
};
inline constexpr Theme::BorderType CustomDefaultBorders[] = {
#include "ColorSchemeCustomBorders.inc"
};
static_assert(std::size(Colors) == NUM_COLORS);
static_assert(std::size(Gradients) == NUM_GRADIENTS);
static_assert(std::size(Borders) == NUM_BORDERS);
static_assert(std::size(CustomDefaultBorders) == NUM_BORDERS);
}
#endif
