#include "Application.h"
#include "AppState.h"
#include "CrashThread.h"
#include "Overlay.h"
#include "ScanThread.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <memory>
#include <thread>

#include "../UI/renderer.h"
#include "../UI/zgui.hh"

namespace app {
namespace {

void SteamInitThread()
{
	g_state.steam.Init("730");
}

void SyncMultiSelect(std::vector<std::uint64_t>& stored,
					  const std::vector<Player>& players,
					  const bool* flags)
{
	std::vector<std::uint64_t> updated;
	for (std::uint64_t id : stored) {
		bool visible = false;
		for (const Player& p : players)
			if (p.steamId == id) { visible = true; break; }
		if (!visible)
			updated.push_back(id);
	}
	for (std::size_t i = 0; i < players.size(); ++i)
		if (flags[i])
			updated.push_back(players[i].steamId);
	stored = std::move(updated);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg) {
	case WM_SIZE:
		render::resize(LOWORD(lParam), HIWORD(lParam));
		return 0;

	case WM_DESTROY:
		{
			std::lock_guard<std::mutex> lk(g_state.mtx);
			g_state.scanAlive = false;
		}
		PostQuitMessage(0);
		return 0;

	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			BeginPaint(hwnd, &ps);

			static HWND cs2 = nullptr;
			static DWORD lastCs2Lookup = 0;
			static DWORD lastSync = 0;
			{
				DWORD now = GetTickCount();
				if (now - lastCs2Lookup >= 250) {
					lastCs2Lookup = now;
					cs2 = FindCs2Window();
				}
				if (now - lastSync >= 500) {
					lastSync = now;
					SyncOverlayToGameWindow(hwnd, cs2);
				}
			}

			render::begin_frame();
			zgui::poll_input(hwnd);

			std::vector<Player> players;
			std::unique_ptr<bool[]> targetFlags;
			std::unique_ptr<bool[]> whitelistFlags;
			std::vector<TargetStatus> targetStatuses;
			std::string status;
			bool crashing, crashOnce, crashForever;
			bool gameOpen, inMatch;
			bool showStatusOverlay;
			{
				std::lock_guard<std::mutex> lk(g_state.mtx);
				players           = g_state.players;
				status            = g_state.status;
				crashing          = g_state.crashing;
				crashOnce         = g_state.crashOnce;
				crashForever      = g_state.crashForever;
				gameOpen          = g_state.gameOpen;
				inMatch           = g_state.inMatch;
				targetStatuses    = g_state.targetStatuses;
				showStatusOverlay = g_state.showStatusOverlay;

				targetFlags    = std::make_unique<bool[]>(players.size());
				whitelistFlags = std::make_unique<bool[]>(players.size());
				for (std::size_t i = 0; i < players.size(); ++i) {
					targetFlags[i] = std::find(g_state.selectedTargets.begin(),
						g_state.selectedTargets.end(), players[i].steamId) !=
						g_state.selectedTargets.end();
					whitelistFlags[i] = std::find(g_state.whitelist.begin(),
						g_state.whitelist.end(), players[i].steamId) !=
						g_state.whitelist.end();
				}
			}

			LONG_PTR ex = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
			if (zgui::globals::window_ctx.opened) {
				SetWindowLongPtr(hwnd, GWL_EXSTYLE, ex & ~WS_EX_TRANSPARENT);
				ClipCursor(nullptr);
				while (ShowCursor(TRUE) < 0) {}
			} else {
				SetWindowLongPtr(hwnd, GWL_EXSTYLE, ex | WS_EX_TRANSPARENT);
			}

			zgui::globals::window_ctx.size = { (float)kWindowW, (float)kBaseWindowH };

			if (zgui::begin_window("CS2 Crasher by prev", { (float)kWindowW, (float)kBaseWindowH }, 0))
			{
				if (!players.empty()) {
					std::vector<zgui::multi_select_item> targetItems;
					targetItems.reserve(players.size());
					for (std::size_t i = 0; i < players.size(); ++i) {
						zgui::multi_select_item item;
						item.name  = players[i].name;
						item.value = &targetFlags[i];
						targetItems.push_back(item);
					}
					zgui::multi_combobox("Targets#target_combo", targetItems);

					std::vector<zgui::multi_select_item> whitelistItems;
					whitelistItems.reserve(players.size());
					for (std::size_t i = 0; i < players.size(); ++i) {
						zgui::multi_select_item item;
						item.name  = players[i].name;
						item.value = &whitelistFlags[i];
						whitelistItems.push_back(item);
					}
					zgui::multi_combobox("Whitelist (crash all)#whitelist_combo", whitelistItems);

					std::lock_guard<std::mutex> lk(g_state.mtx);
					SyncMultiSelect(g_state.selectedTargets, players, targetFlags.get());
					SyncMultiSelect(g_state.whitelist, players, whitelistFlags.get());
				} else if (inMatch) {
					zgui::text("In game - no other players to target");
				} else {
					zgui::text("Not in game - waiting for match...");
				}

				bool prevOnce    = crashOnce;
				bool prevForever = crashForever;
				zgui::checkbox("Crash Once#crash_once_chk", crashOnce);
				zgui::checkbox("Crash Forever#crash_forever_chk", crashForever);
				if (crashOnce && !prevOnce)
					crashForever = false;
				if (crashForever && !prevForever)
					crashOnce = false;
				if (!crashOnce && !crashForever)
					crashOnce = true;
				{
					std::lock_guard<std::mutex> lk(g_state.mtx);
					g_state.crashOnce    = crashOnce;
					g_state.crashForever = crashForever;
				}

				if (!crashing) {
					if (zgui::button("Crash Selected#crash_btn", { 308, 25 })) {
						std::vector<Player> targets;
						{
							std::lock_guard<std::mutex> lk(g_state.mtx);
							for (const Player& p : g_state.players)
								if (std::find(g_state.selectedTargets.begin(),
										g_state.selectedTargets.end(), p.steamId) !=
										g_state.selectedTargets.end())
									targets.push_back(p);
							if (!targets.empty())
								g_state.crashing = true;
						}
						if (!targets.empty())
							std::thread(CrashThread, targets, crashForever).detach();
					}

					if (zgui::button("Crash All#crash_all_btn", { 308, 25 })) {
						std::vector<Player> targets;
						{
							std::lock_guard<std::mutex> lk(g_state.mtx);
							for (const Player& p : g_state.players)
								if (std::find(g_state.whitelist.begin(),
										g_state.whitelist.end(), p.steamId) ==
										g_state.whitelist.end())
									targets.push_back(p);
							if (!targets.empty())
								g_state.crashing = true;
						}
						if (!targets.empty()) {
							std::thread(CrashThread, targets, crashForever).detach();
						} else {
							std::lock_guard<std::mutex> lk(g_state.mtx);
							g_state.status = "No targets (everyone whitelisted or not in game)";
						}
					}
				} else {
					zgui::text("Crashing in progress...");
					if (zgui::button("Stop#stop_btn", { 308, 25 })) {
						std::lock_guard<std::mutex> lk(g_state.mtx);
						if (g_state.activeEngine)
							g_state.activeEngine->Cancel();
					}
				}

				zgui::text(status.c_str());

				zgui::checkbox("Show status overlay#status_overlay_chk", showStatusOverlay);
				{
					std::lock_guard<std::mutex> lk(g_state.mtx);
					g_state.showStatusOverlay = showStatusOverlay;
				}

				if (zgui::button("Close#close_btn", { 308, 25 }))
					PostMessage(hwnd, WM_CLOSE, 0, 0);

				zgui::end_window();
			}

			{
				RECT overlay;
				GetClientRect(hwnd, &overlay);
				float maxX = (float)(overlay.right - overlay.left) - zgui::globals::window_ctx.size.x;
				float maxY = (float)(overlay.bottom - overlay.top) - zgui::globals::window_ctx.size.y;
				if (maxX < 0) maxX = 0;
				if (maxY < 0) maxY = 0;
				zgui::globals::window_ctx.position.x =
					(std::min)((std::max)(zgui::globals::window_ctx.position.x, 0.0f), maxX);
				zgui::globals::window_ctx.position.y =
					(std::min)((std::max)(zgui::globals::window_ctx.position.y, 0.0f), maxY);
			}

			if (showStatusOverlay)
				DrawCrashStatusPanel(hwnd, targetStatuses, zgui::globals::window_ctx.opened);

			{
				static bool wasGameOpen       = true;
				static DWORD notifyStart      = 0;
				static bool hasOpenedMenuOnce = false;

				if (zgui::globals::window_ctx.opened)
					hasOpenedMenuOnce = true;

				if (!gameOpen) {
					if (wasGameOpen || notifyStart == 0)
						notifyStart = GetTickCount();
					if (GetTickCount() - notifyStart < 3000)
						DrawNotification("Open CS2");
				} else if (!hasOpenedMenuOnce && zgui::globals::window_ctx.alpha <= 0) {
					DrawNotification("Press INSERT to open app");
				}
				wasGameOpen = gameOpen;
			}

			render::end_frame();
			EndPaint(hwnd, &ps);
			return 0;
		}
	}
	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

}

