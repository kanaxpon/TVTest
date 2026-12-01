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


#ifndef TVTEST_STYLE_VALUE_H
#define TVTEST_STYLE_VALUE_H

namespace TVTest
{
	namespace Style
	{
		enum class UnitType {
			Undefined,
			LogicalPixel,
			PhysicalPixel,
			Point,
			DIP,
		};

		template<typename T> struct ValueTemplate
		{
			T Value {};
			UnitType Unit = UnitType::Undefined;

			ValueTemplate() = default;
			ValueTemplate(T v, UnitType u = UnitType::LogicalPixel) : Value(v), Unit(u) {}

			operator T() const { return Value; }
			ValueTemplate<T> &operator=(T v) { Value = v; return *this; }

			bool operator==(const ValueTemplate<T> &o) const = default;
			bool operator==(T v) const { return Value == v; }
			bool operator!=(T v) const { return Value != v; }
		};

		typedef ValueTemplate<int> IntValue;

		struct Size
		{
			IntValue Width;
			IntValue Height;

			Size() = default;
			Size(int w, int h, UnitType u = UnitType::LogicalPixel) : Width(w, u), Height(h, u) {}
			Size(int w, UnitType wu, int h, UnitType hu) : Width(w, wu), Height(h, hu) {}

			bool operator==(const Size &o) const noexcept = default;
		};

		struct Margins
		{
			IntValue Left;
			IntValue Top;
			IntValue Right;
			IntValue Bottom;

			Margins() = default;
			Margins(int l, int t, int r, int b, UnitType u = UnitType::LogicalPixel)
				: Left(l, u), Top(t, u), Right(r, u), Bottom(b, u) {}
			Margins(int l, UnitType lu, int t, UnitType tu, int r, UnitType ru, int b, UnitType bu)
				: Left(l, lu), Top(t, tu), Right(r, ru), Bottom(b, bu) {}
			Margins(int m, UnitType u = UnitType::LogicalPixel)
				: Left(m, u), Top(m, u), Right(m, u), Bottom(m, u) {}

			bool operator==(const Margins &o) const noexcept = default;

			int Horz() const { return Left + Right; }
			int Vert() const { return Top + Bottom; }
		};

	} // namespace Style
} // namespace TVTest

#endif
