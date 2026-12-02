// SPDX-License-Identifier: GPL-2.0-or-later
#include "SettingsInteger.h"
#include <iostream>
#include <string>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <shlwapi.h>
#endif

template<typename CharT>
bool Cases()
{
	using View = std::basic_string_view<CharT>;
	const auto parse = [](const char *text) {
		std::basic_string<CharT> value;
		while (*text) value += CharT(*text++);
		return TVTest::SettingsParsing::ParseInteger(View(value));
	};
	const int low = (std::numeric_limits<int>::min)();
	bool ok = !parse("") && parse(" ") == 0 && parse("12tail") == 12 && parse("+12") == 0
		&& parse("\t-12tail") == 0 && parse("-12tail") == -12 && parse("1.5") == 1 && parse("0x10") == 0
		&& parse("--1") == 0 && parse("+") == 0 && parse("2147483648") == low
		&& parse("-2147483648") == low && parse("-2147483649") == 2147483647
		&& parse("4294967296") == 0 && parse("               12") == 0;
	const CharT nul[] = {CharT('1'), 0, CharT('2')};
	ok &= TVTest::SettingsParsing::ParseInteger(View(nul, 3)) == 1;
	return ok;
}

int main()
{
	bool ok = Cases<char>() && Cases<wchar_t>() && Cases<char16_t>();
#ifdef _WIN32
	// Probe every UTF-16 prefix, including Unicode spaces, against the actual
	// native API instead of assuming the CRT's locale-dependent classification.
	for (unsigned ch = 0; ch <= 0xffff; ++ch) {
		const wchar_t text[] = {static_cast<wchar_t>(ch), L'1', L'2', 0};
		const auto actual = TVTest::SettingsParsing::ParseInteger(std::wstring_view(text, 3));
		const auto expected = ch == 0 ? std::optional<int>() : std::optional<int>(StrToIntW(text));
		if (actual != expected) {
			std::cerr << "Native integer prefix mismatch U+" << std::hex << ch << std::dec
				<< " expected=" << expected.value_or(9999) << " actual=" << actual.value_or(9999) << '\n';
			ok = false;
		}
	}
	for (const std::wstring_view sample : {L"2147483647", L"2147483648", L"-2147483648", L"-2147483649",
		L"4294967296", L"999999999999999", L"1234567890123456789", L" \t+12trailer"}) {
		const std::wstring capped(sample.substr(0, 15));
		ok &= TVTest::SettingsParsing::ParseInteger(sample) == StrToIntW(capped.c_str());
	}
#endif
	if (!ok) std::cerr << "Settings integer rules differ\n";
	return ok ? 0 : 1;
}
