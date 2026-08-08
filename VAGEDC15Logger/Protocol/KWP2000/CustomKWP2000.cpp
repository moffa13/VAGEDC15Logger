#include "CustomKWP2000.h"

#include "../../Logger.h"

void CustomKWP2000::customLogRamSetVars(std::vector<uint16_t> addresses)
{

	KWP2000Message setVarsMessage{};
	KWP2000Message recv;
	setVarsMessage.format = 0x80;
	setVarsMessage.sid = 0x28;

	// Sub command to set ram variables
	setVarsMessage.data.push_back(0x01);

	for (auto addr : addresses) {
		setVarsMessage.data.push_back(addr << 8);
		setVarsMessage.data.push_back(addr & 0xFF);
	}

	sendMessage(setVarsMessage);
	recv = readMessage();
	Logger::print(recv.toString());

}

std::vector<uint16_t> CustomKWP2000::customLogRead()
{
	KWP2000Message getVarsMessage{};
	KWP2000Message recv;
	getVarsMessage.format = 0x80;
	getVarsMessage.sid = 0x28;

	// Sub command to retrieve ram variables
	getVarsMessage.data.push_back(0x02);

	sendMessage(getVarsMessage);
	recv = readMessage();
	Logger::print(recv.toString());
	return {};
}