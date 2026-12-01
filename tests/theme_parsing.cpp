// SPDX-License-Identifier: GPL-2.0-or-later
#include "ThemeParsing.h"
#include <iostream>
#include <string>

namespace {
namespace T = TVTest::Theme;
bool Check(bool ok, const char *message) { if (!ok) std::cerr << message << '\n'; return ok; }
template<typename C> std::basic_string<C> Text(const char *s) { std::basic_string<C> t; while (*s) t += C(*s++); return t; }
template<typename C> bool Rules()
{
	using View = std::basic_string_view<C>;
	const auto text = [](const char *s) { return Text<C>(s); };
	bool ok = Check(T::ParseFillType(View(text("NoNe"))) == T::FillType::None
		&& T::ParseFillType(View(text("solid"))) == T::FillType::Solid
		&& T::ParseFillType(View(text("GRADIENT"))) == T::FillType::Gradient, "Fill token mapping differs");
	ok &= Check(T::ParseGradientType(View(text("normal"))) == T::GradientType::Normal
		&& T::ParseGradientType(View(text("Glossy"))) == T::GradientType::Glossy
		&& T::ParseGradientType(View(text("INTERLACED"))) == T::GradientType::Interlaced, "Gradient token mapping differs");
	ok &= Check(T::ParseGradientDirection(View(text("horizontal"))) == T::GradientDirection::Horz
		&& T::ParseGradientDirection(View(text("vertical"))) == T::GradientDirection::Vert
		&& T::ParseGradientDirection(View(text("Horizontal-Mirror"))) == T::GradientDirection::HorzMirror
		&& T::ParseGradientDirection(View(text("VERTICAL-MIRROR"))) == T::GradientDirection::VertMirror, "Direction token mapping differs");
	ok &= Check(T::ParseBorderType(View(text("none"))) == T::BorderType::None
		&& T::ParseBorderType(View(text("SOLID"))) == T::BorderType::Solid
		&& T::ParseBorderType(View(text("sunken"))) == T::BorderType::Sunken
		&& T::ParseBorderType(View(text("Raised"))) == T::BorderType::Raised, "Border token mapping differs");
	for (const char *s : {"", " solid", "solid ", "\"solid\"", "solid;comment", "0", "unknown"})
		ok &= Check(!T::ParseFillType(View(text(s))) && !T::ParseBorderType(View(text(s))), "Invalid/trimmed token accepted");
	ok &= Check(!T::ParseGradientDirection(View(text("horz"))) && !T::ParseGradientType(View(text("glossy "))), "Alias/trimmed gradient accepted");
	const auto exact = [](View, std::wstring_view) { return false; };
	ok &= Check(!T::ParseFillType(View(text("solid")), exact), "Caller comparator ignored");
	return ok;
}
}
int main() { return Rules<char>() && Rules<wchar_t>() && Rules<char16_t>() ? 0 : 1; }
