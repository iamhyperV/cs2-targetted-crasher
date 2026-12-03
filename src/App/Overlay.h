#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <vector>

#include "AppState.h"

namespace app {

HWND FindCs2Window();

void SyncOverlayToGameWindow(HWND hwnd, HWND cs2);

void DrawNotification(const char* text);

void DrawCrashStatusPanel(HWND hwnd, const std::vector<TargetStatus>& statuses, bool menuOpen);

}
