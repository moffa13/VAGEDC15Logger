#pragma once
#include "IKWP.h"
#include "KWP1281Block.h"

#include <cstddef>
#include <cinttypes>

#define INIT_5_BAUD_WAKEUP_SYNC_BYTE 0x55

class KWP1281 : public IKWP
{
public:
	KWP1281(std::shared_ptr<ITransport> transport)
		: IKWP(transport)
	{}
	bool wakeUp(int controllerAddress) override;
	void sendBlock(KWP1281Block& block);
	KWP1281Block readBlock();
protected:
	
private:



	// Hérité via IKWP
	

	void sendComplement(uint8_t byte);

	void writeByte(uint8_t byte);
	
	uint8_t readByteACK();

	void sendByteACK(uint8_t byte);

	void readACK(uint8_t byte);

};

