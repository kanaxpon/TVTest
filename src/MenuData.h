// SPDX-License-Identifier: GPL-2.0-or-later
// Original defaults/mappings from MenuOptions.cpp (DBCTRADO, 2008-2020).
#ifndef TVTEST_MENU_DATA_H
#define TVTEST_MENU_DATA_H
#include "resource.h"
namespace TVTest::MenuData
{
enum {
#include "MainMenuSubmenus.inc"
};
inline constexpr int Separator = -1;
inline constexpr int Invalid = -2;
struct MenuInfo { int ID, TextID, Command; };
inline constexpr MenuInfo DefaultItems[] = {
#define TVTEST_MENU_POPUP(Position, Text, Command) {Position, Text, Command},
#define TVTEST_MENU_COMMAND(Command) {Command, Command, Command},
#define TVTEST_MENU_SEPARATOR {Separator, 0, 0},
#include "MenuDefaults.inc"
#undef TVTEST_MENU_POPUP
#undef TVTEST_MENU_COMMAND
#undef TVTEST_MENU_SEPARATOR
};
// Preserve first-match and unknown-ID passthrough, including separators.
inline constexpr int IDToCommand(int ID)
{
	for (const auto &item : DefaultItems) {
		if (item.ID == ID)
			return item.Command;
	}
	return ID;
}
inline constexpr int CommandToID(int Command)
{
	for (const auto &item : DefaultItems) {
		if (item.Command == Command)
			return item.ID;
	}
	return Command;
}
inline constexpr int SubMenuPositionByCommand(int Command)
{
	for (const auto &item : DefaultItems) {
		if (item.Command == Command) {
			if (item.ID < CM_COMMAND_FIRST)
				return item.ID;
			break;
		}
	}
	return -1;
}
}
#endif
