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


#ifndef TVTEST_STYLE_ENTRIES_H
#define TVTEST_STYLE_ENTRIES_H

#include "IniParsing.h"
#include "StyleParsing.h"
#include <string>

namespace TVTest::Style
{
// Known Style tokens are ASCII. Windows can supply its existing comparer.
struct AsciiCaseEqual
{
	template<typename CharT>
	bool operator()(std::basic_string_view<CharT> A, std::basic_string_view<CharT> B) const
	{
		if (A.size() != B.size())
			return false;
		const auto lower = [](CharT c) { return c >= CharT('A') && c <= CharT('Z') ? CharT(c + ('a' - 'A')) : c; };
		for (std::size_t i = 0; i < A.size(); ++i) {
			if (lower(A[i]) != lower(B[i]))
				return false;
		}
		return true;
	}
};

// Value dispatch extracted from CStyleManager::Load. Set receives IntValue,
// bool or an owning string. Invalid/empty tokens do not call Set.
template<typename CharT, typename Setter, typename Equal = AsciiCaseEqual>
bool ApplyValue(std::basic_string_view<CharT> Text, Setter &&Set, Equal Equals = {})
{
	Text = Ini::TrimName(Text);
	if (Text.empty())
		return false;
	if ((Text.front() >= CharT('0') && Text.front() <= CharT('9')) || Text.front() == CharT('-') || Text.front() == CharT('+')) {
		const auto value = ParseIntValue(Text);
		if (!value)
			return false;
		Set(*value);
		return true;
	}
	static constexpr CharT True[] = {'t', 'r', 'u', 'e', 0};
	static constexpr CharT False[] = {'f', 'a', 'l', 's', 'e', 0};
	if (Equals(Text, std::basic_string_view<CharT>(True)) || Equals(Text, std::basic_string_view<CharT>(False))) {
		// Preserve Load's original initial-'t' check, even for uppercase TRUE.
		Set(Text.front() == CharT('t'));
		return true;
	}
	if (Text.size() >= 2 && Text.front() == CharT('"') && Text.back() == CharT('"')) {
		Set(std::basic_string<CharT>(Text.substr(1, Text.size() - 2)));
		return true;
	}
	return false;
}

// Enumerate only the first matching [Styles] section, as GetSectionEntries
// does. Preserve entry/key order and case. Callback views borrow Text.
template<typename CharT, typename Setter, typename Equal = AsciiCaseEqual>
void VisitEntries(std::basic_string_view<CharT> Text, Setter &&Set, Equal Equals = {})
{
	static constexpr CharT Styles[] = {'S', 't', 'y', 'l', 'e', 's', 0};
	bool found = false, active = false;
	Ini::VisitLines(Text, [&](std::basic_string_view<CharT> line) {
		if (const auto section = Ini::GetSectionName(line)) {
			active = !found && Equals(*section, std::basic_string_view<CharT>(Styles));
			found = found || active;
		} else if (active) {
			const auto entry = Ini::SplitEntry(line);
			if (!entry.first.empty()) {
				ApplyValue(entry.second, [&](const auto &value) { Set(entry.first, value); }, Equals);
			}
		}
	});
}
}

#endif
