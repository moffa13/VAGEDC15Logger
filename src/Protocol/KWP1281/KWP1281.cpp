#include "KWP1281.h"
#include "Core/Clock.h"
#include "Logging/Logger.h"
#include "Protocol/KWP1281/KWP1281Block.h"
#include "Protocol/KWP1281/KWP1281ACKBlock.h"
#include "Protocol/ProtocolException.h"
#include "Protocol/ConnectionGuard.h"
#include "Protocol/KWP1281/KWP1281DTCBlock.h"
#include <format>
#include <optional>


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
	endBlock.title = static_cast<uint8_t>(KWP1281Block::BlockTitleReq::END_OF_COMMUNICATION);
	sendBlock(endBlock);
	_connected = false;
}

std::string KWP1281::requestECUID() {
	ConnectionGuard g{ _connected };

	KWP1281Block ecuIDBlock;
	ecuIDBlock.title = static_cast<uint8_t>(KWP1281Block::BlockTitleReq::ECU_ID);
	sendBlock(ecuIDBlock);
	auto response = readBlocks();

	g.commit();
	
	return parseInitBlocks(response);

}

std::vector<DTC> KWP1281::clearDTC() {
	ConnectionGuard g{ _connected };

	KWP1281Block dtcClearBlock;
	dtcClearBlock.title = static_cast<uint8_t>(KWP1281Block::BlockTitleReq::CLEAR_DTC);
	sendBlock(dtcClearBlock);
	auto response = readBlocks();

	g.commit();
	KWP1281DTCBlock allDTCs = static_cast<KWP1281DTCBlock>(concatenateMultipleBlocks(response, KWP1281Block::BlockTitleResp::DTC));
	return allDTCs.getDTCs();
}

std::vector<DTC> KWP1281::requestDTC() {
	ConnectionGuard g{ _connected };

	KWP1281Block dtcRequestBlock;
	dtcRequestBlock.title = static_cast<uint8_t>(KWP1281Block::BlockTitleReq::DTC);
	sendBlock(dtcRequestBlock);
	auto response = readBlocks();

	g.commit();


	KWP1281DTCBlock allDTCs = static_cast<KWP1281DTCBlock>(concatenateMultipleBlocks(response, KWP1281Block::BlockTitleResp::DTC));
	return allDTCs.getDTCs();
}

std::string KWP1281::parseInitBlocks(const std::vector<KWP1281Block>& blocks)
{

	KWP1281Block id = concatenateMultipleBlocks(blocks, KWP1281Block::BlockTitleResp::ASCII);
	return std::string{ id.data.begin(), id.data.end() };
}

KWP1281Block KWP1281::concatenateMultipleBlocks(const std::vector<KWP1281Block>& blocks, std::optional<KWP1281Block::BlockTitleResp> expectedType)
{
	if (blocks.empty()) throw std::runtime_error{ "Block list is empty" };

	const uint8_t title = expectedType ? static_cast<uint8_t>(*expectedType) : blocks[0].title;

	KWP1281Block finalBlock;
	finalBlock.title = title;

	size_t total = 0;
	for (const auto& b : blocks) {
		total += b.data.size();
	}
	finalBlock.data.reserve(total);

	for (size_t i = 0; i < blocks.size(); ++i) {
		if (blocks[i].title != title) {
			throw std::logic_error{ std::format("Block #{}: expected title 0x{:02X}, got 0x{:02X}", i, title, blocks[i].title) };
		}
		finalBlock.data.insert(finalBlock.data.end(), blocks[i].data.begin(), blocks[i].data.end());
	}

	return finalBlock;
}

void KWP1281::sendBlock(KWP1281Block& block)
{


	block.counter = ++_count;

	auto bytes = block.serialize(false);

	for (auto byte : bytes) {
		sendByteReadComplement(byte);
	}

	writeByte(0x03);

}

void KWP1281::sendACKBlockKeepAlive()
{

	ConnectionGuard g{ _connected };

	sendACKBlock();
	const auto response = readBlock();

	if (response.title != static_cast<uint8_t>(KWP1281Block::BlockTitleCommon::ACK)) {
		throw ProtocolException{ std::format(
			"Keep-alive: expected ACK (0x09), got 0x{:X}", response.title) };
	}

	g.commit();
}

void KWP1281::onWakeUp(uint16_t version)
{

	if (version != 1281) {
		throw ProtocolException{ std::format(
			"Expected KWP1281, ECU announced {}", version) };
	}

	Logger::debug("Connected to KWP1281 !");

}

void KWP1281::sendACKBlock()
{

	KWP1281ACKBlock ACKBlock;
	sendBlock(ACKBlock);

}

KWP1281Block KWP1281::readBlock()
{

	KWP1281Block result;

	uint8_t len = readByteSendComplement();

	result.counter = readByteSendComplement();

	result.title = readByteSendComplement();
		
	for (uint8_t i{ 0 }; i < len - 3; ++i) {
		result.data.push_back(readByteSendComplement());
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
		
		if (	block.title == static_cast<uint8_t>(KWP1281Block::BlockTitleCommon::ACK)
			||	block.title == static_cast<uint8_t>(KWP1281Block::BlockTitleResp::NAK)
		) {
			break;
		}

		sendACKBlock();
		list.push_back(std::move(block));

	}

	

	return list;

}


uint8_t KWP1281::readByteSendComplement()
{
	uint8_t read = readByte();
	sendComplement(read);
	return read;
}


void KWP1281::sendByteReadComplement(uint8_t byte)
{
	writeByte(byte);
	readComplement(byte);
}


