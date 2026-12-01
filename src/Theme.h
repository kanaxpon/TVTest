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


#ifndef TVTEST_THEME_H
#define TVTEST_THEME_H


#include "DrawUtil.h"
#include "Style.h"
#include "ThemeGradient.h"
#include "ThemeBorder.h"
#include "ThemeStyle.h"


namespace TVTest
{

	namespace Theme
	{

		typedef DrawUtil::CMonoColorBitmap ThemeBitmap;
		typedef DrawUtil::CMonoColorIconList IconList;

		bool Draw(HDC hdc, const RECT &Rect, const SolidStyle &Style);
		bool Draw(HDC hdc, const RECT &Rect, const GradientStyle &Style);
		bool Draw(HDC hdc, const RECT &Rect, const FillStyle &Style);
		bool Draw(HDC hdc, const RECT &Rect, const BackgroundStyle &Style);
		bool Draw(HDC hdc, const RECT &Rect, const ForegroundStyle &Style, LPCTSTR pszText, UINT Flags);
		bool Draw(HDC hdc, const RECT &Rect, const BorderStyle &Style);
		bool Draw(HDC hdc, RECT *pRect, const BorderStyle &Style);
		bool AddBorderRect(const BorderStyle &Style, RECT *pRect);
		bool SubtractBorderRect(const BorderStyle &Style, RECT *pRect);
		bool GetBorderWidths(const BorderStyle &Style, RECT *pRect);

	} // namespace Theme

} // namespace TVTest


#endif
