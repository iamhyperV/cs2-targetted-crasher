#include "ScanThread.h"
#include "AppState.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>

#include "../Game/GameOffsets.h"
#include "../Game/GameProcess.h"
#include "../Game/PlayerRoster.h"

namespace app {

void ScanThread()
{
	GameProcess process;
	GameOffsets offsets;
	offsets.Load();
	PlayerRoster roster(process, offsets);

	bool everSeenGameOpen = false;
	int consecutiveClosed = 0;

	for (;;) {
		{
			std::lock_guard<std::mutex> lk(g_state.mtx);
			if (!g_state.scanAlive)
				return;
		}

		bool gameOpen = process.Attach();
		auto rawPlayers = gameOpen ? roster.Read() : std::vector<Player>{};

		bool inMatch = !rawPlayers.empty();

		auto players = rawPlayers;
		std::uint64_t localId = g_state.steam.LocalSteamId();
		if (localId != 0) {
			players.erase(std::remove_if(players.begin(), players.end(),
				[localId](const Player& p) { return p.steamId == localId; }),
				players.end());
		}

		{
			std::lock_guard<std::mutex> lk(g_state.mtx);
			g_state.players  = players;
			g_state.gameOpen = gameOpen;
			g_state.inMatch  = inMatch;
			if (!g_state.crashing) {
				g_state.status = !gameOpen ? "CS2 not running"
							   : !inMatch  ? "Not in game"
							   : players.empty() ? "In game - no other targets"
												  : "Ready";
			}
		}

		if (gameOpen) {
			everSeenGameOpen = true;
			consecutiveClosed = 0;
		} else if (everSeenGameOpen && ++consecutiveClosed >= 3) {
			if (g_state.hwnd != nullptr)
				PostMessage(g_state.hwnd, WM_CLOSE, 0, 0);
			return;
		}

		Sleep(kScanIntervalMs);
	}
}

}
