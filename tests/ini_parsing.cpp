// SPDX-License-Identifier: GPL-2.0-or-later
#include "IniParsing.h"
#include "StyleParsing.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
namespace Ini = TVTest::Ini;
bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}

template<typename CharT>
std::basic_string<CharT> Text(const char *s)
{
	std::basic_string<CharT> result;
	while (*s)
		result.push_back(CharT(*s++));
	return result;
}

template<typename CharT>
bool TextRules()
{
	using View = std::basic_string_view<CharT>;
	bool ok = true;
	struct Entry { const char *Input; const char *Name; const char *Value; };
	for (const auto &fixture : {Entry{" key \t= value=next ;literal", "key", " value=next ;literal"},
		Entry{" \t;key=4", "", " \t;key=4"}, Entry{"#key=4", "#key", "4"},
		Entry{"key=\"a=b\"", "key", "\"a=b\""}, Entry{"key=", "key", ""},
		Entry{" =empty-name", "", "empty-name"}, Entry{"raw text", "", "raw text"}, Entry{"", "", ""}}) {
		const auto text = Text<CharT>(fixture.Input);
		const auto entry = Ini::SplitEntry(View(text));
		ok &= Check(entry.first == Text<CharT>(fixture.Name) && entry.second == Text<CharT>(fixture.Value),
			"INI entry trimming/comment/value rule differs");
	}
	for (const auto &fixture : {Entry{"[Styles] trailing", "Styles", ""}, Entry{"[ \tStyles \t]", "Styles", ""},
		Entry{"[]  ", "", ""}, Entry{"[x] ", "x", ""}}) {
		const auto text = Text<CharT>(fixture.Input);
		const auto name = Ini::GetSectionName(View(text));
		ok &= Check(name && *name == Text<CharT>(fixture.Name), "INI section rule differs");
	}
	for (const char *input : {"[x]", "[]", " [Styles]", "\t[Styles]", "[Styles", ";[Styles]"}) {
		const auto text = Text<CharT>(input);
		ok &= Check(!Ini::GetSectionName(View(text)), "INI recognized a header rejected by the original parser");
	}
	auto input = Text<CharT>("pre\r\n[Styles]\rkey=1\nkey=2\n\r[Styles]\r\nkey=3\n");
	input.push_back(CharT(0));
	input += Text<CharT>("ignored=4");
	std::vector<std::basic_string<CharT>> lines;
	Ini::VisitLines(View(input), [&](View line) { lines.emplace_back(line); });
	const std::vector<std::basic_string<CharT>> expected = {Text<CharT>("pre"), Text<CharT>("[Styles]"),
		Text<CharT>("key=1"), Text<CharT>("key=2"), Text<CharT>(""), Text<CharT>("[Styles]"), Text<CharT>("key=3")};
	ok &= Check(lines == expected, "INI lost duplicate/order/empty-line/NUL/newline behavior");
	int visits = 0;
	Ini::VisitLines(View(), [&](View) { ++visits; });
	ok &= Check(visits == 0, "Empty INI emitted a line");
	return ok;
}

bool Corpus(const char *path)
{
	std::ifstream file(path, std::ios::binary);
	if (!Check(file.is_open(), "Cannot open original Style file"))
		return false;
	const std::string bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
	bool ok = Check(!file.bad(), "Cannot read original Style file");
	int headers = 0, active = 0, examples = 0;
	Ini::VisitLines(std::string_view(bytes), [&](std::string_view line) {
		if (auto section = Ini::GetSectionName(line)) {
			if (*section == "Styles")
				++headers;
		} else {
			const auto entry = Ini::SplitEntry(line);
			if (!entry.first.empty())
				++active;
			// Exercise documented numeric tokens without enabling comments in
			// the actual document. Keep CP932 bytes intact; no decoding is tested.
			if (line.starts_with(';') && !line.starts_with(";;")) {
				const auto example = Ini::SplitEntry(line.substr(1));
				const auto value = Ini::TrimName(example.second);
				if (!example.first.empty() && !value.empty() && value.front() >= '0' && value.front() <= '9') {
					ok &= Check(TVTest::Style::ParseIntValue(value).has_value(), "INI/Style numeric pipeline rejected an example");
					++examples;
				}
			}
		}
	});
	ok &= Check(headers == 1 && active == 0 && examples == 301, "Original INI comments/header/numeric examples changed");
	const std::wstring unicode = L"\u3000key\u3000=\u65e5\u672c\u8a9e ;value";
	const auto entry = Ini::SplitEntry(std::wstring_view(unicode));
	ok &= Check(entry.first == L"\u3000key\u3000" && entry.second == L"\u65e5\u672c\u8a9e ;value", "INI modified Unicode or trimmed non-ASCII space");
	return ok;
}
}

int main(int argc, char **argv)
{
	if (argc != 2)
		return 1;
	bool ok = TextRules<char>();
	ok &= TextRules<wchar_t>();
	ok &= TextRules<char16_t>();
	ok &= Corpus(argv[1]);
	return ok ? 0 : 1;
}
