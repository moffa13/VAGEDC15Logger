#pragma once

#include "../Transport/ITransport.h"

#include <cinttypes>
#include <memory>


class IKWP {
public:
	IKWP(std::shared_ptr<ITransport> transport);
	virtual bool wakeUp(int controllerAddress) = 0;
protected:
	void writeByte(uint8_t byte);
	void readByte();
	void init5baud(uint8_t byte, bool parityEven = false);
	std::shared_ptr<ITransport> _transport;
private:
};