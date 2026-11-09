#include "Core/Clock.h"
#include "ECUReadRam.h"
#include "Protocol/ECUSession.h"
#include "Protocol/KWP2000/CustomProtocol.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <stdexcept>

namespace ECUReadRam {

	std::vector<uint16_t> readRamChunk(ECUSession& session, std::function<bool()> stopPredicate, uint32_t startAddr, uint32_t stopAddr)
	{

		kwp2000::CustomProtocol& customProtocol = dynamic_cast<kwp2000::CustomProtocol&>(session.kwp2000());

		std::vector<uint16_t> chunk;

		size_t sizeByte = stopAddr - startAddr;

		if (sizeByte % 2 != 0 || sizeByte == 0) {
			throw std::invalid_argument{ "Should read a pair number of bytes greater than 0" };
		}

		chunk.reserve(sizeByte / 2);

		uint32_t maxRead{ kwp2000::CustomProtocol::MAX_READ_RAM};
		uint32_t currAddr = startAddr;

		auto action = [&]() {
			while (currAddr < stopAddr) {
				if (currAddr + kwp2000::CustomProtocol::MAX_READ_RAM > stopAddr)
				{
					maxRead = stopAddr - currAddr;
				}

				auto&& newChunk = customProtocol.readRam(currAddr, maxRead);
				Clock::wait(3);
				chunk.insert(chunk.end(), std::make_move_iterator(newChunk.begin()), std::make_move_iterator(newChunk.end()));

				currAddr += maxRead;
			}
		};

		auto nullact = []() {};


		if (session.connectKWP2000Safe(action, nullact, nullact, stopPredicate, 5) != ECUSession::SessionResult::Stopped)
			throw std::runtime_error{"Connection failed."};

		return chunk;

	}

	void dumpRamToFile(ECUSession& session, std::function<bool()> stopPredicate, const std::filesystem::path& path, uint32_t startAddr, uint32_t stopAddr)
	{
		std::ofstream f{ path, std::ios::out | std::ios::trunc | std::ios::binary };
		if (!f) {
			throw std::runtime_error{ "Cannot open file" };
		}
		auto chunk = readRamChunk(session, stopPredicate, startAddr, stopAddr);

		f.write(reinterpret_cast<const char*>(chunk.data()), static_cast<std::streamsize>(chunk.size() * sizeof(uint16_t)));
	}

	void findFreeRam(uint32_t startAddr, uint32_t stopAddr, uint32_t nContiguousBytes)
	{

		// Yet to be implemented

	}
}