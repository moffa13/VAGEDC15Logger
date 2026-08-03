#include "IKWP.h"

IKWP::IKWP(std::unique_ptr<ITransport> transport) : _transport(std::move(transport))
{

}

void IKWP::writeByte(uint8_t byte)
{

	_transport->write(&byte, 1);
	
}

void IKWP::init5baud()
{



}
