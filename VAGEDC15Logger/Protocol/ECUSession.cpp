#include "ECUSession.h"

#include "../Clock.h"

ECUSession::ECUSession(int controllerAddress, std::shared_ptr<ITransport> transport) : 
	_kwp1281(transport), _kwp2000(transport), _controllerAddress(controllerAddress), _transport(transport)
{



}

std::string ECUSession::connectKWP1281()
{
	

	//TODO: check if kwp2000 is connected and properly disconnect if so
	Clock::wait(5000);

	_transport->setBaudRate(_kwp1281.getBaudRate());
	return _kwp1281.connect(_controllerAddress);
}

void ECUSession::connectKWP2000()
{

	if (
		!_kwp1281.isConnected() ||
		std::chrono::steady_clock::now() - _kwp1281.getLastActivity() > std::chrono::milliseconds(1000)
	)
	{
		connectKWP1281();
	}

	_kwp1281.disconnect();

	Clock::wait(1000);

	_transport->setBaudRate(_kwp2000.getBaudRate());

	_kwp2000.wakeUp(_controllerAddress);


}

KWP1281& ECUSession::kwp1281()
{
	return _kwp1281;
}

KWP2000& ECUSession::kwp2000()
{
	return _kwp2000;
}
