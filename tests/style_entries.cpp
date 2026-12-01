// SPDX-License-Identifier: GPL-2.0-or-later
#include "StyleEntries.h"
#include <iostream>
#include <map>
#include <string>
#include <variant>
#include <type_traits>

namespace {
namespace Style = TVTest::Style;
bool Check(bool condition, const char *message)
{
	if (!condition) std::cerr << message << '\n';
	return condition;
}

template<typename CharT>
std::basic_string<CharT> Text(const char *s)
{
	std::basic_string<CharT> result;
	while (*s) result.push_back(CharT(*s++));
	return result;
}

template<typename CharT>
bool Rules()
{
	using String = std::basic_string<CharT>;
	using View = std::basic_string_view<CharT>;
	using Value = std::variant<Style::IntValue, bool, String>;
	std::map<String, Value> values;
	const auto fixture = Text<CharT>(
		"outside=99\n[Settings]\nDPI=192\n[sTyLeS]\n"
		"padding=4\npadding=8px\npadding=overflow\n"
		"kind=3\nkind=\"text\"\nkind=-2147483649\n"
		"upper=TRUE\nmixed=tRuE\nnormal=true\nfalse=FALSE\n"
		"quoted= \t\" a=b;literal \" \t\nempty=\"\"\n"
		"Case=1\ncase=2\n;comment=3\ninvalid=yes\n"
		"[Other]\npadding=40\n[Styles]\npadding=80\n");
	Style::VisitEntries(View(fixture), [&](View name, const auto &value) { values.insert_or_assign(String(name), value); });
	bool ok = Check(values.size() == 10, "Style entry dispatch/first-section count differs");
	const auto get = [&](const char *name) -> const Value & { return values.at(Text<CharT>(name)); };
	ok &= Check(std::get<Style::IntValue>(get("padding")) == Style::IntValue(8, Style::UnitType::PhysicalPixel),
		"Invalid duplicate reset value or repeated section merged");
	ok &= Check(std::get<String>(get("kind")) == Text<CharT>("text"), "Typed overwrite/order differs");
	ok &= Check(!std::get<bool>(get("upper")) && std::get<bool>(get("mixed"))
		&& std::get<bool>(get("normal")) && !std::get<bool>(get("false")), "Original bool casing behavior changed");
	ok &= Check(std::get<String>(get("quoted")) == Text<CharT>(" a=b;literal ")
		&& std::get<String>(get("empty")).empty(), "Quoted string contents/empty string differ");
	ok &= Check(std::get<Style::IntValue>(get("Case")).Value == 1 && std::get<Style::IntValue>(get("case")).Value == 2,
		"Case-sensitive Style keys collapsed");
	for (const char *invalid : {"", " \t", "no", "1em", "+", "2147483648", "\"open", "unquoted", "3.5pt"}) {
		const auto text = Text<CharT>(invalid);
		bool called = false;
		ok &= Check(!Style::ApplyValue(View(text), [&](const auto &) { called = true; }) && !called,
			"Invalid Style called setter");
	}
	int calls = 0;
	const auto none = Text<CharT>("[Other]\nx=4\n");
	Style::VisitEntries(View(none), [&](View, const auto &) { ++calls; });
	ok &= Check(calls == 0, "Absent Styles section applied values");
	const auto empty = Text<CharT>("[Styles]\n[Styles]\nx=3\n");
	Style::VisitEntries(View(empty), [&](View, const auto &) { ++calls; });
	ok &= Check(calls == 0, "Empty first section merged later Styles section");
	const auto nul = Text<CharT>("[Styles]\nx=1\n") + CharT(0) + Text<CharT>("x=2\n");
	Style::VisitEntries(View(nul), [&](View, const auto &value) {
		if constexpr (std::is_same_v<std::decay_t<decltype(value)>, Style::IntValue>)
			ok &= Check(value.Value == 1, "Style parsing passed NUL terminator");
	});
	return ok;
}
}

int main()
{
	try {
		bool ok = Rules<char>();
		ok &= Rules<wchar_t>();
		ok &= Rules<char16_t>();
		return ok ? 0 : 1;
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
