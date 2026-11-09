#include "Core/Clock.h"
#include "IKWP.h"
#include "Protocol/ProtocolException.h"
#include "Protocol/Utilities.h"
#include <iostream>
#include <vagedc15/Logging/Logger.h>

IKWP::IKWP(std::shared_ptr<ITransport> transport) : _transport(std::move(transport)), _controllerAddress(1), _connected(false)
{}

void IKWP::wakeUp(uint8_t controllerAddress)
{

	_transport->emptyRXBuffer();

	_controllerAddress = controllerAddress;

	Logger::debug("Attempting 5 baud init...");

	init5baud(controllerAddress);

	_transport->emptyRXBuffer();

	uint8_t respByte{};
	auto read = _transport->read(&respByte, 1);
	if (read == 0) {
		throw ProtocolException{ "5 baud init: no response from ECU (timeout)", ProtocolException::ExceptionName::TIMEOUT };
	}
	if (respByte != INIT_5_BAUD_WAKEUP_SYNC_BYTE) {
		throw ProtocolException{ std::format(
			"5 baud init: got 0x{:02X} instead of 0x{:02X}", respByte, INIT_5_BAUD_WAKEUP_SYNC_BYTE), ProtocolException::ExceptionName::TIMEOUT };
	}

	uint8_t kw1, kw2;

	read = _transport->read(&kw1, 1);

	read = _transport->read(&kw2, 1);

	uint16_t version = ((kw2 & 0x7F) << 7) | (kw1 & 0x7F);

	Clock::wait(25);

	sendComplement(kw2);

	onWakeUp(version);

}

ITransport& IKWP::getTransport()
{
	return *_transport;
}

void IKWP::readComplement(uint8_t byte) {

	uint8_t read = readByte();
	uint8_t shouldReadBack = static_cast<uint8_t>(~byte);

	if (read != shouldReadBack) {
		throw ProtocolException{ 
			std::format("Complement read Failed, received 0x{:X} instead of 0x{:X}", read, shouldReadBack),
			ProtocolException::ExceptionName::COMPLEMENT_MISMATCH
		};
	}
}

void IKWP::sendComplement(uint8_t byte) {

	byte = static_cast<uint8_t>(~byte);

	writeByte(byte);
}

void IKWP::onWakeUp(uint16_t version)
{
	std::cout << version << std::endl;
}

uint8_t IKWP::readByte()
{

	uint8_t readByte;
	if (_transport->read(&readByte, 1) != 1) {
		throw ProtocolException{ "KWP read timeout", ProtocolException::ExceptionName::TIMEOUT };
	}
	updateLastActivity();
	return readByte;

}

std::vector<uint8_t> IKWP::readBytes(size_t n)
{
	std::vector<uint8_t> buf(n);

	size_t got = 0;
	while (got < n) {
		const size_t r = _transport->read(buf.data() + got, n - got);
		if (r == 0) {
			throw ProtocolException{ std::format("Timeout: read {} of {} bytes", got, n), ProtocolException::ExceptionName::TIMEOUT };
		}
		got += r;
	}

	updateLastActivity();
	return buf;
}

bool IKWP::isDisconnectedDueToInactivity()
{
	return std::chrono::steady_clock::now() - getLastActivity() > std::chrono::milliseconds(getTimeout());
}

void IKWP::writeByte(uint8_t byte, bool readEcho) {
	_transport->write(&byte, 1);
	if (!readEcho) return;

	uint8_t echoByte{};
	if (_transport->read(&echoByte, 1) != 1) {
		throw ProtocolException{ "Timeout waiting for echo", ProtocolException::ExceptionName::TIMEOUT };
	}
	updateLastActivity();
	if (echoByte != byte) {
		throw ProtocolException{ std::format(
			"Echo mismatch: sent 0x{:02X}, read back 0x{:02X}", byte, echoByte), ProtocolException::ExceptionName::ECHO_MISMATCH };
	}
}
void IKWP::init5baud(uint8_t byte, bool parityEven)
{

	_parityEven = parityEven;

	byte = Protocol::Utilities::matchParity(byte, parityEven);

	_transport->setBreak(true);
	Clock::wait(200);

	for (int i{ 0 }; i < 8; ++i) {
		_transport->setBreak(!static_cast<bool>((byte >> i) & 1));
		Clock::wait(200);
	}

	_transport->setBreak(false);

	Clock::wait(200);

}

void IKWP::updateLastActivity()
{
	_lastActivity = std::chrono::steady_clock::now();
}
