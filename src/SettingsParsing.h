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


#ifndef TVTEST_SETTINGS_PARSING_H
#define TVTEST_SETTINGS_PARSING_H
#include "IniParsing.h"
#include "DrawColor.h"

namespace TVTest::SettingsParsing
{
// CSettings::Read(bool): no value trimming. Quote handling/truncation belongs
// to the caller's GetValue / fixed buffer boundary, not this token parser.
template<typename CharT, typename Equal = Ini::AsciiCaseEqual>
std::optional<bool> ParseBool(std::basic_string_view<CharT> Text, Equal Equals = {})
{
	static constexpr CharT Yes[] = {'y','e','s',0}, True[] = {'t','r','u','e',0};
	static constexpr CharT No[] = {'n','o',0}, False[] = {'f','a','l','s','e',0};
	if (Equals(Text, std::basic_string_view<CharT>(Yes)) || Equals(Text, std::basic_string_view<CharT>(True)))
		return true;
	if (Equals(Text, std::basic_string_view<CharT>(No)) || Equals(Text, std::basic_string_view<CharT>(False)))
		return false;
	return std::nullopt;
}

// CSettings::ReadColor uses the first seven characters, without trimming.
// Each two-character channel keeps HexStringToUInt's partial/zero conversion
// on a non-hex character; malformed channels are deliberately not rejected.
template<typename CharT>
std::optional<DrawUtil::RGBA> ParseColor(std::basic_string_view<CharT> Text)
{
	Text = Text.substr(0, Text.find(CharT(0)));
	if (Text.size() < 7 || Text.front() != CharT('#'))
		return std::nullopt;
	const auto channel = [&](std::size_t pos) {
		unsigned int value = 0;
		for (std::size_t i = pos; i < pos + 2; ++i) {
			const auto c = Text[i];
			unsigned int digit;
			if (c >= CharT('0') && c <= CharT('9'))
				digit = c - CharT('0');
			else if (c >= CharT('A') && c <= CharT('F'))
				digit = c - CharT('A') + 10;
			else if (c >= CharT('a') && c <= CharT('f'))
				digit = c - CharT('a') + 10;
			else
				break;
			value = (value << 4) | digit;
		}
		return static_cast<std::uint8_t>(value);
	};
	return DrawUtil::RGBA(channel(1), channel(3), channel(5));
}

}
#endif
