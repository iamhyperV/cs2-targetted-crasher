#include "VoiceFrame.h"

#include <cstring>

namespace {

std::uint8_t bits[VoiceFrame::kMaxSize];
std::uint32_t bitPos = 0;
std::uint8_t inner[VoiceFrame::kMaxSize];
std::uint8_t outer[VoiceFrame::kMaxSize];

void SetBit(std::uint32_t pos)
{
	bits[pos >> 3] |= (std::uint8_t)(1u << (pos & 7));
}

void WriteVarintBits(std::uint32_t value)
{
	for (;;) {
		for (std::uint32_t k = 0; k < 7; ++k)
			if (value & (1u << k))
				SetBit(bitPos + k);
		if (value < 0x80u)
			break;
		SetBit(bitPos + 7);
		value >>= 7;
		bitPos += 8;
	}
	bitPos += 8;
}

int PutVarint(std::uint8_t* buffer, int pos, std::uint32_t value)
{
	int written = 0;
	do {
		std::uint8_t byte = (std::uint8_t)(value & 0x7F);
		value >>= 7;
		if (value != 0)
			byte |= 0x80;
		buffer[pos + written++] = byte;
	} while (value != 0);
	return written;
}

}

int VoiceFrame::Build(std::uint8_t* out, int payloadBytes,
					  std::uint32_t section, std::uint32_t sequence,
					  std::uint32_t sampleRate)
{
	int pos = 0;
	inner[pos++] = 0x08;
	inner[pos++] = 0x00;
	inner[pos++] = 0x12;
	pos += PutVarint(inner, pos, (std::uint32_t)payloadBytes);
	memset(inner + pos, 0x55, payloadBytes);
	pos += payloadBytes;
	inner[pos++] = 0x18;
	pos += PutVarint(inner, pos, sequence);
	inner[pos++] = 0x20;
	pos += PutVarint(inner, pos, section);
	inner[pos++] = 0x28;
	pos += PutVarint(inner, pos, sampleRate);
	int innerLength = pos;

	pos = 0;
	outer[pos++] = 0x0A;
	pos += PutVarint(outer, pos, (std::uint32_t)innerLength);
	memcpy(outer + pos, inner, innerLength);
	pos += innerLength;
	outer[pos++] = 0x10;
	outer[pos++] = 0x00;
	int outerLength = pos;

	memset(bits, 0, sizeof(bits));
	bitPos = 0;
	SetBit(0);
	SetBit(5);
	bitPos = 6;
	SetBit(10);
	bitPos = 14;
	WriteVarintBits((std::uint32_t)outerLength);

	for (int i = 0; i < outerLength; ++i) {
		std::uint8_t byte = outer[i];
		for (int k = 0; k < 8; ++k)
			if (byte & (1u << k))
				SetBit(bitPos + k);
		bitPos += 8;
	}

	int total = (int)((bitPos + 7) >> 3);
	if (total > kMaxSize)
		return 0;
	memcpy(out, bits, total);
	return total;
}
