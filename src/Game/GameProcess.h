#pragma once
#include <cstdint>

class GameProcess {
public:
	bool Attach();

	bool Read(std::uint64_t address, void* buffer, size_t size) const;
	std::uint32_t ReadU32(std::uint64_t address) const;
	std::uint64_t ReadU64(std::uint64_t address) const;
	bool ReadText(std::uint64_t address, char* out, size_t size) const;

	std::uint64_t ClientBase() const { return clientBase_; }

private:
	void* handle_ = nullptr;
	std::uint64_t clientBase_ = 0;
};
