// SPDX-License-Identifier: GPL-2.0-or-later
#include "ColorSchemeData.h"
#include <iostream>
#include <set>
#include <string_view>

namespace D = TVTest::ColorSchemeData;
bool Check(bool ok, const char *message) { if (!ok) std::cerr << message << '\n'; return ok; }
int main()
{
	bool ok = Check(D::COLOR_STATUSBACK1 == 0 && std::wstring_view(D::Colors[D::COLOR_STATUSBACK1].pszText) == L"StatusBack"
		&& D::Colors[D::COLOR_STATUSBACK1].DefaultColor == 0x00333333
		&& D::Colors[D::COLOR_STATUSBACK1].DefaultLightColor == D::InvalidColor, "Original first color/default/sentinel changed");
	ok &= Check(std::wstring_view(D::Colors[D::COLOR_STATUSBACK1].pszName) == L"\u30b9\u30c6\u30fc\u30bf\u30b9\u30d0\u30fc \u80cc\u666f1", "Original Japanese metadata label changed");
	std::set<std::wstring_view> keys;
	for (const auto &color : D::Colors)
		ok &= Check(color.pszText && *color.pszText && color.pszName && *color.pszName
			&& keys.emplace(color.pszText).second && (color.DefaultColor & 0xff000000U) == 0
			&& (color.DefaultLightColor == D::InvalidColor || (color.DefaultLightColor & 0xff000000U) == 0), "Color metadata key/default invalid");
	const auto colorIndex = [](int i) { return i == -1 || (i >= 0 && i < D::NUM_COLORS); };
	keys.clear();
	for (const auto &gradient : D::Gradients)
		ok &= Check(gradient.pszText && *gradient.pszText && keys.emplace(gradient.pszText).second
			&& colorIndex(gradient.Color1) && colorIndex(gradient.Color2)
			&& (gradient.Color1 == -1) == (gradient.Color2 == -1), "Gradient metadata references invalid colors");
	keys.clear();
	for (const auto &border : D::Borders)
		ok &= Check(border.pszText && *border.pszText && keys.emplace(border.pszText).second && colorIndex(border.Color), "Border metadata references invalid colors");
	ok &= Check(D::Gradients[D::GRADIENT_STATUSBACK].Color1 == D::COLOR_STATUSBACK1
		&& D::Gradients[D::GRADIENT_STATUSBACK].Color2 == D::COLOR_STATUSBACK2
		&& D::Borders[D::BORDER_STATUS].Color == D::COLOR_STATUSBORDER, "Status metadata mapping changed");
	ok &= Check(D::PackRGB(0x12abef) == 0x00efab12 && D::PackRGB(0xff0000) == 0x000000ff, "Packed COLORREF channel order changed");
#ifdef _WIN32
	for (unsigned int hex = 0; hex <= 0xffffff; hex += 257)
		ok &= Check(D::PackRGB(hex) == RGB(hex >> 16, hex >> 8, hex), "Shared packed metadata differs from Windows RGB");
#endif
	std::cout << D::NUM_COLORS << " colors, " << D::NUM_GRADIENTS << " gradients, " << D::NUM_BORDERS << " borders\n";
	return ok ? 0 : 1;
}
