#pragma once
#include <cstdint>

class SteamApi {
public:
	bool Init(const char* appId);
	void Shutdown();

	std::uint64_t LocalSteamId() const { return localSteamId_; }

	int SendToUser(const void* identity, const void* data,
				   std::uint32_t size, int flags);

	void CloseSessionWith(const void* identity);

	void RunCallbacks();

private:
	void* messages_ = nullptr;
	std::uint64_t localSteamId_ = 0;
	bool initialized_ = false;
};
