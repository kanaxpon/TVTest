// SPDX-License-Identifier: GPL-2.0-or-later
#include "MenuData.h"
#include <iostream>
#include <iterator>
#include <limits>
int main()
{
	using namespace TVTest::MenuData;
	bool ok = std::size(DefaultItems) == 35
		&& DefaultItems[0].TextID == IDS_MENU_ZOOM && DefaultItems[34].Command == CM_CLOSE;
	// Golden logical commands and their original stock resource positions.
	const int popups[][2] = {
		{CM_ZOOMMENU,0},{CM_ASPECTRATIOMENU,1},{CM_CHANNELMENU,5},{CM_SERVICEMENU,6},
		{CM_TUNINGSPACEMENU,7},{CM_FAVORITESMENU,8},{CM_RECENTCHANNELMENU,9},
		{CM_VOLUMEMENU,12},{CM_AUDIOMENU,13},{CM_VIDEOMENU,14},{CM_RESETMENU,24},
		{CM_BARMENU,28},{CM_PLUGINMENU,29},{CM_FILTERPROPERTYMENU,31}
	};
	for (const auto &entry : popups)
		ok &= IDToCommand(entry[1]) == entry[0] && CommandToID(entry[0]) == entry[1]
			&& SubMenuPositionByCommand(entry[0]) == entry[1];
	ok &= IDToCommand(Separator) == 0 && CommandToID(0) == Separator
		&& IDToCommand(Invalid) == Invalid && SubMenuPositionByCommand(0) == -1;
	// Ordinary actions and unknown/plugin IDs retain their identity; they
	// must never accidentally become submenu positions or separator commands.
	for (int input : {CM_FULLSCREEN,CM_CLOSE,CM_PLUGIN_FIRST,CM_PLUGINCOMMAND_LAST,42,65536,
		(std::numeric_limits<int>::min)(),(std::numeric_limits<int>::max)()})
		ok &= IDToCommand(input) == input && CommandToID(input) == input && SubMenuPositionByCommand(input) == -1;
	if (!ok) std::cerr << "Original menu defaults/ID mapping differ\n";
	return ok ? 0 : 1;
}
