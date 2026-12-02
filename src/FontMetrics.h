// SPDX-License-Identifier: GPL-2.0-or-later
// Height rule from Style.cpp, Copyright(c) 2008-2020 DBCTRADO.
#ifndef TVTEST_FONT_METRICS_H
#define TVTEST_FONT_METRICS_H
#include <cstdint>
#include <limits>
#include <optional>

namespace TVTest::Style
{
// Original GDI metrics in integer physical pixels. This does not convert
// CoreText line metrics or select a font. Overflow has no representable height.
inline std::optional<int> GetFontTextHeight(int Height, int InternalLeading, int Extra) noexcept
{
	std::int64_t result = Height;
	if (InternalLeading < Extra)
		result += static_cast<std::int64_t>(Extra) - InternalLeading;
	if (result < (std::numeric_limits<int>::min)() || result > (std::numeric_limits<int>::max)())
		return std::nullopt;
	return static_cast<int>(result);
}
}
#endif
