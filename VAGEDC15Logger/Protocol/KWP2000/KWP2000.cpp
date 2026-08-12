#include "KWP2000.h"
#include "Protocol/Utilities.h"
#include "Protocol/ProtocolException.h"
#include "Logging/Logger.h"
#include "Clock.h"
#include <format>

KWP2000::~KWP2000()
{
	try {
		disconnect();
	}
	catch (...) {}

}

KWP2000Message KWP2000::readMessage()
{

	KWP2000Message message;

	uint8_t expectedChecksum{ 0 };

	auto next = [&]() {
		uint8_t b = readByte();
		expectedChecksum += b; 
		return b;
	};

	uint8_t format = next();
	uint8_t toRead = (format & 0x3F) - 1;

	
	message.format = format;
	message.target = next();
	message.source = next();
	message.sid = next();

	// Optimize this by creating a readBytes Func
	for (int i{ 0 }; i < toRead; ++i) {
		message.data.push_back(next());
	}

	uint8_t checksum = readByte();
	

	if (checksum != expectedChecksum){
		throw ProtocolException{std::format("Checksum of received block does not match expected value (got 0x{:02X} instead of 0x{:02X})", checksum, expectedChecksum)};
	}

	if (message.sid == static_cast<uint8_t>(KWP2000Message::MessageSID::ERROR_SID)) {
		const unsigned nrc = message.data.empty() ? 0 : message.data[1];
		throw ProtocolException{ std::format("ECU negative response, NRC 0x{:02X}", nrc) };
	}

	return message;
}

void KWP2000::sendMessage(KWP2000Message& message)
{

	Clock::wait(P3);

	message.source = 0xF1;
	message.target = _controllerAddress;

	auto bytes = message.serialize();

	for (auto byte : bytes) {
		writeByte(byte);
		Clock::wait(P4);
	}

}

void KWP2000::onWakeUp(uint16_t version)
{
	
	if (version < 2000) {
		throw std::runtime_error{ std::format(
			"Expected KWP >= 2000, ECU announced {}", version) };
	}

	readACK(Protocol::Utilities::matchParity(_controllerAddress, _parityEven));

	_connected = true;
	Logger::info("Connected to KWP2000 !");

}

void KWP2000::disconnect()
{
	if (isDisconnectedDueToInactivity() || !_connected) {
		_connected = false;
		return;
	}

	KWP2000Message stop{};
	stop.format = 0x80;
	stop.sid = static_cast<uint8_t>(KWP2000Message::MessageSID::STOP_COMMUNICATION);
	sendMessage(stop);
	readMessage();      
	_connected = false;
}
