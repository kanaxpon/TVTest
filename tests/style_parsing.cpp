// SPDX-License-Identifier: GPL-2.0-or-later
#include "StyleParsing.h"
#include "StyleScaling.h"
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

namespace {
namespace Style = TVTest::Style;
bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}

bool Parsing()
{
	bool ok = true;
	struct UnitFixture { const char *Suffix; Style::UnitType Unit; };
	for (const auto &fixture : {UnitFixture{"", Style::UnitType::LogicalPixel},
		UnitFixture{"px", Style::UnitType::PhysicalPixel}, UnitFixture{"PT", Style::UnitType::Point},
		UnitFixture{"dP", Style::UnitType::DIP}}) {
		for (int value : {0, 1, -1, 16, -96, (std::numeric_limits<int>::min)(), (std::numeric_limits<int>::max)()}) {
			for (bool plus : {false, true}) {
				const std::string text = (plus && value >= 0 ? "+" : "") + std::to_string(value) + fixture.Suffix;
				const std::wstring wide(text.begin(), text.end());
				const auto narrowValue = Style::ParseIntValue(std::string_view(text));
				const auto wideValue = Style::ParseIntValue(std::wstring_view(wide));
				ok &= Check(narrowValue && wideValue && *narrowValue == Style::IntValue(value, fixture.Unit)
					&& *wideValue == *narrowValue, "ASCII/wide style value or unit differs");
			}
		}
	}
	for (std::string text : {"", "+", "-", "px", "--1", "+-1", "1.0", "0x10", "1 px", " 1", "1 ",
		"1px ", "1\tpt", "1dip", "1em", "1p", "1pxjunk", "2147483648", "-2147483649", "999999999999999999999999",
		"-999999999999999999999999", "\xff"}) {
		const std::wstring wide(text.begin(), text.end());
		ok &= Check(!Style::ParseIntValue(std::string_view(text)) && !Style::ParseIntValue(std::wstring_view(wide)),
			"Invalid/out-of-range style value accepted");
	}
	const std::string nul("1\0px", 4);
	ok &= Check(!Style::ParseIntValue(std::string_view(nul)), "Embedded NUL accepted");
	const auto zero = Style::ParseIntValue(std::string_view("-0000Px"));
	ok &= Check(zero && *zero == Style::IntValue(0, Style::UnitType::PhysicalPixel), "Leading zeros/signed zero rejected");
	const auto padding = Style::ParseIntValue(std::string_view("4"));
	const auto point = Style::ParseIntValue(std::string_view("10pt"));
	const auto dip = Style::ParseIntValue(std::string_view("10dp"));
	ok &= Check(padding && point && dip && Style::ToPhysicalPixels(*padding, 144) == 6
		&& Style::ToPhysicalPixels(*point, 144) == 20 && Style::ToPhysicalPixels(*dip, 144) == 9,
		"Parsed units did not preserve DPI scaling semantics");
	return ok;
}

bool DocumentedValues(const char *path)
{
	std::ifstream file(path, std::ios::binary);
	if (!Check(file.is_open(), "Cannot open upstream style examples"))
		return false;
	bool ok = true;
	int count = 0;
	bool statusPadding = false;
	std::string line;
	// This is a corpus test for numeric tokens, not an INI reader. Preserve the
	// source's CP932 bytes and inspect only ASCII keys/values in example entries.
	while (std::getline(file, line)) {
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
		if (line.empty() || line.front() != ';' || line.starts_with(";;"))
			continue;
		const auto equal = line.find('=');
		if (equal == std::string::npos || equal + 1 == line.size())
			continue;
		const auto text = std::string_view(line).substr(equal + 1);
		if ((text.front() < '0' || text.front() > '9') && text.front() != '-' && text.front() != '+')
			continue;
		const auto value = Style::ParseIntValue(text);
		const std::wstring wide(text.begin(), text.end());
		ok &= Check(value && Style::ParseIntValue(std::wstring_view(wide)) == value,
			"Upstream ASCII/wide documented numeric style value rejected");
		++count;
		if (line.substr(1, equal - 1) == "status-bar.item.padding.left")
			statusPadding = value && *value == Style::IntValue(4) && Style::ToPhysicalPixels(*value, 192) == 8;
	}
	ok &= Check(file.eof() && count > 0 && statusPadding, "Style corpus read failed or status padding changed");
	std::cout << "Checked " << count << " upstream numeric style examples\n";
	return ok;
}
}

int main(int argc, char **argv)
{
	if (argc != 2)
		return 1;
	return Parsing() && DocumentedValues(argv[1]) ? 0 : 1;
}
