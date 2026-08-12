#include "CustomKWP2000.h"
#include "Protocol/ProtocolException.h"
#include "Protocol/ConnectionGuard.h"


void CustomKWP2000::prepareLogVariables(const std::vector<uint16_t>& addresses)
{

	ConnectionGuard g{ _connected };

	KWP2000Message setVarsMessage{};
	KWP2000Message recv;
	setVarsMessage.format = 0x80;
	setVarsMessage.sid = 0x28;

	// Sub command to set ram variables
	setVarsMessage.data.push_back(0x01);

	for (auto addr : addresses) {
		setVarsMessage.data.push_back(static_cast<uint8_t>(addr >> 8));
		setVarsMessage.data.push_back(static_cast<uint8_t>(addr & 0xFF));
	}

	sendMessage(setVarsMessage);
	recv = readMessage();

	_preparedCount = addresses.size();

	g.commit();

}

std::vector<uint16_t> CustomKWP2000::customLogRead()
{

	if (_preparedCount == 0)
		throw std::logic_error{ "Trying to read variables but no variable list was set" };

	ConnectionGuard g{ _connected };

	KWP2000Message getVarsMessage{};
	KWP2000Message recv;
	std::vector<uint16_t> variables{};

	getVarsMessage.format = 0x80;
	getVarsMessage.sid = 0x28;

	// Sub command to retrieve ram variables
	getVarsMessage.data.push_back(0x02);

	sendMessage(getVarsMessage);
	recv = readMessage();

	uint8_t messageSize = recv.data.size();

	if (messageSize % 2 != 0)
		throw ProtocolException{ "ECU returned an odd number of bytes" };

	variables.reserve(messageSize / 2);

	for (uint8_t i{ 0 }; i < messageSize; i+=2) {
		variables.push_back((static_cast<uint16_t>(recv.data[i]) << 8) | recv.data[i + 1]);
	}

	if (variables.size() != _preparedCount) {
		throw ProtocolException{std::format("The ECU responded with a number of variables ({}) different to what was requested ({})", variables.size(), _preparedCount)};
	}

	g.commit();

	return variables;
}

void CustomKWP2000::findFreeRam(uint32_t startAddr, uint32_t stopAddr, uint32_t nContiguousBytes)
{

	// Yet to be implemented
	
}
