#pragma once
#include <cstdint>

class VoiceFrame {
public:
	static constexpr int kMaxSize = 0x2000;

	static int Build(std::uint8_t* out, int payloadBytes,
					 std::uint32_t section, std::uint32_t sequence,
					 std::uint32_t sampleRate);
};
