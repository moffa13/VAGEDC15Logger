#pragma once

#include "Transport/ITransport.h"

#include <algorithm>
#include <chrono>
#include <array>
#include <cstdint>

struct DummyECUConfig {
	unsigned P3min{ 55 };
	unsigned P4min{ 5 };
	unsigned kwp1281Timeout = 1000;
	unsigned kwp2000Timeout = 5000;
	unsigned kwp1281Tokwp2000MinTimeout = 100;
	unsigned kwp1281Tokwp2000MaxTimeout = 2000;
};

DummyECUConfig basicConfig{};

class DummyECU : public ITransport{
	DummyECU(DummyECUConfig conf) : _conf(std::move(conf)) {}
	// Hérité via ITransport
	bool open() override;
	uint32_t read(uint8_t* data, size_t len) override;
	uint32_t write(const uint8_t* data, size_t len) override;
	void emptyRXBuffer() override;
	void emptyTXBuffer() override;
	void setBreak(bool on) override;
	void setBaudRate(int baudRate) override;
	void setParity(Parity parity) override;
private:
	void updateConnectionStatus();
	void insertkwp2000Message(uint8_t v);
	bool isKWP2000InterByte();
	bool isKWP2000InterMessage();
	DummyECUConfig _conf;
	bool _isInKWP1281{ false };
	bool _isInKWP2000{ false };
	std::chrono::steady_clock::time_point _lastReceivedMessage;
	static constexpr size_t maxMessageContainerSize{ 256 };
	std::array<uint8_t, maxMessageContainerSize> _kwp2000Message;
	size_t _kwp2000MessageI{ 0 };
};