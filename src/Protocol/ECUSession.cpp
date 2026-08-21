#include "ECUSession.h"

#include "Clock.h"
#include "Logging/Logger.h"

#include <memory>

ECUSession::ECUSession(uint8_t controllerAddress, std::unique_ptr<KWP1281> kwp1281, std::unique_ptr<KWP2000> kwp2000) :
	_controllerAddress(controllerAddress), _kwp1281(std::move(kwp1281)), _kwp2000(std::move(kwp2000))
{

	if (!_kwp1281 || !_kwp2000)
		throw std::invalid_argument{ "ECUSession: null protocol" };

}

ECUSession::ECUSession(uint8_t controllerAddress, std::shared_ptr<ITransport> transport) :
	ECUSession(controllerAddress, std::make_unique<KWP1281>(transport), std::make_unique<KWP2000>(transport))
{

}

void ECUSession::connectKWP1281()
{

	if (_kwp1281->isConnected()) {
		Logger::debug("KWP1281 already connected, skipping");
		return;
	}
	else if (kwp2000().isConnected() && kwp2000().isDisconnectedDueToInactivity()) {
		Logger::info("KWP2000 is connected but session has timed out");
	}
	else if (kwp2000().isConnected()) {
		Logger::info("KWP2000 is connected, disconnecting to access KWP1281 session");
		kwp2000().disconnect();
	}
	
	Logger::info("Connecting to KWP1281....");

	_kwp1281->getTransport().setBaudRate(_kwp1281->getBaudRate());
	auto ecuID = _kwp1281->connect(_controllerAddress);
	Logger::info("Connected to ECU : {}", ecuID);
}

void ECUSession::connectKWP2000()
{

	if (_kwp2000->isConnected()) {
		Logger::debug("KWP2000 already connected, skipping");
		return;
	}

	if (
		!_kwp1281->isConnected() ||
		_kwp1281->isDisconnectedDueToInactivity()
	)
	{
		if (_kwp1281->isConnected() && _kwp1281->isDisconnectedDueToInactivity()) {
			Logger::info("KWP1281 is connected but session has timed out");
		}
		else if (_kwp2000->getLastActivity() + _kwp2000->getTimeout() > std::chrono::steady_clock::now()) {
			Logger::info("KWP2000 has recent activity, waiting some time to get ECU ready");
			Clock::wait(_kwp2000->getTimeout());
		}
		connectKWP1281();
	}

	_kwp1281->disconnect();

	Clock::wait(1000);

	_kwp2000->getTransport().setBaudRate(_kwp2000->getBaudRate());

	Logger::info("Connecting to KWP2000....");

	_kwp2000->wakeUp(_controllerAddress);


}

KWP1281& ECUSession::kwp1281()
{
	return *_kwp1281;
}

KWP2000& ECUSession::kwp2000()
{
	return *_kwp2000;
}
