#include "GameOffsets.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>

namespace {

void ReadValue(const char* text, const char* key, std::uint32_t& value)
{
	char pattern[64];
	const char* match;

	snprintf(pattern, sizeof(pattern), "\"%s\"", key);
	match = strstr(text, pattern);
	if (match == nullptr)
		return;

	const char* colon = strchr(match, ':');
	if (colon == nullptr)
		return;

	value = (std::uint32_t)strtoul(colon + 1, nullptr, 10);
}

bool FetchUrl(const wchar_t* host, const wchar_t* path, std::string& out)
{
	HINTERNET session = WinHttpOpen(L"cs2_crasher/1.0",
		WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
		WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (session == nullptr)
		return false;

	HINTERNET connection = WinHttpConnect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
	if (connection == nullptr) {
		WinHttpCloseHandle(session);
		return false;
	}

	HINTERNET request = WinHttpOpenRequest(connection, L"GET", path, nullptr,
		WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
	if (request == nullptr) {
		WinHttpCloseHandle(connection);
		WinHttpCloseHandle(session);
		return false;
	}

	bool ok = WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
		WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
		WinHttpReceiveResponse(request, nullptr);

	if (ok) {
		for (;;) {
			DWORD available = 0;
			if (!WinHttpQueryDataAvailable(request, &available) || available == 0)
				break;

			std::string chunk(available, '\0');
			DWORD read = 0;
			if (!WinHttpReadData(request, chunk.data(), available, &read))
				break;
			out.append(chunk.data(), read);
		}
	}

	WinHttpCloseHandle(request);
	WinHttpCloseHandle(connection);
	WinHttpCloseHandle(session);
	return ok && !out.empty();
}

bool FetchRemoteOffsets(GameOffsets& offsets)
{
	std::string offsetsJson, clientJson;
	bool gotOffsets = FetchUrl(L"raw.githubusercontent.com",
		L"/a2x/cs2-dumper/main/output/offsets.json", offsetsJson);
	bool gotClient = FetchUrl(L"raw.githubusercontent.com",
		L"/a2x/cs2-dumper/main/output/client_dll.json", clientJson);

	if (!gotOffsets || !gotClient)
		return false;

	ReadValue(offsetsJson.c_str(), "dwEntityList", offsets.entityList);
	ReadValue(clientJson.c_str(), "m_steamID", offsets.steamID);
	ReadValue(clientJson.c_str(), "m_iszPlayerName", offsets.playerName);
	ReadValue(clientJson.c_str(), "m_iConnected", offsets.connected);
	return true;
}

void WriteLocalCache(const GameOffsets& offsets)
{
	FILE* file = fopen("cs2_offsets.json", "wb");
	if (file == nullptr)
		return;
	fprintf(file,
			"{\n"
			"  \"dwEntityList\": %u,\n"
			"  \"m_steamID\": %u,\n"
			"  \"m_iszPlayerName\": %u,\n"
			"  \"m_iConnected\": %u\n"
			"}\n",
			offsets.entityList, offsets.steamID, offsets.playerName, offsets.connected);
	fclose(file);
}

bool ReadLocalCache(GameOffsets& offsets)
{
	FILE* file = fopen("cs2_offsets.json", "rb");
	if (file == nullptr)
		return false;

	char buffer[2048];
	size_t length = fread(buffer, 1, sizeof(buffer) - 1, file);
	fclose(file);
	buffer[length] = '\0';

	ReadValue(buffer, "dwEntityList", offsets.entityList);
	ReadValue(buffer, "m_steamID", offsets.steamID);
	ReadValue(buffer, "m_iszPlayerName", offsets.playerName);
	ReadValue(buffer, "m_iConnected", offsets.connected);
	return true;
}

}

void GameOffsets::Load()
{
	if (FetchRemoteOffsets(*this)) {
		WriteLocalCache(*this);
		return;
	}

	if (!ReadLocalCache(*this))
		WriteLocalCache(*this);
}
