// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_STYLE_SCALING_H
#define TVTEST_STYLE_SCALING_H

#include "StyleValue.h"
#include <cstdint>
#include <limits>
#include <optional>

namespace TVTest::Style
{
	// The units and factors come from CStyleScaling in Style.cpp. In particular,
	// TVTest's dp is 1/160 inch, not the 1/96-inch unit used by other frameworks.
	// Return nullopt on invalid input/overflow; -1 remains a valid negative size.
	inline std::optional<int> ToPhysicalPixels(const IntValue &Value, int DPI)
	{
		static_assert(sizeof(int) == sizeof(std::int32_t));
		if (DPI < 1)
			return std::nullopt;
		int denominator;
		switch (Value.Unit) {
		case UnitType::LogicalPixel: denominator = 96; break;
		case UnitType::PhysicalPixel: return Value.Value;
		case UnitType::Point: denominator = 72; break;
		case UnitType::DIP: denominator = 160; break;
		default: return std::nullopt;
		}
		// MulDiv rounds to nearest, with halves away from zero. Both operands
		// are signed 32-bit; their product plus this small rounding term fits int64.
		// https://learn.microsoft.com/windows/win32/api/winbase/nf-winbase-muldiv
		const auto product = static_cast<std::int64_t>(Value.Value) * DPI;
		const auto rounded = product >= 0 ? (product + denominator / 2) / denominator
			: -((-product + denominator / 2) / denominator);
		if (rounded < (std::numeric_limits<int>::min)() || rounded > (std::numeric_limits<int>::max)())
			return std::nullopt;
		return static_cast<int>(rounded);
	}
}

#endif
