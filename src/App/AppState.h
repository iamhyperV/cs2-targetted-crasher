#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

#include "../Game/PlayerRoster.h"
#include "../Steam/FloodEngine.h"
#include "../Steam/SteamApi.h"

namespace app {

constexpr int kWindowW        = 340;
constexpr int kBaseWindowH    = 340;
constexpr int kMaxStatusLines = 8;
constexpr int kScanIntervalMs = 500;

struct TargetStatus {
	std::string name;
	std::string state;
	double      mbSent = 0.0;
};

struct AppState {
	std::mutex                 mtx;
	std::vector<Player>        players;
	std::vector<std::uint64_t> selectedTargets;
	std::vector<std::uint64_t> whitelist;
	std::vector<TargetStatus>  targetStatuses;
	std::string                status       = "Not in game";
	bool                       gameOpen     = false;
	bool                       inMatch      = false;
	bool                       crashing     = false;
	bool                       crashOnce    = true;
	bool                       crashForever = false;
	bool                       showStatusOverlay = true;
	bool                       scanAlive         = true;
	HWND                       hwnd      = nullptr;
	SteamApi                   steam;
	FloodEngine*               activeEngine = nullptr;
};

extern AppState g_state;

}
