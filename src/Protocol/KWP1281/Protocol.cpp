#include "Core/Clock.h"
#include "Protocol.h"
#include "Protocol/ConnectionGuard.h"
#include "Protocol/KWP1281/Block.h"
#include "Protocol/KWP1281/Response.h"
#include "Protocol/ProtocolException.h"
#include <vagedc15/Logging/Logger.h>

#include <format>

namespace kwp1281 {
	Protocol::Protocol(std::shared_ptr<ITransport> transport)
		: IKWP(std::move(transport)), _count(0)
	{}

	Protocol::~Protocol()
	{
		try {
			disconnect();
		}
		catch (...) {}

	}

	std::string Protocol::connect(uint8_t controllerAddress)
	{

		_count = 0; // In case we reconnect to the control unit
		Clock::wait(2200); // Wait this amount of time to be sure not to fall inside KWP2000

		wakeUp(controllerAddress);

		Response ecuIDResponse{ readBlocks(), Block::BlockTitleResp::ASCII };

		_connected = true;

		_ecuID = ecuIDResponse.asText();

		return ecuIDResponse.asText();
	}

	void Protocol::disconnect()
	{
		if (isDisconnectedDueToInactivity() || !_connected) {
			_connected = false;
			return;
		}
		Block endBlock{ Block::makeEndOfCommunicationBlock() };
		sendBlock(endBlock);
		_connected = false;
	}

	std::string Protocol::requestECUID() {
		ConnectionGuard g{ _connected };

		Block ecuIDBlock{ Block::makeECUIDBlock() };
		sendBlock(ecuIDBlock);
		auto response = readBlocks();

		g.commit();
		Response ecuIDResponse{ response, Block::BlockTitleResp::ASCII };
		return ecuIDResponse.asText();

	}

	std::vector<DTC> Protocol::clearDTC() {
		ConnectionGuard g{ _connected };

		Block dtcClearBlock{ Block::makeDTCClearBlock() };
		sendBlock(dtcClearBlock);
		auto response = readBlocks();

		g.commit();
		Response allDTCs{ response, Block::BlockTitleResp::DTC };
		return allDTCs.asDTCList();
	}

	std::vector<DTC> Protocol::requestDTC() {
		ConnectionGuard g{ _connected };

		Block dtcRequestBlock{ Block::makeDTCRequestBlock() };

		sendBlock(dtcRequestBlock);
		auto response = readBlocks();

		g.commit();


		Response allDTCs{ response, Block::BlockTitleResp::DTC };
		return allDTCs.asDTCList();
	}

	void Protocol::sendBlock(Block& block)
	{


		block.counter = ++_count;

		auto bytes = block.serialize(false);

		for (auto byte : bytes) {
			sendByteReadComplement(byte);
		}

		writeByte(0x03);

	}

	void Protocol::sendACKBlockKeepAlive()
	{

		ConnectionGuard g{ _connected };

		sendACKBlock();
		const auto response = readBlock();

		if (response.title != static_cast<uint8_t>(Block::BlockTitleCommon::ACK)) {
			throw ProtocolException{ 
				std::format("Keep-alive: expected ACK (0x09), got 0x{:X}", response.title),
				ProtocolException::ExceptionName::WRONG_BLOCK
			};
		}

		g.commit();
	}

	void Protocol::onWakeUp(uint16_t version)
	{

		if (version != 1281) {
			throw ProtocolException{ 
				std::format("Expected KWP1281, ECU announced {}", version),
				ProtocolException::ExceptionName::BAD_PROTOCOL
			};
		}

		Logger::debug("Connected to KWP1281 !");

	}

	void Protocol::sendACKBlock()
	{

		Block ACKBlock{ Block::makeACKBlock() };
		sendBlock(ACKBlock);

	}

	Block Protocol::readBlock()
	{

		Block result;

		uint8_t len = readByteSendComplement();

		result.counter = readByteSendComplement();

		result.title = readByteSendComplement();

		for (uint8_t i{ 0 }; i < len - 3; ++i) {
			result.data.push_back(readByteSendComplement());
		}

		uint8_t end = readByte();

		if (end != 0x03) {
			throw ProtocolException{ "End of block is not 0x03", ProtocolException::ExceptionName::BAD_END_OF_BLOCK };
		}

		_count = result.counter;

		return result;

	}

	std::vector<Block> Protocol::readBlocks()
	{
		std::vector<Block> list;

		while (true) {

			auto block = readBlock();

			if (block.title == static_cast<uint8_t>(Block::BlockTitleCommon::ACK)
				|| block.title == static_cast<uint8_t>(Block::BlockTitleResp::NAK)
				) {
				break;
			}

			sendACKBlock();
			list.push_back(std::move(block));

		}



		return list;

	}


	uint8_t Protocol::readByteSendComplement()
	{
		uint8_t read = readByte();
		sendComplement(read);
		return read;
	}


	void Protocol::sendByteReadComplement(uint8_t byte)
	{
		writeByte(byte);
		readComplement(byte);
	}


}


