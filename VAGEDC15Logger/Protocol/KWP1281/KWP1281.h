#pragma once
#include "../IKWP.h"
#include "KWP1281Block.h"

#include <cstddef>
#include <cinttypes>
#include <string>
#include <list>

#define INIT_5_BAUD_WAKEUP_SYNC_BYTE 0x55

class KWP1281 : public IKWP
{
public:
	KWP1281(std::shared_ptr<ITransport> transport)
		: IKWP(transport), _count(0)
	{}

	std::string connect(int controllerAddress);
	void disconnect();
	std::string requestECUID();
	static std::string parseInitBlocks(const std::vector<KWP1281Block>& blocks);

	void sendACKBlockKeepAlive();


protected:
	
private:
	bool wakeUp(int controllerAddress) override;
	std::string parseInitBlock();
	void sendComplement(uint8_t byte);
	void writeByte(uint8_t byte);
	uint8_t readByteACK();
	void sendByteACK(uint8_t byte);
	void readACK(uint8_t byte);
	void sendACKBlock();
	void sendBlock(KWP1281Block& block);
	KWP1281Block readBlock();
	std::vector<KWP1281Block> readBlocks();
	uint8_t readByte();
	int _count;

};