int Run(HINSTANCE hInstance)
{
	timeBeginPeriod(1);

	const wchar_t CLASS_NAME[] = L"CS2CrasherClass";

	WNDCLASS wc      = {};
	wc.lpfnWndProc   = WindowProc;
	wc.hInstance     = hInstance;
	wc.lpszClassName = CLASS_NAME;
	wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
	RegisterClass(&wc);

	HWND hwnd = CreateWindowEx(
		WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
		CLASS_NAME,
		L"CS2 Crasher",
		WS_POPUP,
		0, 0,
		GetSystemMetrics(SM_CXSCREEN),
		GetSystemMetrics(SM_CYSCREEN),
		NULL, NULL, hInstance, NULL
	);
	if (!hwnd)
		return 1;

	SetLayeredWindowAttributes(hwnd, RGB(255, 0, 255), 0, LWA_COLORKEY);
	ShowWindow(hwnd, SW_SHOW);

	if (!render::init(hwnd))
		return 1;

	g_state.hwnd = hwnd;

	zgui::globals::window_ctx.position = {
		(GetSystemMetrics(SM_CXSCREEN) - kWindowW) / 2.0f,
		(GetSystemMetrics(SM_CYSCREEN) - kBaseWindowH) / 2.0f
	};

	zgui::functions.draw_filled_rect = render::draw_filled_rect;
	zgui::functions.draw_rect        = render::draw_rect;
	zgui::functions.draw_line        = render::draw_line;
	zgui::functions.draw_text        = render::draw_text;
	zgui::functions.get_text_size    = render::get_text_size;
	zgui::functions.get_frametime    = render::get_frametime;

	std::thread(SteamInitThread).detach();
	std::thread(ScanThread).detach();

	MSG msg = {};
	while (msg.message != WM_QUIT) {
		if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		} else {
			InvalidateRect(hwnd, nullptr, FALSE);
		}
	}

	g_state.steam.Shutdown();
	return static_cast<int>(msg.wParam);
}

}
