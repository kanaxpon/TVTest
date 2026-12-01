// SPDX-License-Identifier: GPL-2.0-or-later
#include "ThemeStyle.h"
#include <iostream>

namespace {
namespace Theme = TVTest::Theme;
using Color = Theme::ThemeColor;

bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}
}

int main()
{
	bool ok = true;
	const Theme::FillStyle none;
	const Theme::FillStyle red(Theme::SolidStyle(Color(255, 0, 0)));
	const Theme::FillStyle blue(Theme::SolidStyle(Color(0, 0, 255)));
	const Theme::FillStyle gradient(Theme::GradientStyle(Theme::GradientType::Normal,
		Theme::GradientDirection::Horz, Color(255, 0, 0), Color(0, 0, 255)));
	ok &= Check(none.GetSolidColor() == Color() && red.GetSolidColor() == Color(255, 0, 0)
		&& gradient.GetSolidColor() == Color(128, 0, 127), "Shared solid-color extraction differs");
	ok &= Check(Theme::MixStyle(red, blue, 0) == blue && Theme::MixStyle(red, blue, 255) == red
		&& Theme::MixStyle(none, red, 255) == red, "Shared style endpoint/None behavior differs");
	ok &= Check(Theme::MixStyle(red, blue).Solid.Color == Color(128, 0, 127), "Shared solid style blend differs");
	const auto mixed = Theme::MixStyle(gradient, Theme::FillStyle(Theme::SolidStyle(Color(0, 255, 0))));
	ok &= Check(mixed.Type == Theme::FillType::Gradient && mixed.Gradient.Color1 == Color(128, 127, 0)
		&& mixed.Gradient.Color2 == Color(0, 127, 128), "Shared gradient/solid blend differs");
	Theme::BackgroundStyle background(gradient, Theme::BorderStyle(Theme::BorderType::Raised, Color(128, 128, 128)));
	ok &= Check(background.Fill == gradient && background.Border.Width == Theme::BorderWidth(1),
		"Shared background constructor/default widths differ");
#ifdef _WIN32
	const Color native(RGB(10, 30, 50));
	ok &= Check(native == Color(10, 30, 50) && static_cast<COLORREF>(native) == RGB(10, 30, 50),
		"Windows COLORREF conversion changed");
#endif
	return ok ? 0 : 1;
}
