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


#ifndef TVTEST_COLOR_SCHEME_FALLBACK_H
#define TVTEST_COLOR_SCHEME_FALLBACK_H
#include "ColorSchemeData.h"
#include <bitset>
#include <span>

namespace TVTest::ColorSchemeData
{
struct ColorCopy { int To, From; };
struct ColorMix { int To, From1, From2; };
inline constexpr ColorCopy ColorMap[] = {
#include "ColorSchemeColorMap.inc"
};
inline constexpr ColorMix MixMap[] = {
#include "ColorSchemeMixMap.inc"
};

// First fallback phase: copy an explicit gradient color1 into missing color2.
// Keep the original Normal reset, loaded flags and no-reset behavior elsewhere.
template<typename Color, typename Fill>
void ApplyGradientColorFallbacks(std::span<Color, NUM_COLORS> Colors,
	std::bitset<NUM_COLORS> &Loaded, std::span<Fill, NUM_GRADIENTS> Fills)
{
	for (std::size_t i = 0; i < std::size(Gradients); ++i) {
		const auto &gradient = Gradients[i];
		if (gradient.Color1 >= 0 && Loaded.test(gradient.Color1) && !Loaded.test(gradient.Color2)) {
			Colors[gradient.Color2] = Colors[gradient.Color1];
			Loaded.set(gradient.Color2);
			Fills[i].Gradient.Type = Theme::GradientType::Normal;
		}
	}
}

// CColorScheme::Load's ordered copy phase followed by its mixed-color phase.
// Newly loaded flags are visible to later rows; explicit destinations win.
// This does not reset colors/flags, fill gradient color2, or apply later maps.
// Windows supplies its original COLORREF MixColor; pixel users supply Theme's.
template<typename Color, typename Mixer>
void ApplyColorFallbacks(std::span<Color, NUM_COLORS> Colors,
	std::bitset<NUM_COLORS> &Loaded, Mixer Mix)
{
	for (const auto map : ColorMap) {
		if (!Loaded.test(map.To) && Loaded.test(map.From)) {
			Colors[map.To] = Colors[map.From];
			Loaded.set(map.To);
		}
	}
	for (const auto map : MixMap) {
		if (!Loaded.test(map.To) && Loaded.test(map.From1) && Loaded.test(map.From2)) {
			Colors[map.To] = Mix(Colors[map.From1], Colors[map.From2]);
			Loaded.set(map.To);
		}
	}
}
}
#endif
