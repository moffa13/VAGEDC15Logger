#pragma once
#include "Protocol/ECUSession.h"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <vector>

namespace ECUReadRam {

	std::vector<uint16_t> readRamChunk(ECUSession& session, std::function<bool()> stopPredicate, uint32_t startAddr, uint32_t stopAddr);
	void dumpRamToFile(ECUSession& session, std::function<bool()> stopPredicate, const std::filesystem::path& path, uint32_t startAddr, uint32_t stopAddr);
	void findFreeRam(uint32_t startAddr, uint32_t stopAddr, uint32_t nContiguousBytes);
}