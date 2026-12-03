#include "Overlay.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include "../UI/renderer.h"

namespace app {
namespace {

constexpr float kStatusPanelOpacity = 0.85f;

int Fade(int alpha)
{
	return (int)(alpha * kStatusPanelOpacity);
}

}

HWND FindCs2Window()
{
	return FindWindowA(nullptr, "Counter-Strike 2");
}

void SyncOverlayToGameWindow(HWND hwnd, HWND cs2)
{
	if (cs2 == nullptr)
		return;

	RECT client;
	if (!GetClientRect(cs2, &client))
		return;
	POINT topLeft{ client.left, client.top };
	ClientToScreen(cs2, &topLeft);

	int width  = client.right - client.left;
	int height = client.bottom - client.top;
	if (width <= 0 || height <= 0)
		return;

	RECT current;
	GetWindowRect(hwnd, &current);
	if (current.left == topLeft.x && current.top == topLeft.y &&
		(current.right - current.left) == width &&
		(current.bottom - current.top) == height)
		return;

	SetWindowPos(hwnd, nullptr, topLeft.x, topLeft.y, width, height,
				 SWP_NOZORDER | SWP_NOACTIVATE);
}

void DrawNotification(const char* text)
{
	int textWidth = 0, textHeight = 0;
	render::get_text_size(0, text, textWidth, textHeight);

	const int paddingX = 14;
	const int paddingY = 10;
	const int boxW = textWidth + paddingX * 2;
	const int boxH = textHeight + paddingY * 2;

	const int cx = GetSystemMetrics(SM_CXSCREEN) / 2;
	const int cy = GetSystemMetrics(SM_CYSCREEN) / 2;
	const int boxX = cx - boxW / 2;
	const int boxY = cy - boxH / 2;

	render::draw_filled_rect(boxX, boxY, boxW, boxH, { 25, 25, 28, 235 });
	render::draw_rect(boxX, boxY, boxW, boxH, { 10, 10, 10, 255 });
	render::draw_text(cx, boxY + paddingY, { 210, 210, 210, 255 }, 0, true, text);
}

void DrawCrashStatusPanel(HWND hwnd, const std::vector<TargetStatus>& statuses, bool menuOpen)
{
	static float posX = 16.0f, posY = 16.0f;
	static bool  dragging = false;
	static POINT dragMouseStart{};
	static float dragOrigX = 0.0f, dragOrigY = 0.0f;

	const int paddingX  = 10;
	const int paddingY  = 8;
	const int lineH     = 16;
	const int panelW    = 300;
	const int lineCount = (std::min)((int)statuses.size(), kMaxStatusLines) + 1;
	const int panelH    = paddingY * 2 + lineH * lineCount;

	RECT client;
	GetClientRect(hwnd, &client);
	float maxX = (float)(client.right - client.left) - panelW;
	float maxY = (float)(client.bottom - client.top) - panelH;
	if (maxX < 0) maxX = 0;
	if (maxY < 0) maxY = 0;
	posX = (std::min)((std::max)(posX, 0.0f), maxX);
	posY = (std::min)((std::max)(posY, 0.0f), maxY);

	if (menuOpen) {
		POINT mouse;
		GetCursorPos(&mouse);
		ScreenToClient(hwnd, &mouse);
		bool lbDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
		bool overPanel = mouse.x >= (LONG)posX && mouse.x <= (LONG)(posX + panelW) &&
						 mouse.y >= (LONG)posY && mouse.y <= (LONG)(posY + panelH);

		if (!dragging && lbDown && overPanel) {
			dragging = true;
			dragMouseStart = mouse;
			dragOrigX = posX;
			dragOrigY = posY;
		} else if (dragging && lbDown) {
			posX = (std::min)((std::max)(dragOrigX + (float)(mouse.x - dragMouseStart.x), 0.0f), maxX);
			posY = (std::min)((std::max)(dragOrigY + (float)(mouse.y - dragMouseStart.y), 0.0f), maxY);
		} else {
			dragging = false;
		}
	} else {
		dragging = false;
	}

	const int x = (int)posX, y = (int)posY;

	render::draw_filled_rect(x, y, panelW, panelH, { 20, 20, 24, Fade(220) });
	render::draw_rect(x, y, panelW, panelH, { 10, 10, 10, Fade(255) });
	render::draw_text(x + paddingX, y + paddingY, { 200, 200, 210, Fade(255) }, 0, false, "Crash targets:");

	const int maxLineWidth = panelW - paddingX * 2;
	int shown = 0;
	for (const TargetStatus& ts : statuses) {
		if (shown >= kMaxStatusLines)
			break;

		char line[128];
		if (ts.mbSent > 0.0)
			snprintf(line, sizeof(line), "%s - %s (%.1f MB)", ts.name.c_str(), ts.state.c_str(), ts.mbSent);
		else
			snprintf(line, sizeof(line), "%s - %s", ts.name.c_str(), ts.state.c_str());

		std::string text = line;
		int tw, th;
		render::get_text_size(0, text.c_str(), tw, th);
		while (tw > maxLineWidth && text.size() > 4) {
			text.resize(text.size() - 4);
			text += "...";
			render::get_text_size(0, text.c_str(), tw, th);
		}

		render::draw_text(x + paddingX, y + paddingY + lineH * (shown + 1), { 210, 210, 210, Fade(255) }, 0, false, text.c_str());
		++shown;
	}
}

}
