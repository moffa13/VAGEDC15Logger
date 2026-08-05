#include "KWP1281.h"
#include "../../Transport/Utilities.h"
#include "../../Clock.h"
#include "KWP1281Block.h"
#include "KWP1281ACKBlock.h"

#include <iostream>
#include <cassert>
#include <bitset>
#include <format>


bool KWP1281::wakeUp(int controllerAddress)
{

	init5baud(controllerAddress);

	_transport->emptyRXBuffer();

	uint8_t respByte;

	auto read = _transport->read(&respByte, 1);

	if (read == 0 || respByte != INIT_5_BAUD_WAKEUP_SYNC_BYTE) {
		return false;
	}

	uint8_t kw1, kw2;

	read = _transport->read(&kw1, 1);

	read = _transport->read(&kw2, 1);

	uint16_t version = ((kw2 & 0x7F) << 7) | (kw1 & 0x7F);

	sendComplement(kw2);

	if (version == 1281) {
		return true;
	}
	else {
		return false;
	}

	
}

std::string KWP1281::connect(int controllerAddress)
{

	_count = 0; // In case we reconnect to the control unit
	Clock::wait(2200); // Wait this amount of time to be sure not to fall inside KWP2000

	if (!wakeUp(controllerAddress)) {
		throw std::runtime_error{ "5 baud init failed" };
	}

	auto blocks = readBlocks();
	return parseInitBlocks(blocks);
}

void KWP1281::disconnect()
{
	KWP1281Block endBlock;
	endBlock.title = static_cast<uint8_t>(KWP1281Block::BlockTitle::END_OF_COMMUNICATION);
	sendBlock(endBlock);
}

std::string KWP1281::requestECUID() {
	KWP1281Block ecuIDBlock;
	ecuIDBlock.title = static_cast<uint8_t>(KWP1281Block::BlockTitle::ECU_ID);
	sendBlock(ecuIDBlock);
	auto response = readBlocks();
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

void KWP1281::sendComplement(uint8_t byte) {

	byte = static_cast<uint8_t>(~byte);

	writeByte(byte);
}

void KWP1281::writeByte(uint8_t byte) {
	_transport->write(&byte, 1);
	uint8_t echoByte;
	_transport->read(&echoByte, 1);
	if (echoByte != byte) {
		throw std::logic_error{ "Error receiving echo, value mismatch" };
	}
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

	sendACKBlock();
	const auto response = readBlock();

	if (response.title != static_cast<uint8_t>(KWP1281Block::BlockTitle::ACK)) {
		throw std::logic_error{ std::format(
			"Keep-alive: expected ACK (0x09), got 0x{:X}", response.title) };
	}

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
		throw std::logic_error{ "End of block is not 0x03" };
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

uint8_t KWP1281::readByte()
{

	uint8_t readByte;
	_transport->read(&readByte, 1);
	return readByte;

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

void KWP1281::readACK(uint8_t byte) {


	uint8_t readByte;
	byte = static_cast<uint8_t>(~byte);

	_transport->read(&readByte, 1);
	if (readByte != byte) {
		throw std::logic_error{std::format("KWP 1281 ACK Failed, received 0x{:X} instead of 0x{:X}", readByte, byte)};
	}
}
