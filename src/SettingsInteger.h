// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_SETTINGS_INTEGER_H
#define TVTEST_SETTINGS_INTEGER_H
#include <string_view>
#include <optional>
#include <cstdint>
#include <bit>
#include <limits>
#include <initializer_list>
namespace TVTest::SettingsParsing
{
// Native StrToIntW decimal prefix, without an input-buffer limit. Callers
// cap CSettings integers at 15 and LOGFONT fields at 63 code units. Empty or
// invalid input is zero; overflow retains low 32 bits. No CRT/Style parsing.
template<typename CharT>
int ParseDecimalPrefix(std::basic_string_view<CharT> Text) noexcept
{
	static_assert(std::numeric_limits<int>::digits == 31);
	Text = Text.substr(0, Text.find(CharT(0)));
	if (Text.empty())
		return 0;
	const bool negative = Text.front() == CharT('-');
	if (negative)
		Text.remove_prefix(1);
	std::uint32_t value = 0;
	for (const auto ch : Text) {
		if (ch < CharT('0') || ch > CharT('9'))
			break;
		value = value * 10U + static_cast<std::uint32_t>(ch - CharT('0'));
	}
	if (negative)
		value = 0U - value;
	return static_cast<int>(std::bit_cast<std::int32_t>(value));
}
// Fixed buffer belongs to CSettings::Read(int), not LOGFONT numeric fields.
template<typename CharT>
std::optional<int> ParseInteger(std::basic_string_view<CharT> Text) noexcept
{
	Text = Text.substr(0, Text.find(CharT(0))).substr(0, 15);
	if (Text.empty()) return std::nullopt;
	return ParseDecimalPrefix(Text);
}
// Original StrToUInt uses the Windows 32-bit unsigned long CRT, base zero.
// Preserve the native wide CRT character tables, octal/hex prefixes, partial conversion,
// unsigned negation, and saturation on magnitude overflow (before negation).
template<typename CharT>
std::uint32_t ParseFontFlags(std::basic_string_view<CharT> Text) noexcept
{
	Text = Text.substr(0, Text.find(CharT(0)));
	// Fixed tables observed against the Windows wide CRT over all UTF-16
	// prefixes. Do not use the host locale or a newer Unicode digit category.
	const auto space = [](CharT ch) {
		const auto c = static_cast<std::uint32_t>(ch);
		return c == 0x20 || (c >= 0x09 && c <= 0x0d) || c == 0x85 || c == 0xa0
			|| c == 0x1680 || c == 0x180e || (c >= 0x2000 && c <= 0x200a)
			|| c == 0x2028 || c == 0x2029 || c == 0x202f || c == 0x205f || c == 0x3000;
	};
	while (!Text.empty() && space(Text.front())) Text.remove_prefix(1);
	bool negative = false;
	if (!Text.empty() && (Text.front() == CharT('-') || Text.front() == CharT('+'))) {
		negative = Text.front() == CharT('-');
		Text.remove_prefix(1);
	}
	const auto digit = [](CharT ch) -> unsigned {
		if (ch >= CharT('0') && ch <= CharT('9')) return static_cast<unsigned>(ch - CharT('0'));
		for (const std::uint32_t first : {0x0660U,0x06f0U,0x0966U,0x09e6U,0x0a66U,0x0ae6U,0x0b66U,
			0x0c66U,0x0ce6U,0x0d66U,0x0e50U,0x0ed0U,0x0f20U,0x1040U,0x17e0U,0x1810U,0xff10U}) {
			const auto c = static_cast<std::uint32_t>(ch);
			if (c >= first && c <= first + 9) return c - first;
		}
		if (ch >= CharT('a') && ch <= CharT('f')) return static_cast<unsigned>(ch - CharT('a')) + 10;
		if (ch >= CharT('A') && ch <= CharT('F')) return static_cast<unsigned>(ch - CharT('A')) + 10;
		return 16;
	};
	unsigned base = !Text.empty() && Text.front() == CharT('0') ? 8 : 10;
	if (Text.size() >= 3 && Text[0] == CharT('0') && (Text[1] == CharT('x') || Text[1] == CharT('X')) && digit(Text[2]) < 16) {
		base = 16;
		Text.remove_prefix(2);
	}
	std::uint32_t value = 0;
	bool overflow = false;
	for (const auto ch : Text) {
		const auto d = digit(ch);
		if (d >= base) break;
		if (value > ((std::numeric_limits<std::uint32_t>::max)() - d) / base)
			overflow = true;
		else if (!overflow) value = value * base + d;
	}
	if (overflow) return (std::numeric_limits<std::uint32_t>::max)();
	return negative ? 0U - value : value;
}
}
#endif
