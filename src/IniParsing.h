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
}

#endif
