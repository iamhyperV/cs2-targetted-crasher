#pragma once
#include <cstdint>

struct GameOffsets {
	std::uint32_t entityList = 40977840;
	std::uint32_t steamID = 1928;
	std::uint32_t playerName = 1788;
	std::uint32_t connected = 1780;

	void Load();
};
