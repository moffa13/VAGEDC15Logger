#include "DummyECU.h"

bool DummyECU::open()
{
	return false;
}

uint32_t DummyECU::read(uint8_t* data, size_t len)
{
	return 0;
}

uint32_t DummyECU::write(const uint8_t* data, size_t len)
{

	updateConnectionStatus();

	_lastReceivedMessage = std::chrono::steady_clock::now();

	if (len == 0) return 0;

	if (_isInKWP1281) {

	}
	else if (_isInKWP2000) {
		if (isKWP2000InterByte()) {
			// P4 min not respected, drop
			return 0;
		}
		else if (isKWP2000InterMessage()) { // More than P4min but less than P3min
			insertkwp2000Message(data[0]);
		}
		else {
			// Process the message
		}
	}
	else {
		_kwp2000MessageI = 0;
	}


	return 0;
}

void DummyECU::emptyRXBuffer()
{

}

void DummyECU::emptyTXBuffer()
{

}

void DummyECU::setBreak(bool on)
{

	updateConnectionStatus();

	if (!_isInKWP1281 && !_isInKWP2000) {
		// 5bit bang
	}
	else if (_isInKWP1281) {

	}
	else if (_isInKWP2000) {

	}
	else {
		// ???
	}
}

void DummyECU::setBaudRate(int baudRate)
{

}

void DummyECU::setParity(Parity parity)
{

}

void DummyECU::updateConnectionStatus()
{

	if (_isInKWP1281 && _lastReceivedMessage + std::chrono::milliseconds(_conf.kwp1281Timeout) < std::chrono::steady_clock::now()) {
		_isInKWP1281 = false;
	}
	else if (_isInKWP2000 && _lastReceivedMessage + std::chrono::milliseconds(_conf.kwp2000Timeout) < std::chrono::steady_clock::now()) {
		// KWP2000 timed out
		_isInKWP2000 = false;
	}

}

void DummyECU::insertkwp2000Message(uint8_t v) {
	if (_kwp2000MessageI >= maxMessageContainerSize) throw std::runtime_error{ "kwp2000 message container overflow" };
	_kwp2000Message[_kwp2000MessageI++] = v;
}

bool DummyECU::isKWP2000InterByte() {
	if (_lastReceivedMessage + std::chrono::milliseconds(_conf.P4min) > std::chrono::steady_clock::now()) { // Inter byte time value not exceeded
		return true;
	}
	return false;
}

bool DummyECU::isKWP2000InterMessage() {
	if (_lastReceivedMessage + std::chrono::milliseconds(_conf.P3min) > std::chrono::steady_clock::now()) { // Inter message time value not exceeded
		return true;
	}
	return false;
}

