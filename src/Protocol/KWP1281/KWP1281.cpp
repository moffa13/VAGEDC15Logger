#include "KWP1281.h"
#include "KWP1281.h"
#include "Clock.h"
#include "Logging/Logger.h"
#include "KWP1281Block.h"
#include "KWP1281ACKBlock.h"
#include "Protocol/ProtocolException.h"
#include "Protocol/ConnectionGuard.h"
#include <format>


KWP1281::KWP1281(std::shared_ptr<ITransport> transport)
	: IKWP(std::move(transport)), _count(0)
{}

KWP1281::~KWP1281()
{
	try {
		disconnect();
	}
	catch (...) {}
	
}

std::string KWP1281::connect(uint8_t controllerAddress)
{

	_count = 0; // In case we reconnect to the control unit
	Clock::wait(2200); // Wait this amount of time to be sure not to fall inside KWP2000

	wakeUp(controllerAddress);

	auto blocks = parseInitBlocks(readBlocks());

	_connected = true;

	return blocks;
}

void KWP1281::disconnect()
{
	if (isDisconnectedDueToInactivity() || !_connected) {
		_connected = false;
		return;
	}
	KWP1281Block endBlock;
	endBlock.title = static_cast<uint8_t>(KWP1281Block::BlockTitle::END_OF_COMMUNICATION);
	sendBlock(endBlock);
	_connected = false;
}

std::string KWP1281::requestECUID() {
	ConnectionGuard g{ _connected };

	KWP1281Block ecuIDBlock;
	ecuIDBlock.title = static_cast<uint8_t>(KWP1281Block::BlockTitle::ECU_ID);
	sendBlock(ecuIDBlock);
	auto response = readBlocks();

	g.commit();
	return parseInitBlocks(response);
}

std::string KWP1281::parseInitBlocks(const std::vector<KWP1281Block>& blocks)
{

	std::string ecuIDStr{};

	for (const auto& block : blocks) {
		if (block.title != static_cast<uint8_t>(KWP1281Block::BlockTitle::ASCII)) {
			throw std::logic_error{ std::format("Not an init block (ascii type) provided, got 0x{:X}", block.title) };
		}
		ecuIDStr.insert(ecuIDStr.end(), block.data.begin(), block.data.end());
	}
	

	return ecuIDStr;
}

void KWP1281::sendBlock(KWP1281Block& block)
{


	block.counter = ++_count;

	auto bytes = block.serialize(false);

	for (auto byte : bytes) {
		sendByteACK(byte);
	}

	writeByte(0x03);

}

void KWP1281::sendACKBlockKeepAlive()
{

	ConnectionGuard g{ _connected };

	sendACKBlock();
	const auto response = readBlock();

	if (response.title != static_cast<uint8_t>(KWP1281Block::BlockTitle::ACK)) {
		throw ProtocolException{ std::format(
			"Keep-alive: expected ACK (0x09), got 0x{:X}", response.title) };
	}

	g.commit();
}

void KWP1281::onWakeUp(uint16_t version)
{

	if (version != 1281) {
		throw std::runtime_error{ std::format(
			"Expected KWP1281, ECU announced {}", version) };
	}

	Logger::info("Connected to KWP1281 !");

}

void KWP1281::sendACKBlock()
{

	KWP1281ACKBlock ACKBlock;
	sendBlock(ACKBlock);

}

KWP1281Block KWP1281::readBlock()
{

	KWP1281Block result;

	uint8_t len = readByteACK();
	//Utilities::debugByte("Len", len);

	result.counter = readByteACK();
	//Utilities::debugByte("Counter", result.counter);

	result.title = readByteACK();
	//Utilities::debugByte("Title", result.title);
		
	for (uint8_t i{ 0 }; i < len - 3; ++i) {
		result.data.push_back(readByteACK());
	}

	uint8_t end = readByte();

	if (end != 0x03) {
		throw ProtocolException{ "End of block is not 0x03" };
	}
	
	_count = result.counter;

	return result;

}

std::vector<KWP1281Block> KWP1281::readBlocks()
{
	std::vector<KWP1281Block> list;

	while (true) {

		auto block = readBlock();
		
		if (	block.title == static_cast<uint8_t>(KWP1281Block::BlockTitle::ACK)
			||	block.title == static_cast<uint8_t>(KWP1281Block::BlockTitle::NAK)
		) {
			break;
		}

		sendACKBlock();
		list.push_back(std::move(block));

	}

	

	return list;

}


uint8_t KWP1281::readByteACK()
{

	uint8_t readByte;
	_transport->read(&readByte, 1);
	sendComplement(readByte);
	return readByte;

}


void KWP1281::sendByteACK(uint8_t byte)
{

	writeByte(byte);
	readACK(byte);

}


