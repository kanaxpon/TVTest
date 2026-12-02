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


#ifndef TVTEST_COLOR_SCHEME_STYLE_H
#define TVTEST_COLOR_SCHEME_STYLE_H
#include "ColorSchemeData.h"
#include <span>

namespace TVTest::ColorSchemeData
{
// Resolve the original CColorScheme getters from final arrays, without caching.
// Invalid index/null output leaves output unchanged. Convert uses the caller's
// existing color representation. No-color metadata retains transparent defaults.
template<typename Color, typename Fill, typename Converter>
bool GetGradientStyle(std::span<const Color, NUM_COLORS> Values,
	std::span<const Fill, NUM_GRADIENTS> Fills, int Index, Theme::GradientStyle *Style, Converter Convert)
{
	if (Index < 0 || Index >= NUM_GRADIENTS || !Style)
		return false;
	Style->Type = Fills[Index].Gradient.Type;
	Style->Direction = Fills[Index].Gradient.Direction;
	const auto &info = Gradients[Index];
	Style->Color1 = info.Color1 >= 0 ? Convert(Values[info.Color1]) : Theme::ThemeColor();
	Style->Color2 = info.Color1 >= 0 ? Convert(Values[info.Color2]) : Theme::ThemeColor();
	return true;
}

template<typename Color, typename Fill, typename Converter>
bool GetFillStyle(std::span<const Color, NUM_COLORS> Values,
	std::span<const Fill, NUM_GRADIENTS> Fills, int Index, Theme::FillStyle *Style, Converter Convert)
{
	if (Index < 0 || Index >= NUM_GRADIENTS || !Style)
		return false;
	Style->Type = Fills[Index].Type;
	// Preserve the original getter: Solid.Color is caller-owned and untouched.
	GetGradientStyle(Values, Fills, Index, &Style->Gradient, Convert);
	return true;
}

template<typename Color, typename Converter>
bool GetBorderStyle(std::span<const Color, NUM_COLORS> Values,
	std::span<const Theme::BorderType, NUM_BORDERS> Types, int Index, Theme::BorderStyle *Style, Converter Convert)
{
	if (Index < 0 || Index >= NUM_BORDERS || !Style)
		return false;
	Style->Type = Types[Index];
	const int color = Borders[Index].Color;
	Style->Color = color >= 0 ? Convert(Values[color]) : Theme::ThemeColor();
	// Border widths, like the original getter, remain caller-owned.
	return true;
}
}
#endif
