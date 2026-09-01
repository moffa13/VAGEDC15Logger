#pragma once
#include "Protocol/KWP2000/Protocol.h"
#include <vector>

namespace kwp2000 {
	class CustomProtocol : public Protocol
	{

		using Protocol::Protocol;
	public:
		std::vector<uint16_t> customLogRead();
		std::vector<uint16_t> readRam(uint32_t addr, size_t size);
		void prepareLogVariables(const std::vector<uint16_t>& addresses);
		static constexpr uint32_t MAX_READ_RAM = 60;
	private:
		size_t _preparedCount{ 0 };
	};

}


