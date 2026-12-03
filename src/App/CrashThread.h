#pragma once
#include <vector>

#include "../Game/PlayerRoster.h"

namespace app {

void CrashThread(std::vector<Player> targetPlayers, bool forever);

}
