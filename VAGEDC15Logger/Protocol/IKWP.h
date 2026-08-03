#pragma once

#include "../Transport/ITransport.h"

#include <cinttypes>
#include <memory>


class IKWP {
public:
	IKWP(std::unique_ptr<ITransport> transport);
	void writeByte(uint8_t byte);
	void readByte();
	void init5baud(uint8_t byte, bool parityEven = false);

private:
		std::unique_ptr<ITransport> _transport;
};