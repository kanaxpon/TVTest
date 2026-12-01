// SPDX-License-Identifier: GPL-2.0-or-later
#include "SettingsParsing.h"
#include <iostream>
#include <string>

namespace {
bool Check(bool ok, const char *message) { if (!ok) std::cerr << message << '\n'; return ok; }
template<typename C> std::basic_string<C> Text(const char *s) { std::basic_string<C> t; while (*s) t += C(*s++); return t; }
template<typename C> bool Rules()
{
	using View = std::basic_string_view<C>;
	bool ok = true;
	for (const char *token : {"yes", "YES", "true", "TrUe"}) {
		const auto text = Text<C>(token);
		ok &= Check(TVTest::SettingsParsing::ParseBool(View(text)) == true, "Settings true token differs");
	}
	for (const char *token : {"no", "NO", "false", "FaLsE"}) {
		const auto text = Text<C>(token);
		ok &= Check(TVTest::SettingsParsing::ParseBool(View(text)) == false, "Settings false token differs");
	}
	for (const char *token : {"", " true", "false ", "1", "0", "on", "off", "\"true\"", "true;comment"}) {
		const auto text = Text<C>(token);
		ok &= Check(!TVTest::SettingsParsing::ParseBool(View(text)), "Invalid Settings bool accepted");
	}
	const auto input = Text<C>("[Settings]\nflag=\"TRUE\"\nFLAG=no\nempty=\nempty=yes\nspace= true \n[Settings]\nother=yes\n");
	const auto section = Text<C>("settings"), flag = Text<C>("flag"), empty = Text<C>("empty"), space = Text<C>("space"), other = Text<C>("other");
	const auto find = [&](const auto &key) { return TVTest::Ini::FindFirstValue(View(input), View(section), View(key)); };
	ok &= Check(find(flag) == Text<C>("TRUE") && find(empty) && find(empty)->empty()
		&& find(space) == Text<C>(" true ") && !find(other), "First key/section/quote/raw-value rule differs");
	return ok;
}
}
int main() { return Rules<char>() && Rules<wchar_t>() && Rules<char16_t>() ? 0 : 1; }
