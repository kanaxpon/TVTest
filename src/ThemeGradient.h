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


#ifndef TVTEST_THEME_GRADIENT_H
#define TVTEST_THEME_GRADIENT_H

#include "DrawColor.h"
#include <utility>

namespace TVTest
{
	namespace Theme
	{
		typedef DrawUtil::RGBA ThemeColor;

		struct SolidStyle
		{
			ThemeColor Color;

			SolidStyle() = default;
			SolidStyle(const ThemeColor &color) : Color(color) {}

			bool operator==(const SolidStyle &Op) const noexcept = default;
		};

		enum class GradientType {
			Normal,
			Glossy,
			Interlaced,
		};

		enum class GradientDirection {
			Horz,
			Vert,
			HorzMirror,
			VertMirror,
		};

		struct GradientStyle
		{
			enum class RotateType {
				Left,
				Right,
				OneEighty,
			};

			GradientType Type = GradientType::Normal;
			GradientDirection Direction = GradientDirection::Horz;
			ThemeColor Color1;
			ThemeColor Color2;

			GradientStyle() = default;
			GradientStyle(
				GradientType type, GradientDirection dir,
				const ThemeColor &color1, const ThemeColor &color2)
				: Type(type)
				, Direction(dir)
				, Color1(color1)
				, Color2(color2)
			{
			}

			bool operator==(const GradientStyle &Op) const noexcept = default;

			bool IsSolid() const { return Type == GradientType::Normal && Color1 == Color2; }
			void Rotate(RotateType Rotate);
		};

	} // namespace Theme
} // namespace TVTest

namespace TVTest::Theme
{
inline void GradientStyle::Rotate(RotateType Rotate)
{
	if (Rotate == RotateType::Left || Rotate == RotateType::Right) {
		switch (Direction) {
		case GradientDirection::Horz:       Direction = GradientDirection::Vert;       break;
		case GradientDirection::Vert:       Direction = GradientDirection::Horz;       break;
		case GradientDirection::HorzMirror: Direction = GradientDirection::VertMirror; break;
		case GradientDirection::VertMirror: Direction = GradientDirection::HorzMirror; break;
		}
	}
	if ((Rotate == RotateType::Left || Rotate == RotateType::OneEighty)
			&& (Direction == GradientDirection::Horz || Direction == GradientDirection::Vert))
		std::swap(Color1, Color2);
}

} // namespace TVTest::Theme

#endif
