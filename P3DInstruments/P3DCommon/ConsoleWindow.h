#pragma once
#include <windows.h>

// Minimises this program's console window, for the -minimised option. SW_MINIMIZE gives the
// focus to the next window, normally P3D. With SW_SHOWMINNOACTIVE the console keeps it.
inline void minimiseConsole()
{
	HWND window = ::GetConsoleWindow();
	if (window != NULL) {
		::ShowWindow(window, SW_MINIMIZE);
	}
}
