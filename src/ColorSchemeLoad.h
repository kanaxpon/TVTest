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


#ifndef TVTEST_COLOR_SCHEME_LOAD_H
#define TVTEST_COLOR_SCHEME_LOAD_H
#include "ColorSchemeFallback.h"
#include "ColorSchemeSettings.h"
#include "SettingsParsing.h"
#include <array>

namespace TVTest::ColorSchemeData
{
// Borrowed views of the caller's original arrays. No alternative owned state.
template<typename Color, typename Fill>
struct StateView
{
	std::span<Color, NUM_COLORS> Colors;
	std::bitset<NUM_COLORS> &Loaded;
	std::span<Fill, NUM_GRADIENTS> Fills;
	std::span<Theme::BorderType, NUM_BORDERS> BorderTypes;
};

// CColorScheme::SetDefault values only: deliberately retain Loaded/name/path.
// The caller resets its existing Base enum to Dark, as the original does.
template<typename Color, typename Fill, typename Converter>
void SetDefaultValues(StateView<Color, Fill> State, Converter Convert)
{
	for (std::size_t i = 0; i < std::size(Colors); ++i)
		State.Colors[i] = Convert(Colors[i].DefaultColor);
	for (std::size_t i = 0; i < std::size(Gradients); ++i) {
		State.Fills[i].Type = Theme::FillType::Gradient;
		State.Fills[i].Gradient.Type = Theme::GradientType::Normal;
		State.Fills[i].Gradient.Direction = Gradients[i].Direction;
	}
	for (std::size_t i = 0; i < std::size(Borders); ++i)
		State.BorderTypes[i] = CustomDefaultBorders[i];
}

// Name/Base and required-section validation precede this original Load order.
// Get(section, key) returns optional text, borrowed until the next Get. It
// preserves exact outer-quote handling and missing vs empty values. No trim.
// Load keeps previous colors except where the original overwrites them. It is
// NOT SetDefault. Exceptions propagate and may leave partially updated state.
template<typename Color, typename Fill, typename Getter, typename Converter, typename Mixer,
	typename Equal = Theme::Detail::AsciiThemeNameEqual>
void LoadValues(StateView<Color, Fill> State, bool Light, Getter Get, Converter Convert, Mixer Mix, Equal Equals = {})
{
	State.Loaded.reset();
	for (std::size_t i = 0; i < std::size(Colors); ++i) {
		if (const auto text = Get(std::wstring_view(L"ColorScheme"), std::wstring(Colors[i].pszText))) {
			if (const auto color = SettingsParsing::ParseColor(text->substr(0, 7))) {
				const auto packed = std::uint32_t(color->Red) | (std::uint32_t(color->Green) << 8) | (std::uint32_t(color->Blue) << 16);
				State.Colors[i] = Convert(packed);
				State.Loaded.set(i);
			}
		}
	}
	ApplyGradientColorFallbacks(State.Colors, State.Loaded, State.Fills);
	ApplyColorFallbacks(State.Colors, State.Loaded, Mix);
	LoadFillSettings(State.Fills, [&](const std::wstring &key) { return Get(std::wstring_view(L"ColorScheme"), key); }, Equals);
	ApplyGradientInheritance(State.Colors, State.Loaded, State.Fills);
	std::array<bool, NUM_BORDERS> borderLoaded{};
	for (std::size_t i = 0; i < std::size(Borders); ++i) {
		State.BorderTypes[i] = Borders[i].DefaultType;
		if (const auto text = Get(std::wstring_view(L"Style"), std::wstring(Borders[i].pszText))) {
			if (const auto type = Theme::ParseBorderType(text->substr(0, 127), Equals)) {
				State.BorderTypes[i] = *type;
				borderLoaded[i] = true;
			}
		}
	}
	ApplyBorderInheritance(State.Colors, State.Loaded, State.BorderTypes, std::span<const bool, NUM_BORDERS>(borderLoaded));
	ApplyBaseColorFallbacks(State.Colors, State.Loaded, Light, Convert);
}
}
#endif
