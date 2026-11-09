#pragma once
#include "Transport/ITransport.h"

#include <chrono>
#include <cstdint>
#include <memory>

#define INIT_5_BAUD_WAKEUP_SYNC_BYTE 0x55

class IKWP {
public:
	IKWP(std::shared_ptr<ITransport> transport);
	virtual ~IKWP() = default;
	void wakeUp(uint8_t controllerAddress);
	ITransport& getTransport();
	virtual int getBaudRate() const = 0;
	virtual void disconnect() = 0;
	virtual std::chrono::milliseconds getTimeout() const = 0;
	inline virtual bool isConnected() const final { return _connected; }
	inline virtual std::chrono::steady_clock::time_point getLastActivity() final { return _lastActivity; }
	bool isDisconnectedDueToInactivity();
protected:
	void writeByte(uint8_t byte, bool readEcho = true);
	uint8_t readByte();
	std::vector<uint8_t> readBytes(size_t n);
	void init5baud(uint8_t byte, bool parityEven = false);
	void readComplement(uint8_t byte);
	void sendComplement(uint8_t byte);
	virtual void onWakeUp(uint16_t version) = 0;
   	std::shared_ptr<ITransport> _transport;
	uint8_t _controllerAddress{ 1 };
	bool _parityEven{ false };
	bool _connected{ false };
private:
	virtual void updateLastActivity() final;
	std::chrono::steady_clock::time_point _lastActivity;
};
