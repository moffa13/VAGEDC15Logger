#pragma once
#include "Protocol/IKWP.h"
#include "KWP1281Block.h"
#include <string>

class KWP1281 : public IKWP
{
public:
	KWP1281(std::shared_ptr<ITransport> transport);
	virtual ~KWP1281();
	std::string connect(uint8_t controllerAddress);
	virtual void disconnect() override;
	std::string requestECUID();
	static std::string parseInitBlocks(const std::vector<KWP1281Block>& blocks);
	void sendACKBlockKeepAlive();
	inline virtual int getBaudRate() const override { return 9600; }
	// KWP1281 on edc15 stops answering at ~1135ms delay
	inline virtual std::chrono::milliseconds getTimeout() const override { return std::chrono::milliseconds(1250); }
private:
	virtual void onWakeUp(uint16_t version) override;
	uint8_t readByteACK();
	void sendByteACK(uint8_t byte);
	void sendACKBlock();
	void sendBlock(KWP1281Block& block);
	KWP1281Block readBlock();
	std::vector<KWP1281Block> readBlocks();
	uint8_t _count{ 0 };

};

