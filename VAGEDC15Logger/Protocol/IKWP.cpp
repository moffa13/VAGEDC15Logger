#include "IKWP.h"
#include "../Clock.h"
#include "ftdi/ftd2xx.h"
#include "../Transport/Utilities.h"

#include <iostream>

IKWP::IKWP(std::shared_ptr<ITransport> transport) : _transport(std::move(transport))
{

}

void IKWP::writeByte(uint8_t byte)
{

	_transport->write(&byte, 1);
	
}

void IKWP::init5baud(uint8_t byte, bool parityEven)
{

	byte = Utilities::matchParity(byte, parityEven);

	_transport->setBreak(true);
	Clock::wait(200);

	for (int i{ 0 }; i < 8; ++i) {
		_transport->setBreak(!static_cast<bool>((byte >> i) & 1));
		Clock::wait(200);
	}

	_transport->setBreak(false);

	Clock::wait(200);

}
