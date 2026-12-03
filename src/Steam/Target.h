#pragma once
#include <cstdint>
#include <string>

struct Target {
	std::uint64_t steamId = 0;
	std::string name;

	std::int32_t identityType = 16;
	std::int32_t identitySize = 8;
	std::uint64_t identitySteamId = 0;

	std::uint64_t sequence = 2130706432;
	std::uint64_t bytesSent = 0;
	std::uint64_t sendsOk = 0;
	std::uint64_t sendsFailed = 0;
	std::int32_t lastResult = 0;

	bool disconnected = false;
	bool failed = false;
	std::uint32_t lastSendOkTick = 0;

	void Prepare();
};
