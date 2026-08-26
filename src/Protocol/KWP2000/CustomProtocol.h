#pragma once
#include "Protocol/KWP2000/Protocol.h"
#include <vector>
#include <filesystem>

#define MAX_READ_RAM 60

namespace kwp2000 {
	class CustomProtocol : public Protocol
	{

		using Protocol::Protocol;
	public:
		std::vector<uint16_t> customLogRead();
		std::vector<uint16_t> readRam(uint32_t addr, size_t size);
		std::vector<uint16_t> readRamChunk(uint32_t startAddr, uint32_t stopAddr);
		void dumpRamToFile(const std::filesystem::path& path, uint32_t startAddr, uint32_t stopAddr);
		void prepareLogVariables(const std::vector<uint16_t>& addresses);
	private:
		void findFreeRam(uint32_t startAddr, uint32_t stopAddr, uint32_t nContiguousBytes);
		size_t _preparedCount{ 0 };
	};

}


