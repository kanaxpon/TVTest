// SPDX-License-Identifier: GPL-2.0-or-later
#include "ColorSchemeFallback.h"
#include <array>
#include <iostream>

namespace D = TVTest::ColorSchemeData;
using Color = TVTest::Theme::ThemeColor;
bool Check(bool ok, const char *message) { if (!ok) std::cerr << message << '\n'; return ok; }
int main()
{
	bool ok = true;
	for (const auto &map : D::ColorMap)
		ok &= Check(map.To >= 0 && map.To < D::NUM_COLORS && map.From >= 0 && map.From < D::NUM_COLORS, "Copy map out of range");
	for (const auto &map : D::MixMap)
		ok &= Check(map.To >= 0 && map.To < D::NUM_COLORS && map.From1 >= 0 && map.From1 < D::NUM_COLORS && map.From2 >= 0 && map.From2 < D::NUM_COLORS, "Mix map out of range");
	std::array<Color, D::NUM_COLORS> colors;
	colors.fill(Color(9, 8, 7));
	std::bitset<D::NUM_COLORS> loaded;
	int mixes = 0;
	const auto mix = [&](Color a, Color b) { ++mixes; return TVTest::Theme::MixColor(a, b); };
	const auto apply = [&] { D::ApplyColorFallbacks(std::span(colors), loaded, mix); };
	apply();
	ok &= Check(loaded.none() && mixes == 0 && colors[D::COLOR_STATUSBORDER] == Color(9, 8, 7), "Absent sources changed defaults");
	colors[D::COLOR_STATUSBACK1] = Color(10, 20, 30);
	loaded.set(D::COLOR_STATUSBACK1);
	apply();
	ok &= Check(!loaded.test(D::COLOR_STATUSBORDER) && mixes == 0 && !loaded.test(D::COLOR_STATUSBACK2), "Missing second source mixed or filled early");
	colors[D::COLOR_STATUSBACK2] = Color(30, 60, 90);
	loaded.set(D::COLOR_STATUSBACK2);
	apply();
	ok &= Check(loaded.test(D::COLOR_STATUSBOTTOMITEMBACK1) && loaded.test(D::COLOR_STATUSBOTTOMITEMBACK2)
		&& loaded.test(D::COLOR_STATUSBOTTOMITEMBORDER) && colors[D::COLOR_STATUSBOTTOMITEMBORDER] == Color(30, 60, 90), "Ordered transitive copy/flags differ");
	ok &= Check(mixes == 1 && loaded.test(D::COLOR_STATUSBORDER) && colors[D::COLOR_STATUSBORDER] == Color(19, 39, 59), "Mixed border/loaded flag differs");
	colors[D::COLOR_STATUSBOTTOMITEMBACK1] = Color(100, 101, 102);
	colors[D::COLOR_STATUSBORDER] = Color(1, 2, 3);
	apply();
	ok &= Check(colors[D::COLOR_STATUSBOTTOMITEMBACK1] == Color(100, 101, 102)
		&& colors[D::COLOR_STATUSBORDER] == Color(1, 2, 3) && mixes == 1, "Explicit destination was overwritten");
	std::array<TVTest::Theme::FillStyle, D::NUM_GRADIENTS> fills;
	for (auto &fill : fills) fill.Gradient.Type = TVTest::Theme::GradientType::Glossy;
	loaded.reset(); colors.fill(Color(9, 8, 7));
	const auto gradientFallbacks = [&] { D::ApplyGradientColorFallbacks(std::span(colors), loaded, std::span(fills)); };
	gradientFallbacks();
	ok &= Check(loaded.none() && fills[D::GRADIENT_STATUSBACK].Gradient.Type == TVTest::Theme::GradientType::Glossy,
		"Absent gradient source reset styles");
	loaded.set(D::COLOR_STATUSBACK1); colors[D::COLOR_STATUSBACK1] = Color(10, 20, 30);
	gradientFallbacks();
	ok &= Check(loaded.test(D::COLOR_STATUSBACK2) && colors[D::COLOR_STATUSBACK2] == Color(10, 20, 30)
		&& fills[D::GRADIENT_STATUSBACK].Gradient.Type == TVTest::Theme::GradientType::Normal, "Gradient color2 fallback/reset differs");
	colors[D::COLOR_STATUSBACK2] = Color(30, 60, 90);
	fills[D::GRADIENT_STATUSBACK].Gradient.Type = TVTest::Theme::GradientType::Glossy;
	gradientFallbacks();
	ok &= Check(colors[D::COLOR_STATUSBACK2] == Color(30, 60, 90)
		&& fills[D::GRADIENT_STATUSBACK].Gradient.Type == TVTest::Theme::GradientType::Glossy, "Explicit color2/gradient overwritten");
	return ok ? 0 : 1;
}
