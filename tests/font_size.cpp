// SPDX-License-Identifier: GPL-2.0-or-later
#include "FontSize.h"
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif
int main()
{
	using namespace TVTest::Style;
	const int low = (std::numeric_limits<int>::min)();
	bool ok = MakeFontPointSize(0) == IntValue(0, UnitType::Undefined)
		&& MakeFontPointSize(-12) == IntValue(-12, UnitType::Point)
		&& FontSizeFromLogHeight(-18, 96) == MakeFontPointSize(14)
		&& FontSizeFromLogHeight(18, 96) == MakeFontPointSize(14)
		&& FontSizeFromLogHeight(1, 144) == MakeFontPointSize(1)
		&& FontSizeFromLogHeight(0, 96) == MakeFontPointSize(0)
		&& !FontSizeFromLogHeight(18, 0) && !FontSizeFromLogHeight(18, -1)
		&& !FontSizeFromLogHeight(low, 72)
		&& FontSizeFromLogHeight(low, 96) == MakeFontPointSize(1610612736);
	for (int height = -1000; height <= 1000; ++height)
		for (int dpi : {72, 96, 120, 144, 168, 192, 240, 288}) {
			const int magnitude = height < 0 ? -height : height;
#ifdef _WIN32
			const int expected = MulDiv(magnitude, 72, dpi);
#else
			const int expected = static_cast<int>((static_cast<double>(magnitude) * 72 / dpi) + 0.5);
#endif
			ok &= FontSizeFromLogHeight(height, dpi) == MakeFontPointSize(expected);
		}
	if (!ok) std::cerr << "Font size or MulDiv rounding differs\n";
	return ok ? 0 : 1;
}
