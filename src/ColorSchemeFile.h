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


#ifndef TVTEST_COLOR_SCHEME_FILE_H
#define TVTEST_COLOR_SCHEME_FILE_H
#include <string>
#include <string_view>

namespace TVTest::ColorSchemeData
{
// CColorScheme::Load(path): native basename, original 128-code-unit buffer,
// then PathRemoveExtension semantics. No trim/case/Unicode normalization.
// A space or backslash resets the extension candidate. This helper accepts a
// basename; native path splitting remains the OS boundary's responsibility.
template<typename CharT>
std::basic_string<CharT> FileNameFallback(std::basic_string_view<CharT> FileName)
{
	FileName = FileName.substr(0, FileName.find(CharT(0))).substr(0, 127);
	auto extension = FileName.npos;
	for (std::size_t i = 0; i < FileName.size(); ++i) {
		if (FileName[i] == CharT(' ') || FileName[i] == CharT('\\'))
			extension = FileName.npos;
		else if (FileName[i] == CharT('.'))
			extension = i;
	}
	return std::basic_string<CharT>(FileName.substr(0, extension));
}
}
#endif
