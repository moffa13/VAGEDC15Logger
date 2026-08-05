#include "ECUSession.h"

ECUSession::ECUSession(int controllerAddress, std::shared_ptr<ITransport> transport) : _kwp1281(transport), _kwp2000(transport), _controllerAddress(controllerAddress)
{



}

std::string ECUSession::connectKWP1281()
{
	return _kwp1281.connect(_controllerAddress);
}

void ECUSession::connectKWP2000()
{



}

KWP1281& ECUSession::kwp1281()
{
	return _kwp1281;
}

KWP2000& ECUSession::kwp2000()
{
	return _kwp2000;
}
