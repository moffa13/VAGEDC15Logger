#include "CustomKWP2000.h"

#include "../../Logger.h"
#include "../../MeasurementCatalog.h"

void CustomKWP2000::prepareLogVariables(std::vector<std::string> const& vec, const MeasurementCatalog& catalog)
{

	std::vector<uint16_t> addresses;

	for (const auto& logVariable : vec) {
		addresses.push_back(catalog.getFromName(logVariable).ramVariable);
	}

	customLogRamSetVars(addresses);

}

void CustomKWP2000::customLogRamSetVars(const std::vector<uint16_t>& addresses)
{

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

}

std::vector<uint16_t> CustomKWP2000::customLogRead()
{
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
		throw std::runtime_error{ "ECU returned an odd number of bytes" };

	variables.reserve(messageSize / 2);

	for (uint8_t i{ 0 }; i < messageSize; i+=2) {
		variables.push_back((static_cast<uint16_t>(recv.data[i]) << 8) | recv.data[i + 1]);
	}

	return variables;
}

void CustomKWP2000::findFreeRam(uint32_t startAddr, uint32_t stopAddr, uint32_t nContiguousBytes)
{

	// Yet to be implemented
	
}
