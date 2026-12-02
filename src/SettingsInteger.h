// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_SETTINGS_INTEGER_H
#define TVTEST_SETTINGS_INTEGER_H
#include <string_view>
#include <optional>
#include <cstdint>
#include <bit>
#include <limits>
namespace TVTest::SettingsParsing
{
// CSettings::Read(int): decoded/unquoted value, 16-character buffer, NUL end.
// Empty fails; other invalid input succeeds with zero. Decimal prefix only,
// leading minus, low-order 32 bits on overflow. No Style unit interpretation.
// Native StrToIntW reference tests govern plus/space behavior; do not replace
// this with CRT parsing or assume StrToIntEx has the same behavior.
template<typename CharT>
std::optional<int> ParseInteger(std::basic_string_view<CharT> Text) noexcept
{
	static_assert(std::numeric_limits<int>::digits == 31);
	Text = Text.substr(0, Text.find(CharT(0))).substr(0, 15);
	if (Text.empty())
		return std::nullopt;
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
}
#endif
