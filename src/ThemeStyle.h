/*
  TVTest
  Copyright(c) 2008-2020 DBCTRADO

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/


#ifndef TVTEST_THEME_STYLE_H
#define TVTEST_THEME_STYLE_H

#include "ThemeGradient.h"
#include "ThemeBorder.h"

namespace TVTest
{
	namespace Theme
	{
		enum class FillType {
			None,
			Solid,
			Gradient,
		};

		struct FillStyle
		{
			FillType Type = FillType::None;
			SolidStyle Solid;
			GradientStyle Gradient;

			FillStyle() = default;
			FillStyle(const SolidStyle &solid) : Type(FillType::Solid), Solid(solid) {}
			FillStyle(const GradientStyle &gradient) : Type(FillType::Gradient), Gradient(gradient) {}

			bool operator==(const FillStyle &Op) const noexcept = default;

			ThemeColor GetSolidColor() const;
		};

		struct BackgroundStyle
		{
			FillStyle Fill;
			BorderStyle Border;

			BackgroundStyle() = default;
			BackgroundStyle(const FillStyle &fill, const BorderStyle &border) : Fill(fill), Border(border) {}
			BackgroundStyle(const FillStyle &fill) : Fill(fill) {}

			bool operator==(const BackgroundStyle &Op) const noexcept = default;
		};

		struct ForegroundStyle
		{
			FillStyle Fill;

			ForegroundStyle() = default;
			ForegroundStyle(const FillStyle &fill) : Fill(fill) {}

			bool operator==(const ForegroundStyle &Op) const noexcept = default;
		};

		struct Style
		{
			BackgroundStyle Back;
			ForegroundStyle Fore;

			Style() = default;
			Style(const BackgroundStyle &back, const ForegroundStyle &fore) : Back(back), Fore(fore) {}

			bool operator==(const Style &Op) const noexcept = default;
		};

	} // namespace Theme
} // namespace TVTest

namespace TVTest::Theme
{
inline ThemeColor FillStyle::GetSolidColor() const
{
	switch (Type) {
	case FillType::None:
		break;
	case FillType::Solid:
		return Solid.Color;

	case FillType::Gradient:
		return MixColor(Gradient.Color1, Gradient.Color2);
	}

	return ThemeColor();
}

inline FillStyle MixStyle(const FillStyle &Style1, const FillStyle &Style2, std::uint8_t Ratio = 128)
{
	if (Ratio == 0 || Style1.Type == FillType::None)
		return Style2;
	if (Ratio == 255 || Style2.Type == FillType::None)
		return Style1;

	if (Style1.Type == Style2.Type) {
		switch (Style1.Type) {
		case FillType::None:
			break;
		case FillType::Solid:
			return FillStyle(SolidStyle(MixColor(Style1.Solid.Color, Style2.Solid.Color, Ratio)));

		case FillType::Gradient:
			if (Style1.Gradient.Type == Style2.Gradient.Type
					&& Style1.Gradient.Direction == Style2.Gradient.Direction) {
				return FillStyle(
					GradientStyle(
						Style1.Gradient.Type,
						Style1.Gradient.Direction,
						MixColor(Style1.Gradient.Color1, Style2.Gradient.Color1, Ratio),
						MixColor(Style1.Gradient.Color2, Style2.Gradient.Color2, Ratio)));
			}
			break;
		}
	}

	if (Style1.Type == FillType::Gradient && Style2.Type == FillType::Solid) {
		FillStyle Style(Style1);
		Style.Gradient.Color1 = MixColor(Style1.Gradient.Color1, Style2.Solid.Color, Ratio);
		Style.Gradient.Color2 = MixColor(Style1.Gradient.Color2, Style2.Solid.Color, Ratio);
		return Style;
	}
	if (Style1.Type == FillType::Solid && Style2.Type == FillType::Gradient) {
		FillStyle Style(Style2);
		Style.Gradient.Color1 = MixColor(Style1.Solid.Color, Style2.Gradient.Color1, Ratio);
		Style.Gradient.Color2 = MixColor(Style1.Solid.Color, Style2.Gradient.Color2, Ratio);
		return Style;
	}

	return FillStyle(SolidStyle(MixColor(Style1.GetSolidColor(), Style2.GetSolidColor(), Ratio)));
}
} // namespace TVTest::Theme

#endif
