#pragma once

#include "Block.h"
#include "EDC15/DTC.h"
#include "Protocol/IKWP.h"
#include <string>

namespace kwp1281 {
	class Protocol : public IKWP
	{
	public:
		Protocol(std::shared_ptr<ITransport> transport);
		virtual ~Protocol();
		std::string connect(uint8_t controllerAddress);
		std::string_view getStoredEcuID() const { return _ecuID; }
		virtual void disconnect() override;
		std::string requestECUID();
		std::vector<DTC> requestDTC();
		std::vector<DTC> clearDTC();
		void sendACKBlockKeepAlive();
		inline virtual int getBaudRate() const override { return 9600; }
		void sendBlock(Block& block);
		Block readBlock();
		std::vector<Block> readBlocks();
		// KWP1281 on edc15 stops answering at ~1135ms delay
		inline virtual std::chrono::milliseconds getTimeout() const override { return std::chrono::milliseconds(1250); }
	private:
		virtual void onWakeUp(uint16_t version) override;
		uint8_t readByteSendComplement();
		void sendByteReadComplement(uint8_t byte);
		void sendACKBlock();
		std::string _ecuID;
		uint8_t _count{ 0 };

	};
}



