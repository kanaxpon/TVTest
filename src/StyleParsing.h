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


#ifndef TVTEST_STYLE_PARSING_H
#define TVTEST_STYLE_PARSING_H

#include "StyleValue.h"
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>

namespace TVTest::Style
{
// Numeric syntax and units follow CStyleManager::ParseValue / ParseUnit.
// The caller trims entry whitespace, as CStyleManager::Load does. Invalid
// or out-of-int-range text is rejected rather than relying on strtol overflow.
template<typename CharT>
std::optional<IntValue> ParseIntValue(std::basic_string_view<CharT> Text)
{
	if (Text.empty())
		return std::nullopt;
	bool negative = false;
	std::size_t pos = 0;
	if (Text[pos] == CharT('-') || Text[pos] == CharT('+')) {
		negative = Text[pos] == CharT('-');
		++pos;
	}
	const auto digitsBegin = pos;
	const std::uint64_t limit = std::uint64_t((std::numeric_limits<int>::max)()) + (negative ? 1 : 0);
	std::uint64_t magnitude = 0;
	for (; pos < Text.size() && Text[pos] >= CharT('0') && Text[pos] <= CharT('9'); ++pos) {
		const auto digit = static_cast<unsigned int>(Text[pos] - CharT('0'));
		if (magnitude > (limit - digit) / 10)
			return std::nullopt;
		magnitude = magnitude * 10 + digit;
	}
	if (pos == digitsBegin)
		return std::nullopt;
	UnitType unit = UnitType::LogicalPixel;
	if (pos != Text.size()) {
		const auto suffix = Text.substr(pos);
		if (suffix.size() != 2)
			return std::nullopt;
		const auto lower = [](CharT c) { return c >= CharT('A') && c <= CharT('Z') ? CharT(c + ('a' - 'A')) : c; };
		const auto first = lower(suffix[0]), second = lower(suffix[1]);
		if (first == CharT('p') && second == CharT('x'))
			unit = UnitType::PhysicalPixel;
		else if (first == CharT('p') && second == CharT('t'))
			unit = UnitType::Point;
		else if (first == CharT('d') && second == CharT('p'))
			unit = UnitType::DIP;
		else
			return std::nullopt;
	}
	const int value = negative && magnitude == limit ? (std::numeric_limits<int>::min)()
		: negative ? -static_cast<int>(magnitude) : static_cast<int>(magnitude);
	return IntValue(value, unit);
}
}

#endif
