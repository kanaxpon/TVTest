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


#ifndef TVTEST_STYLE_LAYOUT_H
#define TVTEST_STYLE_LAYOUT_H
#include "StyleValue.h"
#include <string>
#include <string_view>
#include <utility>

namespace TVTest::Style
{
namespace Detail
{
template<typename CharT>
std::basic_string<CharT> LayoutKey(std::basic_string_view<CharT> Name, const char *Suffix)
{
	std::basic_string<CharT> key(Name);
	for (; *Suffix; ++Suffix)
		key.push_back(CharT(*Suffix));
	return key;
}
}

// Geometry retrieval from CStyleManager::Get. Find(name, IntValue*) must
// leave its output unchanged on failure. Missing fields keep caller defaults.
template<typename CharT, typename Getter>
bool ReadSize(std::basic_string_view<CharT> Name, Size *Value, Getter &&Find)
{
	if (Name.empty() || !Value)
		return false;
	const bool width = Find(Detail::LayoutKey(Name, ".width"), &Value->Width);
	const bool height = Find(Detail::LayoutKey(Name, ".height"), &Value->Height);
	return width || height;
}

template<typename CharT, typename Getter>
bool ReadMargins(std::basic_string_view<CharT> Name, Margins *Value, Getter &&Find)
{
	if (Name.empty() || !Value)
		return false;
	bool found = false;
	IntValue margin;
	if (Find(std::basic_string<CharT>(Name), &margin)) {
		Value->Left = Value->Top = Value->Right = Value->Bottom = margin;
		found = true;
	}
	const std::pair<const char *, IntValue *> edges[] = {
		{".left", &Value->Left}, {".top", &Value->Top},
		{".right", &Value->Right}, {".bottom", &Value->Bottom}};
	for (const auto &[suffix, output] : edges) {
		if (Find(Detail::LayoutKey(Name, suffix), output))
			found = true;
	}
	return found;
}
}
#endif
