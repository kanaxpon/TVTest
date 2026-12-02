// SPDX-License-Identifier: GPL-2.0-or-later
// Field rules from Settings.cpp, Copyright(c) 2008-2020 DBCTRADO.
#ifndef TVTEST_FONT_SETTINGS_PARSING_H
#define TVTEST_FONT_SETTINGS_PARSING_H
#include <string_view>
#include <cstddef>
namespace TVTest::SettingsParsing
{
// Input is already decoded/unquoted and capped by the caller's 64-character
// buffer. Skip leading ASCII spaces only; keep trailing spaces. Empty face
// rejects without callbacks; other empty fields retain the caller's values.
// Fields are face, height, weight, flags. Numeric conversion and application
// stay with the caller. Views borrow Text; setters must copy retained values.
// Setter exceptions propagate without rollback. Extra fields are ignored.
template<typename CharT, typename Setter>
bool ReadFontFields(std::basic_string_view<CharT> Text, Setter &&Set)
{
	Text = Text.substr(0, Text.find(CharT(0)));
	if (Text.empty())
		return false;
	for (std::size_t index = 0; index < 4; ++index) {
		const auto comma = Text.find(CharT(','));
		auto field = Text.substr(0, comma);
		while (!field.empty() && field.front() == CharT(' '))
			field.remove_prefix(1);
		if (field.empty()) {
			if (index == 0)
				return false;
		} else {
			Set(index, field);
		}
		if (comma == std::basic_string_view<CharT>::npos)
			break;
		Text.remove_prefix(comma + 1);
	}
	return true;
}
}
#endif
