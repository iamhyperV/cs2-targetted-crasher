#include "renderer.h"

ID2D1Factory* pFactory = nullptr;
ID2D1HwndRenderTarget* pRenderTarget = nullptr;
ID2D1SolidColorBrush* pBrush = nullptr;
IDWriteFactory* dWriteFactory = nullptr;
IDWriteTextFormat* idWriteTextFormat = nullptr;
IDWriteTextLayout* idTextLayout = nullptr;

std::chrono::steady_clock::time_point last_time = std::chrono::steady_clock::now();
float frame_time = 0.0f;

bool render::init(HWND hwnd) noexcept {
	RECT rc;
	GetClientRect(hwnd, &rc);

	if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_MULTI_THREADED, &pFactory))) {
		return false;
	}
	if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&dWriteFactory)))) {
		return false;
	}
	if (FAILED(dWriteFactory->CreateTextFormat(L"Tahoma", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 11.0f, L"en-us", &idWriteTextFormat)))
	{
		return false;
	}
	if (FAILED(pFactory->CreateHwndRenderTarget(
		D2D1::RenderTargetProperties(),
		D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top)),
		&pRenderTarget
	))) {
		return false;
	}
	pRenderTarget->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
	if (FAILED(pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Black), &pBrush)))
	{
		return false;
	}
	return true;
};

void render::resize(unsigned int width, unsigned int height) noexcept {
	if (pRenderTarget != nullptr)
		pRenderTarget->Resize(D2D1::SizeU(width, height));
}

void render::begin_frame() {
	auto time_now = std::chrono::steady_clock::now();
	frame_time = std::chrono::duration<float>(time_now - last_time).count();
	last_time = std::chrono::steady_clock::now();
	pRenderTarget->BeginDraw();
	pRenderTarget->Clear(D2D1::ColorF(D2D1::ColorF(1.0f, 0.0f, 1.0f)));
};

void render::end_frame() {
	pRenderTarget->EndDraw();
};

void render::draw_line(int x, int y, int x2, int y2, zgui::color color) noexcept {
	pBrush->SetColor(D2D1::ColorF(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f));
	pRenderTarget->DrawLine(D2D1::Point2F(x , y), D2D1::Point2F(x2, y2), pBrush, 1.0F, 0);
};

void render::draw_filled_rect(int x, int y, int x2, int y2, zgui::color color) noexcept {
	pBrush->SetColor(D2D1::ColorF(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f));
	pRenderTarget->FillRectangle(D2D1::RectF(FLOAT(x), FLOAT(y), FLOAT(x + x2), FLOAT(y + y2)), pBrush);
};

void render::draw_rect(int x, int y, int x2, int y2, zgui::color color) noexcept {
	pBrush->SetColor(D2D1::ColorF(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f));
	pRenderTarget->DrawRectangle(D2D1::RectF(FLOAT(x), FLOAT(y), FLOAT(x + x2), FLOAT(y + y2)), pBrush);
};

void render::draw_text(int x, int y, zgui::color color, int font, bool center, const char* text) noexcept {
	if (center) {
    int text_width = 0, text_height = 0;
    render::get_text_size(0, text, text_width, text_height);
    x -= text_width / 2;
	}
	wchar_t content[256];
	int cnt = MultiByteToWideChar(CP_UTF8, 0, text, -1, content, 256);
	pBrush->SetColor(D2D1::ColorF(0.0f, 0.0f, 0.0f, color.a / 255.0f));
	pRenderTarget->DrawTextW(content, cnt - 1, idWriteTextFormat, D2D1::RectF(x + 1, y + 1, x + 500, y + 500), pBrush);
	pBrush->SetColor(D2D1::ColorF(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f));
	pRenderTarget->DrawTextW(content, cnt - 1, idWriteTextFormat, D2D1::RectF(x, y, x + 500, y + 500), pBrush);
};

void render::get_text_size(unsigned long font, const char* text, int& width, int& height) noexcept {
	wchar_t content[256];
	DWRITE_TEXT_METRICS metrics;
	int cnt = MultiByteToWideChar(CP_UTF8, 0, text, -1, content, 256);

	dWriteFactory->CreateTextLayout(content, cnt - 1, idWriteTextFormat, 500, 50, &idTextLayout);
	idTextLayout->GetMetrics(&metrics);

	width  = metrics.width;
	height = metrics.height;
	idTextLayout->Release();
};

float render::get_frametime() noexcept {
	return frame_time;
};
