#include "Target.h"

void Target::Prepare()
{
	identityType = 16;
	identitySize = 8;
	identitySteamId = steamId;
	sequence = 2130706432;
	bytesSent = 0;
	sendsOk = 0;
	sendsFailed = 0;
	lastResult = 0;
	disconnected = false;
	failed = false;
	lastSendOkTick = 0;
}
