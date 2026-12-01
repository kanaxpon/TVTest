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


#ifndef TVTEST_THEME_PARSING_H
#define TVTEST_THEME_PARSING_H
#include "ThemeStyle.h"
#include <optional>
#include <string_view>

namespace TVTest::Theme
{
// Original CColorScheme names, ordered exactly as the corresponding enums.
// Wide literals also remain the source for Windows serialization.
inline constexpr const wchar_t *GradientDirectionNames[] = {
	L"horizontal", L"vertical", L"horizontal-mirror", L"vertical-mirror"};
inline constexpr const wchar_t *GradientTypeNames[] = {L"normal", L"glossy", L"interlaced"};
inline constexpr const wchar_t *FillTypeNames[] = {L"none", L"solid", L"gradient"};
inline constexpr const wchar_t *BorderTypeNames[] = {L"none", L"solid", L"sunken", L"raised"};

namespace Detail
{
struct AsciiThemeNameEqual
{
	template<typename CharT>
	bool operator()(std::basic_string_view<CharT> Text, std::wstring_view Name) const
	{
		if (Text.size() != Name.size())
			return false;
		for (std::size_t i = 0; i < Text.size(); ++i) {
			const auto c = Text[i];
			const auto lower = c >= CharT('A') && c <= CharT('Z') ? CharT(c + ('a' - 'A')) : c;
			if (lower != CharT(Name[i]))
				return false;
		}
		return true;
	}
};

template<typename Enum, typename CharT, std::size_t Count, typename Equal>
std::optional<Enum> ParseThemeName(std::basic_string_view<CharT> Text,
	const wchar_t *const (&Names)[Count], Equal Equals)
{
	for (std::size_t i = 0; i < Count; ++i) {
		if (Equals(Text, std::wstring_view(Names[i])))
			return static_cast<Enum>(i);
	}
	return std::nullopt;
}
}

// No trimming, quote removal or buffer truncation: those belong to Settings.
// Windows supplies lstrcmpi to retain its original comparison behavior.
template<typename CharT, typename Equal = Detail::AsciiThemeNameEqual>
std::optional<FillType> ParseFillType(std::basic_string_view<CharT> Text, Equal Equals = {})
{
	return Detail::ParseThemeName<FillType>(Text, FillTypeNames, Equals);
}

template<typename CharT, typename Equal = Detail::AsciiThemeNameEqual>
std::optional<GradientType> ParseGradientType(std::basic_string_view<CharT> Text, Equal Equals = {})
{
	return Detail::ParseThemeName<GradientType>(Text, GradientTypeNames, Equals);
}

template<typename CharT, typename Equal = Detail::AsciiThemeNameEqual>
std::optional<GradientDirection> ParseGradientDirection(std::basic_string_view<CharT> Text, Equal Equals = {})
{
	return Detail::ParseThemeName<GradientDirection>(Text, GradientDirectionNames, Equals);
}

template<typename CharT, typename Equal = Detail::AsciiThemeNameEqual>
std::optional<BorderType> ParseBorderType(std::basic_string_view<CharT> Text, Equal Equals = {})
{
	return Detail::ParseThemeName<BorderType>(Text, BorderTypeNames, Equals);
}

}
#endif
