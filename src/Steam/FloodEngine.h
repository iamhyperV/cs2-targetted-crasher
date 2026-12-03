#pragma once
#include <cstdint>
#include <functional>
#include <vector>
#include <atomic>

#include "Target.h"

class SteamApi;

struct FloodOptions {
	int seconds = 120;
	int payloadBytes = 24;
	int batchPerTick = 8;
	std::uint32_t sampleRate = 24000;
	bool reliable = false;
};

class FloodEngine {
public:
	using StatusFn = std::function<void(const char* phase,
										const std::vector<Target>&)>;
	using IsConnectedFn = std::function<bool(std::uint64_t steamId)>;

	explicit FloodEngine(SteamApi& steam);

	void Run(std::vector<Target>& targets, const FloodOptions& options,
			 StatusFn status, IsConnectedFn isConnected = nullptr,
			 bool infinite = false, bool stopIfAllDisconnected = false);
	void Detonate(std::vector<Target>& targets, const FloodOptions& options,
				  StatusFn status);

	void Cancel() { cancelled_ = true; }
	bool Cancelled() const { return cancelled_; }

private:
	SteamApi& steam_;
	std::atomic<bool> cancelled_{ false };
};
