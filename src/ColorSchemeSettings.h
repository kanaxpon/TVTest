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


#ifndef TVTEST_COLOR_SCHEME_SETTINGS_H
#define TVTEST_COLOR_SCHEME_SETTINGS_H
#include "ColorSchemeData.h"
#include "ThemeParsing.h"
#include <span>
#include <string>

namespace TVTest::ColorSchemeData
{
// Bool is an adapter to the caller's existing Dark/Light enum, not a new enum.
template<typename CharT, typename Equal = Theme::Detail::AsciiThemeNameEqual>
std::optional<bool> ParseLightBase(std::basic_string_view<CharT> Text, Equal Equals = {})
{
	if (Equals(Text, std::wstring_view(L"dark")))
		return false;
	if (Equals(Text, std::wstring_view(L"light")))
		return true;
	return std::nullopt;
}

// Caller has selected ColorScheme. Get(wstring key) returns an optional text
// view (borrowed until the next Get), distinguishing absence from empty/invalid.
// Reset only the original fill settings; retain colors and all unrelated state.
// Values use CColorScheme's 127-character limit and no whitespace trimming.
// Windows supplies its original lstrcmpi comparator.
template<typename Fill, typename Getter, typename Equal = Theme::Detail::AsciiThemeNameEqual>
void LoadFillSettings(std::span<Fill, NUM_GRADIENTS> Fills, Getter Get, Equal Equals = {})
{
	for (std::size_t i = 0; i < std::size(Gradients); ++i) {
		const auto read = [&](const wchar_t *suffix) {
			std::wstring key(Gradients[i].pszText);
			key += suffix;
			return Get(key);
		};
		const int inherit = i == GRADIENT_TITLEBARICON ? GRADIENT_TITLEBARBACK
			: i == GRADIENT_SIDEBARCHECKBACK ? GRADIENT_SIDEBARBACK : -1;
		Fills[i].Type = Theme::FillType::Gradient;
		if (const auto value = read(L"Style")) {
			if (const auto parsed = Theme::ParseFillType(value->substr(0, 127), Equals))
				Fills[i].Type = *parsed;
		}
		Fills[i].Gradient.Type = Theme::GradientType::Normal;
		if (const auto value = read(L"Gradient")) {
			if (const auto parsed = Theme::ParseGradientType(value->substr(0, 127), Equals))
				Fills[i].Gradient.Type = *parsed;
		} else if (inherit >= 0) {
			Fills[i].Gradient.Type = Fills[inherit].Gradient.Type;
		}
		Fills[i].Gradient.Direction = Gradients[i].Direction;
		if (const auto value = read(L"GradientDirection")) {
			if (const auto parsed = Theme::ParseGradientDirection(value->substr(0, 127), Equals))
				Fills[i].Gradient.Direction = *parsed;
		} else if (inherit >= 0) {
			Fills[i].Gradient.Direction = Fills[inherit].Gradient.Direction;
		}
	}
}
}
#endif
