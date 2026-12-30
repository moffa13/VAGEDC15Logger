#include "CustomProtocol.h"
#include "Protocol/ConnectionGuard.h"
#include "Protocol/KWP2000/Message.h"
#include "Protocol/ProtocolException.h"
#include <vagedc15/Logging/Logger.h>

namespace kwp2000 {
	void CustomProtocol::prepareLogVariables(const std::vector<uint16_t>& addresses)
	{

		ConnectionGuard g{ _connected };

		Message setVarsMessage{};
		Message recv;
		setVarsMessage.format = 0x80;
		setVarsMessage.sid = 0x28;

		// Sub command to set ram variables
		setVarsMessage.data.push_back(0x01);

		for (auto addr : addresses) {
			setVarsMessage.data.push_back(static_cast<uint8_t>(addr >> 8));
			setVarsMessage.data.push_back(static_cast<uint8_t>(addr & 0xFF));
		}

		recv = sendReceive(setVarsMessage);

		_preparedCount = addresses.size();

		g.commit();

	}

	std::vector<uint16_t> CustomProtocol::customLogRead()
	{

		if (_preparedCount == 0)
			throw std::logic_error{ "Trying to read variables but no variable list was set" };

		ConnectionGuard g{ _connected };

		Message getVarsMessage{};
		Message recv;
		std::vector<uint16_t> variables{};

		getVarsMessage.format = 0x80;
		getVarsMessage.sid = 0x28;

		// Sub command to retrieve ram variables
		getVarsMessage.data.push_back(0x02);

		recv = sendReceive(getVarsMessage);

		// Size is determined by 6 bytes so it surely fits into an uint8_t
		uint8_t messageSize = static_cast<uint8_t>(recv.data.size());

		if (messageSize % 2 != 0)
			throw ProtocolException{ "ECU returned an odd number of bytes", ProtocolException::ExceptionName::INVALID_RESPONSE };

		variables.reserve(messageSize / 2);

		for (uint8_t i{ 0 }; i < messageSize; i += 2) {
			variables.push_back((static_cast<uint16_t>(recv.data[i]) << 8) | recv.data[i + 1]);
		}

		if (variables.size() != _preparedCount) {
			throw ProtocolException{ 
				std::format("The ECU responded with a number of variables ({}) different to what was requested ({})", variables.size(), _preparedCount),
				ProtocolException::ExceptionName::INVALID_RESPONSE
			};
		}

		g.commit();

		return variables;
	}

	std::vector<uint16_t> CustomProtocol::readRam(uint32_t addr, size_t size)
	{

		if (size > MAX_READ_RAM) {
			throw std::invalid_argument{ std::format("A maximum of {} bytes can be read per request", MAX_READ_RAM) };
		}

		if ((size % 2) != 0) {
			throw std::invalid_argument{ "The number of requested bytes should be even" };
		}

		ConnectionGuard g{ _connected };

		Logger::debug("Reading from 0x{:05X} to 0x{:05X}", addr, addr + size);

		Message getVarsMessage{};
		Message recv;
		std::vector<uint16_t> chunk{};

		uint8_t addrHigh = static_cast<uint8_t>(addr >> 16);
		uint8_t addrMiddle = static_cast<uint8_t>(addr >> 8);
		uint8_t addrLow = static_cast<uint8_t>(addr);

		getVarsMessage.format = 0x80;
		getVarsMessage.sid = 0x28;

		// Sub command to read ram address
		getVarsMessage.data.push_back(0x04);

		// The address split into bytes
		getVarsMessage.data.push_back(addrHigh);
		getVarsMessage.data.push_back(addrMiddle);
		getVarsMessage.data.push_back(addrLow);

		// how many bytes to read
		// cast to uint8_t because max can be read ~62
		getVarsMessage.data.push_back(static_cast<uint8_t>(size));


		recv = sendReceive(getVarsMessage);


		uint8_t messageSize = static_cast<uint8_t>(recv.data.size());

		if (messageSize % 2 != 0)
			throw ProtocolException{ "ECU returned an odd number of bytes",  ProtocolException::ExceptionName::INVALID_RESPONSE };

		chunk.reserve(messageSize / 2);

		for (uint8_t i{ 0 }; i < messageSize; i += 2) {
			chunk.push_back((static_cast<uint16_t>(recv.data[i + 1]) << 8) | recv.data[i]);
		}

		g.commit();

		return chunk;

	}

	void CustomProtocol::changeCodeblock(CODEBLOCK cdb)
	{
	
		ConnectionGuard g{ _connected };
		Message changeCdbMessage{};
		Message recv;


		changeCdbMessage.format = 0x80;
		changeCdbMessage.sid = 0x28;

		// Sub command to change current codeblock
		changeCdbMessage.data.push_back(0x05);

		changeCdbMessage.data.push_back(static_cast<uint8_t>(cdb));


		recv = sendReceive(changeCdbMessage);

		g.commit();
	}

}

