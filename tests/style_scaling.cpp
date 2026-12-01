// SPDX-License-Identifier: GPL-2.0-or-later
#include "StyleScaling.h"
#include <iostream>
#include <limits>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
using namespace TVTest::Style;
bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}
}

int main()
{
	using namespace TVTest::Style;
	bool ok = true;
	struct Case { int value; UnitType unit; int dpi; int expected; };
	// Golden dimensions: default status-bar padding=4, icon width=16;
	// source: data/TVTest.style.ini. The point/dp cases pin the unit definitions.
	const Case cases[] = {
		{4, UnitType::LogicalPixel, 96, 4}, {4, UnitType::LogicalPixel, 144, 6},
		{16, UnitType::LogicalPixel, 192, 32}, {4, UnitType::PhysicalPixel, 192, 4},
		{12, UnitType::Point, 96, 16}, {12, UnitType::Point, 144, 24},
		{160, UnitType::DIP, 144, 144}, {1, UnitType::LogicalPixel, 144, 2},
		{-1, UnitType::LogicalPixel, 144, -2}, {-3, UnitType::LogicalPixel, 144, -5},
		{1, UnitType::Point, 108, 2}, {-1, UnitType::Point, 108, -2},
		{1, UnitType::DIP, 80, 1}, {-1, UnitType::DIP, 80, -1},
		{0, UnitType::LogicalPixel, 192, 0}, {-1, UnitType::PhysicalPixel, 96, -1},
		{(std::numeric_limits<int>::min)(), UnitType::LogicalPixel, 96, (std::numeric_limits<int>::min)()},
		{(std::numeric_limits<int>::max)(), UnitType::LogicalPixel, 96, (std::numeric_limits<int>::max)()}
	};
	for (const auto &test : cases) {
		const auto result = ToPhysicalPixels(IntValue(test.value, test.unit), test.dpi);
		ok &= Check(result && *result == test.expected, "Style unit/rounding differs from golden value");
	}
	ok &= Check(!ToPhysicalPixels(IntValue(1), 0) && !ToPhysicalPixels(IntValue(1), -1), "Invalid DPI accepted");
	ok &= Check(!ToPhysicalPixels(IntValue{}, 96), "Undefined unit accepted");
	ok &= Check(!ToPhysicalPixels(IntValue(1, static_cast<UnitType>(99)), 96), "Unknown unit accepted");
	ok &= Check(!ToPhysicalPixels(IntValue((std::numeric_limits<int>::max)()), (std::numeric_limits<int>::max)()),
		"Positive overflow accepted");
	ok &= Check(!ToPhysicalPixels(IntValue((std::numeric_limits<int>::min)()), (std::numeric_limits<int>::max)()),
		"Negative overflow accepted");
#ifdef _WIN32
	// Compare against the actual platform API, independently of the port's
	// rounding implementation. Bounded values keep results unambiguously valid.
	for (int dpi : {72, 96, 120, 144, 168, 192, 240, 384}) {
		for (int denominator : {72, 96, 160}) {
			const auto unit = denominator == 72 ? UnitType::Point
				: denominator == 96 ? UnitType::LogicalPixel : UnitType::DIP;
			for (int value = -10000; value <= 10000; ++value) {
				const auto result = ToPhysicalPixels(IntValue(value, unit), dpi);
				if (!result || *result != ::MulDiv(value, dpi, denominator)) {
					std::cerr << "MulDiv comparison failed: " << value << ' ' << dpi << ' ' << denominator << '\n';
					return 1;
				}
			}
		}
	}
#endif
	return ok ? 0 : 1;
}
