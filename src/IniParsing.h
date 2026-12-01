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


#ifndef TVTEST_INI_PARSING_H
#define TVTEST_INI_PARSING_H

#include <optional>
#include <string_view>
#include <utility>

namespace TVTest::Ini
{
// Case comparison for known ASCII INI names/tokens. No Unicode folding.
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

// Text rules extracted from CIniFile::Parse / CEntry. Views borrow input;
// callers retain ordering, duplicate entries, comments and unnamed lines.
template<typename CharT>
std::basic_string_view<CharT> TrimName(std::basic_string_view<CharT> Text)
{
	while (!Text.empty() && (Text.front() == CharT(' ') || Text.front() == CharT('\t')))
		Text.remove_prefix(1);
	while (!Text.empty() && (Text.back() == CharT(' ') || Text.back() == CharT('\t')))
		Text.remove_suffix(1);
	return Text;
}

template<typename CharT>
std::optional<std::basic_string_view<CharT>> GetSectionName(std::basic_string_view<CharT> Line)
{
	// Preserve the original >3 test: "[x]" alone is not a section header.
	if (Line.size() > 3 && Line.front() == CharT('[')) {
		const auto end = Line.find(CharT(']'));
		if (end != Line.npos)
			return TrimName(Line.substr(1, end - 1));
	}
	return std::nullopt;
}

template<typename CharT>
std::pair<std::basic_string_view<CharT>, std::basic_string_view<CharT>> SplitEntry(std::basic_string_view<CharT> Text)
{
	const auto trimmed = TrimName(Text);
	if (!trimmed.empty() && trimmed.front() == CharT(';'))
		return {{}, Text};
	const auto equal = Text.find(CharT('='));
	if (equal == Text.npos)
		return {{}, Text};
	return {TrimName(Text.substr(0, equal)), Text.substr(equal + 1)};
}

template<typename CharT, typename Visitor>
void VisitLines(std::basic_string_view<CharT> Text, Visitor Visit)
{
	// CIniFile's input is NUL terminated. Explicit views keep that stop rule.
	const auto nul = Text.find(CharT('\0'));
	if (nul != Text.npos)
		Text = Text.substr(0, nul);
	std::size_t pos = 0;
	while (pos < Text.size()) {
		auto end = pos;
		while (end < Text.size() && Text[end] != CharT('\r') && Text[end] != CharT('\n'))
			++end;
		Visit(Text.substr(pos, end - pos));
		pos = end;
		if (pos < Text.size() && Text[pos] == CharT('\r'))
			++pos;
		if (pos < Text.size() && Text[pos] == CharT('\n'))
			++pos;
	}
}
// First matching section, preserving duplicate keys in input order.
template<typename CharT, typename Visitor, typename Equal = AsciiCaseEqual>
bool VisitSectionEntries(std::basic_string_view<CharT> Text, std::basic_string_view<CharT> Section,
	Visitor &&Visit, Equal Equals = {})
{
	if (Section.empty())
		return false;
	bool found = false, active = false;
	VisitLines(Text, [&](std::basic_string_view<CharT> line) {
		if (const auto name = GetSectionName(line)) {
			active = !found && Equals(*name, Section);
			found = found || active;
		} else if (active) {
			const auto entry = SplitEntry(line);
			if (!entry.first.empty())
				Visit(entry.first, entry.second);
		}
	});
	return found;
}

// CIniFile::GetValue selects the FIRST key and removes exact outer quotes.
// Unlike Style tokens, it does not trim the value. Views borrow Text.
template<typename CharT, typename Equal = AsciiCaseEqual>
std::optional<std::basic_string_view<CharT>> FindFirstValue(std::basic_string_view<CharT> Text,
	std::basic_string_view<CharT> Section, std::basic_string_view<CharT> Key, Equal Equals = {})
{
	std::optional<std::basic_string_view<CharT>> result;
	VisitSectionEntries(Text, Section, [&](auto name, auto value) {
		if (!result && Equals(name, Key)) {
			if (value.size() >= 2 && value.front() == CharT('"') && value.back() == CharT('"'))
				value = value.substr(1, value.size() - 2);
			result = value;
		}
	}, Equals);
	return result;
}

}

#endif
