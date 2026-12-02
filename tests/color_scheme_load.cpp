// SPDX-License-Identifier: GPL-2.0-or-later
#include "ColorSchemeLoad.h"
#include "ColorSchemeStyle.h"
#include <iostream>
#include <map>
#include <vector>

namespace D = TVTest::ColorSchemeData;
namespace T = TVTest::Theme;
bool Check(bool ok, const char *message) { if (!ok) std::cerr << message << '\n'; return ok; }
int main()
{
	std::array<std::uint32_t, D::NUM_COLORS> colors;
	std::array<T::FillStyle, D::NUM_GRADIENTS> fills;
	std::array<T::BorderType, D::NUM_BORDERS> borders;
	std::bitset<D::NUM_COLORS> loaded; loaded.set();
	D::StateView<std::uint32_t, T::FillStyle> state{colors, loaded, fills, borders};
	const auto convert = [](std::uint32_t c) { return c; };
	D::SetDefaultValues(state, convert);
	bool ok = Check(loaded.all() && colors[D::COLOR_STATUSBACK1] == 0x333333
		&& borders[D::BORDER_STATUS] == D::CustomDefaultBorders[D::BORDER_STATUS], "SetDefault lifecycle differs");
	using Key = std::pair<std::wstring, std::wstring>;
	std::map<Key, std::wstring> values{{{L"ColorScheme", L"StatusBack"}, L"#0a141e"},
		{{L"ColorScheme", L"StatusBack2"}, L"#1e3c5a"}, {{L"ColorScheme", L"TitleBarBackGradient"}, L"glossy"},
		{{L"ColorScheme", L"StatusItemBorder"}, L"#123456"}, {{L"Style", L"StatusItemBorder"}, L"raised"}};
	std::vector<Key> queries;
	const auto get = [&](std::wstring_view section, const std::wstring &name) -> std::optional<std::wstring_view> {
		Key key{std::wstring(section), name}; queries.push_back(key);
		const auto it = values.find(key); if (it == values.end()) return std::nullopt; return it->second;
	};
	const auto mix = [](std::uint32_t a, std::uint32_t b) {
		std::uint32_t c = 0;
		for (unsigned int shift : {0U, 8U, 16U})
			c |= (((((a >> shift) & 255) * 128 + ((b >> shift) & 255) * 127) / 255) << shift);
		return c;
	};
	D::LoadValues(state, false, get, convert, mix);
	ok &= Check(colors[D::COLOR_STATUSBORDER] == 0x3b2713 && colors[D::COLOR_STATUSBOTTOMITEMBORDER] == 0x5a3c1e
		&& colors[D::COLOR_TITLEBARBACK1] == colors[D::COLOR_STATUSBACK1]
		&& fills[D::GRADIENT_TITLEBARBACK].Gradient.Type == T::GradientType::Normal,
		"Whole load order/color1-gated settings override differs");
	ok &= Check(borders[D::BORDER_SIDEBARITEM] == T::BorderType::Raised && loaded.test(D::COLOR_SIDEBARITEMBORDER), "Late border phase missing");
	ok &= Check(queries.front() == Key{L"ColorScheme", L"StatusBack"}
		&& queries[D::NUM_COLORS] == Key{L"ColorScheme", L"StatusBackStyle"}
		&& queries[D::NUM_COLORS + D::NUM_GRADIENTS * 3].first == L"Style", "Whole getter phase order changed");
	// No SetDefault on reload: absent values retain their previous colors.
	colors[D::COLOR_STATUSBACK1] = 0x123456;
	values.clear(); queries.clear();
	D::LoadValues(state, false, get, convert, mix);
	ok &= Check(colors[D::COLOR_STATUSBACK1] == 0x123456 && !loaded.test(D::COLOR_STATUSBACK1)
		&& borders[D::BORDER_STATUS] == D::Borders[D::BORDER_STATUS].DefaultType, "Reload unexpectedly reset colors or retained custom border defaults");
	const auto colorView = std::span<const std::uint32_t, D::NUM_COLORS>(colors);
	const auto fillView = std::span<const T::FillStyle, D::NUM_GRADIENTS>(fills);
	const auto borderView = std::span<const T::BorderType, D::NUM_BORDERS>(borders);
	T::FillStyle output;
	output.Solid.Color = T::ThemeColor(9, 8, 7);
	fills[D::GRADIENT_STATUSBACK].Type = T::FillType::Solid;
	ok &= Check(D::GetFillStyle(colorView, fillView, D::GRADIENT_STATUSBACK, &output, D::ToThemeColor)
		&& output.Type == T::FillType::Solid && output.Solid.Color == T::ThemeColor(9, 8, 7)
		&& output.Gradient.Color1 == D::ToThemeColor(colors[D::COLOR_STATUSBACK1]), "Original fill getter/retained solid color differs");
	const auto saved = output;
	ok &= Check(!D::GetFillStyle(colorView, fillView, -1, &output, D::ToThemeColor) && output == saved
		&& !D::GetFillStyle(colorView, fillView, 0, nullptr, D::ToThemeColor), "Invalid fill output changed");
	T::BorderStyle border;
	border.Width.Left = TVTest::Style::IntValue(3);
	ok &= Check(D::GetBorderStyle(colorView, borderView, D::BORDER_STATUS, &border, D::ToThemeColor)
		&& border.Width.Left == TVTest::Style::IntValue(3), "Border getter reset widths");
	ok &= Check(D::GetBorderStyle(colorView, borderView, D::BORDER_PROGRAMGUIDE_TIMEBUTTON, &border, D::ToThemeColor)
		&& border.Color == T::ThemeColor(), "No-color border not transparent");
	return ok ? 0 : 1;
}
