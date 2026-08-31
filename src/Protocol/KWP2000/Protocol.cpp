#include "Protocol.h"
#include "Protocol/Utilities.h"
#include "Protocol/ProtocolException.h"
#include "Logging/Logger.h"
#include "Core/Clock.h"
#include <format>
#include <chrono>

namespace kwp2000 {

	Protocol::~Protocol()
	{
		try {
			disconnect();
		}
		catch (...) {}

	}

	void Protocol::waitP3()
	{
		const auto elapsed = std::chrono::steady_clock::now() - getLastActivity();
		const auto target = std::chrono::milliseconds(_timingParams.P3);
		if (elapsed < target) {
			Clock::wait(static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(target - elapsed).count()));
		}
	}

	Message Protocol::readMessage()
	{

		Message message;

		uint8_t expectedChecksum{ 0 };

		uint8_t format = readByte();
		expectedChecksum += format;

		uint8_t len = format & 0x3F;
		uint8_t toRead = len - 1;

		if (len == 0) {
			// This case is normally not possible
			throw ProtocolException{ std::format("Invalid format byte 0x{:02X}", format), ProtocolException::ExceptionName::BAD_FRAME };
		}

		std::vector<uint8_t> read = readBytes(toRead + 3);

		for (auto b : read) {
			expectedChecksum += b;
		}


		message.format = format;
		message.target = read[0];
		message.source = read[1];
		message.sid = read[2];

		for (int i{ 0 }; i < toRead; ++i) {
			message.data.assign(read.begin() + 3, read.end());
		}

		uint8_t checksum = readByte();


		if (checksum != expectedChecksum) {
			throw ProtocolException{ 
				std::format("Checksum of received block does not match expected value (got 0x{:02X} instead of 0x{:02X})", checksum, expectedChecksum),
				ProtocolException::ExceptionName::BAD_CHECKSUM
			};
		}

		if (message.sid == static_cast<uint8_t>(Message::MessageSID::ERROR_SID)) {
			const unsigned nrc = message.data.size() < 2 ? 0 : message.data[1];
			throw ProtocolException{ 
				std::format("ECU negative response, NRC 0x{:02X}\n, complete response: {}", nrc, message.toString()),
				ProtocolException::ExceptionName::ERROR_RETURNED
			};
		}

		return message;
	}

	void Protocol::sendMessage(Message& message)
	{

		waitP3();

		message.source = 0xF1;
		message.target = _controllerAddress;

		auto bytes = message.serialize();

		for (size_t i = 0; i < bytes.size(); ++i) {
			writeByte(bytes[i], false);
			if (i + 1 < bytes.size()) Clock::wait(_timingParams.P4);
		}


		readBytes(bytes.size());

	}

	Message Protocol::sendReceive(Message& message) {

		int maxTry{ 3 };
		int actTry{ 0 };

		while (actTry <= maxTry) {

			try {
				sendMessage(message);
				return readMessage();
			}
			catch (ProtocolException const& e) {
				if (actTry == maxTry) throw;
				else if (e.name == ProtocolException::ExceptionName::BAD_PROTOCOL)
					throw;

				Logger::debug("Protocol {}: {}", e.toString(), e.what());
				Logger::debug("Message will be sent again");
				resync();
			}
			actTry++;
		}

		throw ProtocolException{ "Unhandled protocol exception" };

	}

	void Protocol::resync() {
		Clock::threadWait(50);
		_transport->emptyTXBuffer();
		_transport->emptyRXBuffer();
	}

	void Protocol::onWakeUp(uint16_t version)
	{

		if (version < 2000) {
			throw ProtocolException{ std::format(
				"Expected KWP >= 2000, ECU announced {}", version),  ProtocolException::ExceptionName::BAD_PROTOCOL };
		}

		readComplement(::Protocol::Utilities::matchParity(_controllerAddress, _parityEven));

		_connected = true;
		Logger::info("Connected to KWP2000 !");

		Clock::wait(100);

	}

	void Protocol::disconnect()
	{
		if (isDisconnectedDueToInactivity() || !_connected) {
			_connected = false;
			return;
		}

		/*Message stop{};
		stop.format = 0x80;
		stop.sid = static_cast<uint8_t>(Message::MessageSID::STOP_COMMUNICATION);
		sendReceive(stop);*/
		_connected = false;
	}
}