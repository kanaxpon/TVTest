// SPDX-License-Identifier: GPL-2.0-or-later
#include "StyleLayout.h"
#include "StyleScaling.h"
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {
namespace Style = TVTest::Style;
bool Check(bool ok, const char *message) { if (!ok) std::cerr << message << '\n'; return ok; }
template<typename C> std::basic_string<C> Text(const char *s) { std::basic_string<C> t; while (*s) t += C(*s++); return t; }
template<typename C> bool Rules()
{
	using String = std::basic_string<C>;
	using View = std::basic_string_view<C>;
	using Unit = Style::UnitType;
	std::map<String, std::optional<Style::IntValue>> entries;
	std::vector<String> queries;
	const auto put = [&](const char *name, Style::IntValue value) { entries[Text<C>(name)] = value; };
	const auto find = [&](const String &name, Style::IntValue *value) {
		queries.push_back(name);
		const auto it = entries.find(name);
		if (it == entries.end() || !it->second) return false;
		*value = *it->second;
		return true;
	};
	const auto base = Text<C>("item");
	put("item.width", {12, Unit::Point}); put("item.height", {17, Unit::PhysicalPixel});
	Style::Size size(9, 10);
	bool ok = Check(Style::ReadSize(View(base), &size, find)
		&& size == Style::Size(12, Unit::Point, 17, Unit::PhysicalPixel), "Size did not read both fields/units");
	ok &= Check(queries == std::vector<String>{Text<C>("item.width"), Text<C>("item.height")}, "Size lookup order changed");
	entries.erase(Text<C>("item.height")); size = Style::Size(9, 10);
	ok &= Check(Style::ReadSize(View(base), &size, find) && size.Height == Style::IntValue(10), "Partial size discarded default height");
	entries.clear(); put("item", {4}); put("item.left", {2, Unit::PhysicalPixel}); put("item.top", {3, Unit::Point});
	entries[Text<C>("item.right")] = std::nullopt; // Existing typed Get rejects bool/string.
	put("item.bottom", {-1, Unit::DIP});
	queries.clear();
	Style::Margins margins(9);
	ok &= Check(Style::ReadMargins(View(base), &margins, find)
		&& margins == Style::Margins(2, Unit::PhysicalPixel, 3, Unit::Point, 4, Unit::LogicalPixel, -1, Unit::DIP),
		"Base margin / side override / wrong type precedence differs");
	ok &= Check(queries == std::vector<String>{base, Text<C>("item.left"), Text<C>("item.top"), Text<C>("item.right"), Text<C>("item.bottom")},
		"Margin lookup order changed");
	ok &= Check(Style::ToPhysicalPixels(margins.Left, 144) == 2 && Style::ToPhysicalPixels(margins.Top, 144) == 6
		&& Style::ToPhysicalPixels(margins.Right, 144) == 6 && Style::ToPhysicalPixels(margins.Bottom, 144) == -1,
		"Resolved margin units differ");
	entries.erase(base); margins = Style::Margins(9);
	ok &= Check(Style::ReadMargins(View(base), &margins, find) && margins.Right == Style::IntValue(9), "Absent base reset side defaults");
	entries.clear(); margins = Style::Margins(9); size = Style::Size(9, 10);
	ok &= Check(!Style::ReadMargins(View(base), &margins, find) && margins == Style::Margins(9)
		&& !Style::ReadSize(View(base), &size, find) && size == Style::Size(9, 10), "Missing geometry changed output");
	queries.clear();
	ok &= Check(!Style::ReadMargins(View(), &margins, find) && !Style::ReadMargins(View(base), nullptr, find)
		&& !Style::ReadSize(View(), &size, find) && !Style::ReadSize(View(base), nullptr, find) && queries.empty(), "Invalid geometry lookup accessed values");
	return ok;
}
}
int main() { return Rules<char>() && Rules<wchar_t>() && Rules<char16_t>() ? 0 : 1; }
