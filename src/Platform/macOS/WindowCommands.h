// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_WINDOW_COMMANDS_H
#define TVTEST_MACOS_WINDOW_COMMANDS_H
#include "NativeWindow.h"
#include "../../resource.h"
namespace TVTest::MacOS
{
// OS window requests for existing TVTest command IDs. No new command/state
// model, menu IDs or wait loop. MainWindow's minimize command is a toggle.
// CM_CLOSE/CM_EXIT include application/standby/recording decisions and must
// remain with the application controller; they are not native window actions.
// False means unknown command or a request not accepted by NativeWindow.
inline bool InvokeWindowCommand(NativeWindow &Window, int ID)
{
	switch (ID) {
	case CM_MINIMIZE:
		return Window.IsMiniaturized() ? Window.Deminiaturize() : Window.Miniaturize();
	case CM_MAXIMIZE:
		return Window.Zoom();
	case CM_FULLSCREEN:
		return Window.ToggleFullScreen();
	default:
		return false;
	}
}
}
#endif
