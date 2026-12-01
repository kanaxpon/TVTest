// SPDX-License-Identifier: GPL-2.0-or-later
#include "ColorSchemeSettings.h"
#include <array>
#include <iostream>
#include <map>
#include <vector>

namespace D = TVTest::ColorSchemeData;
namespace T = TVTest::Theme;
bool Check(bool ok, const char *message) { if (!ok) std::cerr << message << '\n'; return ok; }
template<typename C> std::basic_string<C> Text(const char *s) { std::basic_string<C> t; while (*s) t += C(*s++); return t; }
template<typename C> bool Rules()
{
	using View = std::basic_string_view<C>;
	bool baseOK = Check(D::ParseLightBase(View(Text<C>("DARK"))) == false
		&& D::ParseLightBase(View(Text<C>("Light"))) == true
		&& !D::ParseLightBase(View(Text<C>(" light"))) && !D::ParseLightBase(View(Text<C>("dark ")))
		&& !D::ParseLightBase(View(Text<C>(""))), "Base token/whitespace rule differs");
	std::array<T::FillStyle, D::NUM_GRADIENTS> fills;
	for (auto &fill : fills) { fill.Type = T::FillType::None; fill.Gradient.Color1 = T::ThemeColor(1, 2, 3); }
	std::map<std::wstring, std::basic_string<C>> values;
	values[L"TitleBarBackStyle"] = Text<C>("solid");
	values[L"TitleBarBackGradient"] = Text<C>("GLOSSY");
	values[L"TitleBarBackGradientDirection"] = Text<C>("horizontal-mirror");
	values[L"SideBarBackGradient"] = Text<C>("interlaced");
	values[L"SideBarCheckBackGradient"] = Text<C>(""); // Present-invalid must NOT inherit.
	values[L"SideBarCheckBackGradientDirection"] = Text<C>(" vertical");
	std::vector<std::wstring> queries;
	const auto get = [&](const std::wstring &key) -> std::optional<std::basic_string_view<C>> {
		queries.push_back(key);
		const auto it = values.find(key);
		if (it == values.end()) return std::nullopt;
		return it->second;
	};
	D::LoadFillSettings(std::span(fills), get);
	bool ok = Check(fills[D::GRADIENT_TITLEBARBACK].Type == T::FillType::Solid
		&& fills[D::GRADIENT_TITLEBARICON].Type == T::FillType::Gradient
		&& fills[D::GRADIENT_TITLEBARICON].Gradient.Type == T::GradientType::Glossy
		&& fills[D::GRADIENT_TITLEBARICON].Gradient.Direction == T::GradientDirection::HorzMirror,
		"Absent-only inheritance or fill default differs");
	ok &= Check(fills[D::GRADIENT_SIDEBARCHECKBACK].Gradient.Type == T::GradientType::Normal
		&& fills[D::GRADIENT_SIDEBARCHECKBACK].Gradient.Direction == D::Gradients[D::GRADIENT_SIDEBARCHECKBACK].Direction,
		"Empty/invalid value inherited instead of keeping default");
	ok &= Check(queries.size() == D::NUM_GRADIENTS * 3 && queries[0] == L"StatusBackStyle"
		&& queries[1] == L"StatusBackGradient" && queries[2] == L"StatusBackGradientDirection", "Settings lookup order/key changed");
	for (const auto &query : queries) {
		ok &= Check(query.size() < 128, "Shared key exceeds original name buffer");
		for (wchar_t c : query) ok &= Check(c > 0 && c < 128, "Non-ASCII metadata key");
	}
	for (const auto &fill : fills)
		ok &= Check(fill.Gradient.Color1 == T::ThemeColor(1, 2, 3), "Settings reset unrelated color data");
	values[L"TitleBarIconBackGradient"] = Text<C>("bad");
	D::LoadFillSettings(std::span(fills), get);
	ok &= Check(fills[D::GRADIENT_TITLEBARICON].Gradient.Type == T::GradientType::Normal
		&& fills[D::GRADIENT_TITLEBARICON].Gradient.Direction == T::GradientDirection::HorzMirror,
		"Present-invalid icon setting inherited parent's gradient");
	values.clear();
	values[L"TitleBarBackType"] = Text<C>("none"); // Save key is not a read alias.
	D::LoadFillSettings(std::span(fills), get);
	ok &= Check(fills[D::GRADIENT_TITLEBARBACK].Type == T::FillType::Gradient
		&& fills[D::GRADIENT_TITLEBARICON].Gradient.Type == T::GradientType::Normal, "Second load retained stale settings");
	return ok && baseOK;
}
int main() { return Rules<char>() && Rules<wchar_t>() && Rules<char16_t>() ? 0 : 1; }
