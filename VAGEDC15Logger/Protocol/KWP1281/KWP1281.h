#pragma once
#include "../IKWP.h"
#include "KWP1281Block.h"

#include <cstddef>
#include <cinttypes>
#include <string>
#include <list>

class KWP1281 : public IKWP
{
public:
	KWP1281(std::shared_ptr<ITransport> transport);
	std::string connect(int controllerAddress);
	void disconnect();
	std::string requestECUID();
	static std::string parseInitBlocks(const std::vector<KWP1281Block>& blocks);
	void sendACKBlockKeepAlive();
	virtual int getBaudRate() override;
private:
	virtual void onWakeUp(uint16_t version) override;
	std::string parseInitBlock();
	uint8_t readByteACK();
	void sendByteACK(uint8_t byte);
	void sendACKBlock();
	void sendBlock(KWP1281Block& block);
	KWP1281Block readBlock();
	std::vector<KWP1281Block> readBlocks();
	int _count;

};

