#pragma once
#include <cstdint>
#include <string>
#include <vector>

class GameProcess;
struct GameOffsets;

struct Player {
	std::uint64_t steamId = 0;
	std::string name;
};

class PlayerRoster {
public:
	PlayerRoster(GameProcess& process, const GameOffsets& offsets);

	std::vector<Player> Read() const;

private:
	GameProcess& process_;
	const GameOffsets& offsets_;
};
