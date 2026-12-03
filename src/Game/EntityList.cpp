#include "EntityList.h"

#include "GameOffsets.h"
#include "GameProcess.h"

namespace {

constexpr std::uint64_t kChunkOffset = 0x10;
constexpr std::uint64_t kChunkStride = 0x8;
constexpr std::uint64_t kSlotStride = 0x70;
constexpr int kControllerSlots = 64;

std::vector<std::uint64_t> Walk(const GameProcess& process,
								std::uint64_t listBase)
{
	std::vector<std::uint64_t> controllers;

	for (int slot = 1; slot <= kControllerSlots; ++slot) {
		std::uint64_t index = (std::uint64_t)(slot & 0x7FFF);
		std::uint64_t chunk = process.ReadU64(
			listBase + kChunkStride * (index >> 9) + kChunkOffset);
		if (chunk == 0)
			continue;

		std::uint64_t entity = process.ReadU64(
			chunk + kSlotStride * (index & 0x1FF));
		if (entity != 0)
			controllers.push_back(entity);
	}
	return controllers;
}

}

EntityList::EntityList(const GameProcess& process, const GameOffsets& offsets)
	: process_(process), offsets_(offsets)
{
}

std::vector<std::uint64_t> EntityList::Controllers() const
{
	std::uint64_t global = process_.ClientBase() + offsets_.entityList;

	std::vector<std::uint64_t> controllers = Walk(process_,
												  process_.ReadU64(global));
	if (controllers.empty())
		controllers = Walk(process_, global);
	return controllers;
}
