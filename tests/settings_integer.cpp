// SPDX-License-Identifier: GPL-2.0-or-later
#include "SettingsInteger.h"
#include <iostream>
#include <string>
#include <cwchar>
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
	const auto flags = [](const char *text) {
		std::basic_string<CharT> value;
		while (*text) value += CharT(*text++);
		return TVTest::SettingsParsing::ParseFontFlags(View(value));
	};
	ok &= flags("") == 0 && flags("+7") == 7 && flags(" \t-1tail") == 0xffffffffU
		&& flags("0x7") == 7 && flags("07") == 7 && flags("08") == 0 && flags("0x") == 0
		&& flags("4294967296") == 0xffffffffU && flags("-4294967295") == 1
		&& flags("-4294967296") == 0xffffffffU && flags("0X100000000") == 0xffffffffU;
	if constexpr (sizeof(CharT) > 1) {
		const CharT unicodeHex[] = {CharT(0xff10),CharT('x'),CharT('7')};
		const CharT unicodeOctal[] = {CharT(0x0660),CharT('1'),CharT('2')};
		ok &= TVTest::SettingsParsing::ParseFontFlags(View(unicodeHex,3)) == 7
			&& TVTest::SettingsParsing::ParseFontFlags(View(unicodeOctal,3)) == 10;
	}
	std::basic_string<CharT> longNumber(62, CharT('0'));
	longNumber += CharT('7');
	ok &= TVTest::SettingsParsing::ParseDecimalPrefix(View(longNumber)) == 7
		&& TVTest::SettingsParsing::ParseInteger(View(longNumber)) == 0;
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
		if (TVTest::SettingsParsing::ParseFontFlags(std::wstring_view(text,3)) != std::wcstoul(text,nullptr,0)) {
			std::cerr << "Native font flag prefix mismatch U+" << std::hex << ch << std::dec << '\n';
			ok = false;
		}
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
	for (const std::wstring_view sample : {L"+7", L"-1", L"\t-4294967295", L"-4294967296", L"4294967296",
		L"\uff10x7", L"\uff108", L"0x\uff17", L"\u0660x7", L"\u06608", L"0x\u0667", L"\u3000+\uff17",
		L"077777777777", L"0xffffffff", L"0x100000000", L"0x", L"08", L"0000000000000000000000000000000007"}) {
		const std::wstring text(sample);
		const auto flags = TVTest::SettingsParsing::ParseFontFlags(sample);
		const auto native = std::wcstoul(text.c_str(),nullptr,0);
		if (flags != native) {
			std::cerr << "Native font flag sequence mismatch first=U+" << std::hex << static_cast<unsigned>(text[0])
				<< std::dec << " expected=" << native << " actual=" << flags << '\n';
			ok = false;
		}
		ok &= TVTest::SettingsParsing::ParseDecimalPrefix(sample) == StrToIntW(text.c_str());
	}
#endif
	if (!ok) std::cerr << "Settings integer rules differ\n";
	return ok ? 0 : 1;
}
