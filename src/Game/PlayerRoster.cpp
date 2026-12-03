#include "PlayerRoster.h"

#include "EntityList.h"
#include "GameOffsets.h"
#include "GameProcess.h"

namespace {

constexpr std::uint64_t kSteamIdBase = 76561197960265728ULL;
constexpr std::uint64_t kSteamIdMax = 76561299999999999ULL;

}

PlayerRoster::PlayerRoster(GameProcess& process, const GameOffsets& offsets)
	: process_(process), offsets_(offsets)
{
}

std::vector<Player> PlayerRoster::Read() const
{
	std::vector<Player> players;

	if (!process_.Attach())
		return players;

	EntityList entityList(process_, offsets_);
	for (std::uint64_t controller : entityList.Controllers()) {
		if (offsets_.connected != 0) {
			std::uint32_t connState = process_.ReadU32(
				controller + offsets_.connected);
			if (connState != 0)
				continue;
		}

		Player player;
		player.steamId = process_.ReadU64(controller + offsets_.steamID);

		if (player.steamId < kSteamIdBase || player.steamId > kSteamIdMax)
			continue;

		char name[128];
		if (process_.ReadText(controller + offsets_.playerName,
							  name, sizeof(name)))
			player.name = name;
		if (player.name.empty())
			player.name = "<unnamed>";

		bool known = false;
		for (const Player& existing : players)
			if (existing.steamId == player.steamId)
				known = true;
		if (!known)
			players.push_back(player);
	}
	return players;
}
