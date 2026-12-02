// SPDX-License-Identifier: GPL-2.0-or-later
#ifdef _WIN32
#define NOMINMAX
#endif
#include "StyleFont.h"
#include "FontSettingsParsing.h"
#include <type_traits>
#include <array>
#include <string>
#include <iostream>

// Original mutable-buffer loop from Settings.cpp (DBCTRADO), retained only as
// a differential reference for comma/space/NUL/empty-field compatibility.
template<typename CharT>
bool LegacyFields(std::basic_string<CharT> text, std::array<std::basic_string<CharT>, 4> &values)
{
	if (text.empty() || text[0] == 0) return false;
	auto p = text.data();
	for (int i = 0; *p != 0; ++i) {
		while (*p == CharT(' ')) ++p;
		auto q = p;
		while (*p != 0 && *p != CharT(',')) ++p;
		if (*p != 0) *p++ = 0;
		if (*q != 0) {
			if (i < 4) values[i] = q;
		} else if (i == 0) {
			return false;
		}
	}
	return true;
}

template<typename CharT>
bool Cases()
{
	using String = std::basic_string<CharT>;
	using View = std::basic_string_view<CharT>;
	const auto widen = [](const char *text) { String out; while (*text) out += CharT(*text++); return out; };
	std::array<String, 4> values;
	const auto read = [&](const String &input) {
		return TVTest::SettingsParsing::ReadFontFields(View(input), [&](std::size_t index, View field) { values[index] = field; });
	};
	bool ok = read(widen("  Arial , -18 , 700, 0x7,ignored"))
		&& values[0] == widen("Arial ") && values[1] == widen("-18 ") && values[2] == widen("700") && values[3] == widen("0x7");
	ok &= read(widen("New,, ,")) && values[0] == widen("New") && values[1] == widen("-18 ")
		&& values[2] == widen("700") && values[3] == widen("0x7");
	const auto saved = values;
	for (auto input : {"", "   ", ",18,700,1", " ,18"})
		ok &= !read(widen(input)) && values == saved;
	ok &= read(widen("\tFace,\t-1")) && values[0] == widen("\tFace") && values[1] == widen("\t-1");
	String nul = widen("Face"); nul += CharT(0); nul += widen(",999");
	const auto height = values[1];
	ok &= read(nul) && values[0] == widen("Face") && values[1] == height;
	if constexpr (sizeof(CharT) > 1) {
		String unicode{CharT(0x65e5), CharT(0x672c)};
		ok &= read(unicode) && values[0] == unicode;
	}
	const char alphabet[] = {'A', ' ', ',', '\t', '0', '-', '\0'};
	std::size_t combinations = 1;
	for (std::size_t length = 0; length <= 5; ++length) {
		for (std::size_t n = 0; n < combinations; ++n) {
			String text(length, CharT('A'));
			auto code = n;
			for (auto &ch : text) { ch = CharT(alphabet[code % 7]); code /= 7; }
			for (auto &value : values) value = widen("retained");
			auto reference = values;
			const bool expected = LegacyFields(text, reference);
			ok &= read(text) == expected && values == reference;
		}
		combinations *= 7;
	}
	return ok;
}
int main()
{
	bool ok = Cases<char>() && Cases<wchar_t>() && Cases<char16_t>();
#ifdef _WIN32
	static_assert(std::is_same_v<TVTest::Style::FontDescription, LOGFONT>);
#endif
	TVTest::Style::Font font;
	font.LogFont.lfHeight = -18; font.LogFont.lfWidth = 5; font.LogFont.lfWeight = 900;
	font.LogFont.lfItalic = 7; font.LogFont.lfUnderline = 1;
#ifdef _WIN32
	const std::basic_string_view<TCHAR> face(TEXT("Arial"));
#else
	const std::u16string_view face(u"Arial");
#endif
	TVTest::Style::AssignFontFace(font.LogFont, face, false);
	ok &= font.LogFont.lfHeight == -18 && font.LogFont.lfWidth == 5 && font.LogFont.lfWeight == 900
		&& font.LogFont.lfItalic == 7 && font.LogFont.lfUnderline == 0 && font.LogFont.lfQuality == 1;
	TVTest::Style::AssignFontFace(font.LogFont, face, true);
	ok &= font.LogFont.lfHeight == -18 && font.LogFont.lfWidth == 0 && font.LogFont.lfWeight == 400
		&& font.LogFont.lfItalic == 0 && font.LogFont.lfFaceName[5] == 0;
	if (!ok) std::cerr << "Font field rules differ\n";
	return ok ? 0 : 1;
}
