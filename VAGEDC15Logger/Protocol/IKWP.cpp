#include "IKWP.h"
#include "../Clock.h"

#include <iostream>
#include "ftdi/ftd2xx.h"

IKWP::IKWP(std::unique_ptr<ITransport> transport) : _transport(std::move(transport))
{

}

void IKWP::writeByte(uint8_t byte)
{

	_transport->write(&byte, 1);
	
}

void IKWP::init5baud(uint8_t byte, bool parityEven)
{

	_transport->setBreak(true);
	Clock::wait(200);

	for (int i{ 0 }; i < 8; ++i) {
		_transport->setBreak(!static_cast<bool>((byte >> i) & 1));
		Clock::wait(200);
	}

	_transport->setBreak(false);

	Clock::wait(200);

	_transport->emptyRXBuffer();

	uint8_t b = 0xFF;

	size_t len = _transport->read(&b, 1);

	std::cout
		<< "read len: " << len
		<< " res: 0x"
		<< std::hex
		<< static_cast<int>(b)
		<< std::endl;


}
