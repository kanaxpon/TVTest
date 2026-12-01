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
	// Color1 alone gates the entire inherited fill/color pair, including color2.
	loaded.reset();
	const auto &source = D::Gradients[D::GRADIENT_STATUSBACK];
	const auto &target = D::Gradients[D::GRADIENT_TITLEBARBACK];
	colors[source.Color1] = Color(11, 22, 33); colors[source.Color2] = Color(44, 55, 66);
	loaded.set(source.Color1); loaded.set(source.Color2); loaded.set(target.Color2);
	colors[target.Color2] = Color(100, 100, 100);
	fills[D::GRADIENT_STATUSBACK].Type = TVTest::Theme::FillType::Solid;
	fills[D::GRADIENT_STATUSBACK].Gradient.Direction = TVTest::Theme::GradientDirection::HorzMirror;
	D::ApplyGradientInheritance(std::span(colors), loaded, std::span(fills));
	ok &= Check(colors[target.Color1] == Color(11, 22, 33) && colors[target.Color2] == Color(44, 55, 66)
		&& loaded.test(target.Color1) && fills[D::GRADIENT_TITLEBARBACK] == fills[D::GRADIENT_STATUSBACK]
		&& loaded.test(D::Gradients[D::GRADIENT_TITLEBARICON].Color1), "Ordered gradient inheritance/color2 overwrite differs");
	colors[target.Color1] = Color(1, 2, 3);
	D::ApplyGradientInheritance(std::span(colors), loaded, std::span(fills));
	ok &= Check(colors[target.Color1] == Color(1, 2, 3), "Explicit gradient color1 overwritten");

	std::array<TVTest::Theme::BorderType, D::NUM_BORDERS> borders;
	borders.fill(TVTest::Theme::BorderType::None);
	std::array<bool, D::NUM_BORDERS> borderLoaded{};
	const int borderFrom = D::BORDER_STATUSITEM, borderTo = D::BORDER_SIDEBARITEM;
	borders[borderFrom] = TVTest::Theme::BorderType::Raised; borderLoaded[borderFrom] = true;
	loaded.reset(); colors[D::Borders[borderFrom].Color] = Color(7, 8, 9); loaded.set(D::Borders[borderFrom].Color);
	D::ApplyBorderInheritance(std::span(colors), loaded, std::span(borders), std::span<const bool, D::NUM_BORDERS>(borderLoaded));
	ok &= Check(borders[borderTo] == TVTest::Theme::BorderType::Raised && !borderLoaded[borderTo]
		&& loaded.test(D::Borders[borderTo].Color) && colors[D::Borders[borderTo].Color] == Color(7, 8, 9), "Border type/color flags differ");
	borderLoaded[borderTo] = true; borders[borderTo] = TVTest::Theme::BorderType::Sunken;
	loaded.reset(); loaded.set(D::Borders[borderFrom].Color);
	D::ApplyBorderInheritance(std::span(colors), loaded, std::span(borders), std::span<const bool, D::NUM_BORDERS>(borderLoaded));
	ok &= Check(borders[borderTo] == TVTest::Theme::BorderType::Sunken && loaded.test(D::Borders[borderTo].Color), "Explicit border type blocked independent color copy");
	for (const auto map : D::GradientMap)
		ok &= Check(map.To >= 0 && map.To < D::NUM_GRADIENTS && map.From >= 0 && map.From < D::NUM_GRADIENTS
			&& D::Gradients[map.To].Color1 >= 0 && D::Gradients[map.From].Color1 >= 0, "Gradient map indices invalid");
	for (const auto map : D::BorderMap)
		ok &= Check(map.To >= 0 && map.To < D::NUM_BORDERS && map.From >= 0 && map.From < D::NUM_BORDERS
			&& D::Borders[map.To].Color >= 0 && D::Borders[map.From].Color >= 0, "Border map indices invalid");
	const auto convert = [](std::uint32_t packed) { return Color(packed & 255, (packed >> 8) & 255, (packed >> 16) & 255); };
	for (bool light : {false, true}) {
		loaded.reset(); colors.fill(Color(3, 2, 1));
		loaded.set(D::COLOR_STATUSBACK1);
		D::ApplyBaseColorFallbacks(std::span(colors), loaded, light, convert);
		ok &= Check(colors[D::COLOR_STATUSBACK1] == Color(3, 2, 1), "Base fallback overwrote explicit color");
		for (std::size_t i = 0; i < std::size(D::Colors); ++i) {
			if (i == D::COLOR_STATUSBACK1) continue;
			const auto &info = D::Colors[i];
			const bool fallback = info.DefaultColor != info.DefaultLightColor && info.DefaultLightColor != D::InvalidColor;
			ok &= Check(loaded.test(i) == fallback && colors[i] == (fallback ? convert(light ? info.DefaultLightColor : info.DefaultColor) : Color(3, 2, 1)),
				"Base fallback eligibility/value/flag differs");
		}
	}
	return ok ? 0 : 1;
}
