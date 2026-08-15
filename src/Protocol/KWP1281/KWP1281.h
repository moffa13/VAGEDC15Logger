#pragma once
#include "Protocol/IKWP.h"
#include "KWP1281Block.h"

#include <cstddef>
#include <cinttypes>
#include <string>

class KWP1281 : public IKWP
{
public:
//dezd
	//zdzd
		//zd
	KWP1281(std::shared_ptr<ITransport> transport);
	virtual ~KWP1281();
	std::string connect(int controllerAddress);
	virtual void disconnect() override;
	std::string requestECUID();
	static std::string parseInitBlocks(const std::vector<KWP1281Block>& blocks);
	void sendACKBlockKeepAlive();
	inline virtual int getBaudRate() const override { return 9600; }
	inline virtual std::chrono::milliseconds getTimeout() const override { return std::chrono::milliseconds(1000); }
private:
	virtual void onWakeUp(uint16_t version) override;
	uint8_t readByteACK();
	void sendByteACK(uint8_t byte);
	void sendACKBlock();
	void sendBlock(KWP1281Block& block);
	KWP1281Block readBlock();
	std::vector<KWP1281Block> readBlocks();
	int _count{ 0 };

};

