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


#ifndef TVTEST_THEME_BORDER_H
#define TVTEST_THEME_BORDER_H

#include "ThemeGradient.h"
#include "StyleValue.h"

namespace TVTest
{
	namespace Theme
	{
		enum class BorderType {
			None,
			Solid,
			Sunken,
			Raised,
		};

		struct BorderWidth
		{
			Style::IntValue Left   {1};
			Style::IntValue Top    {1};
			Style::IntValue Right  {1};
			Style::IntValue Bottom {1};

			BorderWidth() = default;
			BorderWidth(int Width) : Left(Width), Top(Width), Right(Width), Bottom(Width) {}

			bool operator==(const BorderWidth &Op) const noexcept = default;
		};

		struct BorderStyle
		{
			BorderType Type = BorderType::None;
			ThemeColor Color;
			BorderWidth Width;

			BorderStyle() = default;
			BorderStyle(BorderType type, const ThemeColor &color) : Type(type), Color(color) {}

			bool operator==(const BorderStyle &Op) const noexcept = default;
		};

	} // namespace Theme
} // namespace TVTest

namespace TVTest::Theme
{
inline std::uint8_t RGBIntensity(const ThemeColor &Color)
{
	return static_cast<std::uint8_t>((Color.Red * 19672 + Color.Green * 38621 + Color.Blue * 7500) >> 16);
}

inline ThemeColor GetHighlightColor(const ThemeColor &Color)
{
	return MixColor(ThemeColor(255, 255, 255), Color, 48 + RGBIntensity(Color) / 3);
}

inline ThemeColor GetShadowColor(const ThemeColor &Color)
{
	return MixColor(Color, ThemeColor(0, 0, 0), 96 + RGBIntensity(Color) / 2);
}

} // namespace TVTest::Theme

#endif
