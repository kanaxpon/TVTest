// SPDX-License-Identifier: GPL-2.0-or-later
// Size rules from Style.cpp/StyleUtil.cpp, Copyright(c) 2008-2020 DBCTRADO.
#ifndef TVTEST_FONT_SIZE_H
#define TVTEST_FONT_SIZE_H
#include "StyleValue.h"
#include <cstdint>
#include <limits>
#include <optional>
namespace TVTest::Style
{
// Explicit zero means Undefined; preserve nonzero (including negative) input.
inline IntValue MakeFontPointSize(int Value) noexcept
{
	return IntValue(Value, Value == 0 ? UnitType::Undefined : UnitType::Point);
}

// Match MulDiv(abs(lfHeight),72,DPI) for valid inputs, without abs(INT_MIN).
// Invalid DPI/overflow are rejected, rather than becoming a -1 point size.
inline std::optional<IntValue> FontSizeFromLogHeight(int Height, int DPI) noexcept
{
	if (DPI < 1)
		return std::nullopt;
	const auto height = Height < 0 ? -static_cast<std::int64_t>(Height) : static_cast<std::int64_t>(Height);
	const auto points = (height * 72 + DPI / 2) / DPI;
	if (points > (std::numeric_limits<int>::max)())
		return std::nullopt;
	return MakeFontPointSize(static_cast<int>(points));
}
}
#endif
