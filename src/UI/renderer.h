#pragma once
#include "zgui.hh"
#include <d2d1.h>
#include <dwrite.h>
#include <chrono>

namespace render {
	bool init(HWND hwnd) noexcept;
	void resize(unsigned int width, unsigned int height) noexcept;
	void begin_frame();
	void end_frame();
	void draw_line(int x, int y, int x2, int y2, zgui::color color) noexcept;
	void draw_filled_rect(int x, int y, int x2, int y2, zgui::color color) noexcept;
	void draw_rect(int x, int y, int x2, int y2, zgui::color color) noexcept;
	void draw_text(int x, int y, zgui::color color, int font, bool center, const char* text) noexcept;
	void get_text_size(unsigned long font, const char* text, int& width, int& height) noexcept;
	float get_frametime() noexcept;
}
