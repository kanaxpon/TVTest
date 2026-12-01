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


#ifndef TVTEST_DRAW_COLOR_H
#define TVTEST_DRAW_COLOR_H

#include <cstdint>
#ifdef _WIN32
#include <windows.h>
#endif

namespace TVTest
{
	namespace DrawUtil
	{

		struct RGBA
		{
			std::uint8_t Red   = 0;
			std::uint8_t Green = 0;
			std::uint8_t Blue  = 0;
			std::uint8_t Alpha = 0;

			RGBA() = default;
			RGBA(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a = 255) : Red(r), Green(g), Blue(b), Alpha(a) {}
#ifdef _WIN32
			RGBA(COLORREF c) : Red(GetRValue(c)), Green(GetGValue(c)), Blue(GetBValue(c)), Alpha(255) {}
#endif

			bool operator==(const RGBA &op) const noexcept = default;

#ifdef _WIN32
			operator COLORREF() const { return GetCOLORREF(); }
#endif

			void Set(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a = 255) { Red = r; Green = g; Blue = b; Alpha = a; }
#ifdef _WIN32
			COLORREF GetCOLORREF() const { return RGB(Red, Green, Blue); }
#endif
		};

		// 塗りつぶしの方向
		enum class FillDirection {
			Horz,       // 水平方向
			Vert,       // 垂直方向
			HorzMirror, // 左右対称
			VertMirror, // 上下対称
		};

	} // namespace DrawUtil
} // namespace TVTest

#endif
