#pragma once
#include <cstdint>
#include <vector>

class GameProcess;
struct GameOffsets;

class EntityList {
public:
	EntityList(const GameProcess& process, const GameOffsets& offsets);

	std::vector<std::uint64_t> Controllers() const;

private:
	const GameProcess& process_;
	const GameOffsets& offsets_;
};
