#include "App/Application.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#pragma comment(linker, "/MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\"")

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
	return app::Run(hInstance);
}
