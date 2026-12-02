// SPDX-License-Identifier: GPL-2.0-or-later
#include "FontMetrics.h"
#include <iostream>
#include <limits>
int main()
{
	using TVTest::Style::GetFontTextHeight;
	const int high = (std::numeric_limits<int>::max)();
	const int low = (std::numeric_limits<int>::min)();
	bool ok = GetFontTextHeight(21, 3, 0) == 21 && GetFontTextHeight(21, 3, 3) == 21
		&& GetFontTextHeight(21, 3, 5) == 23 && GetFontTextHeight(21, 3, -10) == 21
		&& GetFontTextHeight(high, 3, 3) == high && !GetFontTextHeight(high, 3, 4)
		&& GetFontTextHeight(low, low, high) == high && !GetFontTextHeight(0, low, high);
	for (int height = 0; height <= 100; ++height)
		for (int leading = 0; leading <= 30; ++leading)
			for (int extra = -10; extra <= 40; ++extra) {
				const int expected = leading < extra ? height + extra - leading : height;
				ok &= GetFontTextHeight(height, leading, extra) == expected;
			}
	if (!ok) std::cerr << "Font height rule or overflow differs\n";
	return ok ? 0 : 1;
}
