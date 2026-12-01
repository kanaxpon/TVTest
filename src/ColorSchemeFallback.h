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

inline constexpr ColorCopy GradientMap[] = {
#include "ColorSchemeGradientMap.inc"
};
inline constexpr ColorCopy BorderMap[] = {
#include "ColorSchemeBorderMap.inc"
};

// Post-settings inheritance. Color1 controls the copy of both colors and the
// complete fill settings, even when destination color2 was explicitly loaded.
template<typename Color, typename Fill>
void ApplyGradientInheritance(std::span<Color, NUM_COLORS> Colors,
	std::bitset<NUM_COLORS> &Loaded, std::span<Fill, NUM_GRADIENTS> Fills)
{
	for (const auto map : GradientMap) {
		const auto &to = Gradients[map.To];
		const auto &from = Gradients[map.From];
		if (to.Color1 >= 0 && !Loaded.test(to.Color1) && Loaded.test(from.Color1)) {
			Colors[to.Color1] = Colors[from.Color1];
			Colors[to.Color2] = Colors[from.Color2];
			Loaded.set(to.Color1);
			Loaded.set(to.Color2);
			Fills[map.To] = Fills[map.From];
		}
	}
}

// Border type inheritance deliberately does NOT mark BorderLoaded. Its color
// copy is independent of the type copy, and does mark the color's Loaded flag.
template<typename Color>
void ApplyBorderInheritance(std::span<Color, NUM_COLORS> Colors,
	std::bitset<NUM_COLORS> &Loaded, std::span<Theme::BorderType, NUM_BORDERS> Types,
	std::span<const bool, NUM_BORDERS> BorderLoaded)
{
	for (const auto map : BorderMap) {
		if (!BorderLoaded[map.To] && BorderLoaded[map.From])
			Types[map.To] = Types[map.From];
		const int to = Borders[map.To].Color;
		const int from = Borders[map.From].Color;
		if (!Loaded.test(to) && Loaded.test(from)) {
			Colors[to] = Colors[from];
			Loaded.set(to);
		}
	}
}

// Final phase: only unloaded colors with a distinct, valid light default.
// Convert adapts packed COLORREF metadata to the caller's existing color type.
template<typename Color, typename Converter>
void ApplyBaseColorFallbacks(std::span<Color, NUM_COLORS> Colors,
	std::bitset<NUM_COLORS> &Loaded, bool Light, Converter Convert)
{
	for (std::size_t i = 0; i < std::size(ColorSchemeData::Colors); ++i) {
		const auto &info = ColorSchemeData::Colors[i];
		if (!Loaded.test(i) && info.DefaultColor != info.DefaultLightColor && info.DefaultLightColor != InvalidColor) {
			Colors[i] = Convert(Light ? info.DefaultLightColor : info.DefaultColor);
			Loaded.set(i);
		}
	}
}

}
#endif
