#include "SteamApi.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdio>
#include <cstring>

namespace {

typedef int     (*InitFlatFn)(char* errorOut);
typedef int     (*InitSafeFn)(void);
typedef void    (*VoidFn)(void);
typedef void*   (*InterfaceFn)(void);
typedef void    (*InitRelayFn)(void* utils);
typedef void    (*SetConfigFn)(void* utils, int config, std::int32_t value);
typedef std::uint64_t (*GetSteamIdFn)(void* user);
typedef int     (*SendMessageFn)(void* self, const void* identity,
								 const void* data, std::uint32_t size,
								 int flags, int channel);
typedef bool    (*CloseSessionFn)(void* self, const void* identity);

constexpr int kChannel = 3;

HMODULE library = nullptr;
VoidFn runCallbacks = nullptr;
VoidFn shutdown = nullptr;
InterfaceFn getMessages = nullptr;
InterfaceFn getUtils = nullptr;
InterfaceFn getUser = nullptr;
InitRelayFn initRelay = nullptr;
GetSteamIdFn getSteamId = nullptr;
SetConfigFn setConfig = nullptr;
SendMessageFn sendMessage = nullptr;
CloseSessionFn closeSession = nullptr;

template <typename T>
T ResolveAs(const char* name)
{
	return (T)(void*)GetProcAddress(library, name);
}

}

bool SteamApi::Init(const char* appId)
{
	if (initialized_)
		return true;

	FILE* file = fopen("steam_appid.txt", "wb");
	if (file != nullptr) {
		fputs(appId, file);
		fclose(file);
	}

	static const char* kCS2DllPath =
		"C:\\Program Files (x86)\\Steam\\steamapps\\common\\"
		"Counter-Strike Global Offensive\\game\\bin\\win64\\steam_api64.dll";
	library = LoadLibraryA(kCS2DllPath);
	if (library == nullptr)
		library = LoadLibraryA("steam_api64.dll");
	if (library == nullptr) {
		printf("[-] steam_api64.dll not found in CS2 dir or beside this exe\n");
		return false;
	}

	InitFlatFn initFlat = ResolveAs<InitFlatFn>("SteamAPI_InitFlat");
	InitSafeFn initSafe = ResolveAs<InitSafeFn>("SteamAPI_InitSafe");
	runCallbacks = ResolveAs<VoidFn>("SteamAPI_RunCallbacks");
	shutdown = ResolveAs<VoidFn>("SteamAPI_Shutdown");
	getMessages = ResolveAs<InterfaceFn>(
		"SteamAPI_SteamNetworkingMessages_SteamAPI_v002");
	getUtils = ResolveAs<InterfaceFn>(
		"SteamAPI_SteamNetworkingUtils_SteamAPI_v004");
	getUser = ResolveAs<InterfaceFn>("SteamAPI_SteamUser_v023");
	initRelay = ResolveAs<InitRelayFn>(
		"SteamAPI_ISteamNetworkingUtils_InitRelayNetworkAccess");
	getSteamId = ResolveAs<GetSteamIdFn>("SteamAPI_ISteamUser_GetSteamID");
	sendMessage = ResolveAs<SendMessageFn>(
		"SteamAPI_ISteamNetworkingMessages_SendMessageToUser");
	closeSession = ResolveAs<CloseSessionFn>(
		"SteamAPI_ISteamNetworkingMessages_CloseSessionWithUser");
	setConfig = ResolveAs<SetConfigFn>(
		"SteamAPI_ISteamNetworkingUtils_SetGlobalConfigValueInt32");

	if (runCallbacks == nullptr || getMessages == nullptr ||
		sendMessage == nullptr) {
		printf("[-] missing required exports\n");
		return false;
	}

	bool initialized = false;
	if (initFlat != nullptr) {
		char error[1024] = { 0 };
		if (initFlat(error) == 0) {
			initialized = true;
		} else {
			printf("[*] InitFlat: %s\n", error);
		}
	}
	if (!initialized && (initSafe == nullptr || !initSafe())) {
		printf("[-] SteamAPI init failed (Steam running? owns appid %s?)\n",
			   appId);
		return false;
	}

	void* user = getUser != nullptr ? getUser() : nullptr;
	localSteamId_ = (getSteamId != nullptr && user != nullptr)
		? getSteamId(user)
		: 0;
	printf("[+] Signed in as %llu\n", (unsigned long long)localSteamId_);

	void* utils = getUtils != nullptr ? getUtils() : nullptr;
	if (utils != nullptr) {
		if (initRelay != nullptr)
			initRelay(utils);
		if (setConfig != nullptr) {
			setConfig(utils, 9,  0x2000000);
			setConfig(utils, 10, 0x4000000);
			setConfig(utils, 11, 0x8000000);
		}
	}

	messages_ = getMessages();
	if (messages_ == nullptr) {
		printf("[-] no ISteamNetworkingMessages\n");
		Shutdown();
		return false;
	}

	for (int i = 0; i < 40; ++i) {
		RunCallbacks();
		Sleep(50);
	}

	initialized_ = true;
	return true;
}

void SteamApi::Shutdown()
{
	if (shutdown != nullptr)
		shutdown();
	initialized_ = false;
}

int SteamApi::SendToUser(const void* identity, const void* data,
						 std::uint32_t size, int flags)
{
	return sendMessage(messages_, identity, data, size, flags, kChannel);
}

void SteamApi::CloseSessionWith(const void* identity)
{
	if (closeSession != nullptr && messages_ != nullptr)
		closeSession(messages_, identity);
}

void SteamApi::RunCallbacks()
{
	if (runCallbacks != nullptr)
		runCallbacks();
}
