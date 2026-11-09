#include "ECUSession.h"
#include "Core/Clock.h"
#include <vagedc15/Logging/Logger.h>
#include <memory>

ECUSession::ECUSession(uint8_t controllerAddress, std::unique_ptr<kwp1281::Protocol> kwp1281, std::unique_ptr<kwp2000::Protocol> kwp2000) :
	_controllerAddress(controllerAddress), _kwp1281(std::move(kwp1281)), _kwp2000(std::move(kwp2000))
{

	if (!_kwp1281 || !_kwp2000)
		throw std::invalid_argument{ "ECUSession: null protocol" };

}

ECUSession::ECUSession(uint8_t controllerAddress, std::shared_ptr<ITransport> transport) :
	ECUSession(controllerAddress, std::make_unique<kwp1281::Protocol>(transport), std::make_unique<kwp2000::Protocol>(transport))
{

}

void ECUSession::connectKWP1281()
{

	if (_kwp1281->isConnected() && !_kwp1281->isDisconnectedDueToInactivity()) {
		Logger::debug("KWP1281 already connected, skipping");
		return;
	}
	else if (_kwp2000->isConnected() && _kwp2000->isDisconnectedDueToInactivity()) {
		Logger::debug("KWP2000 is connected but session has timed out");
	}
	else if (_kwp2000->isConnected()) {
		Logger::debug("KWP2000 is connected, disconnecting to access KWP1281 session");
		_kwp2000->disconnect();
	}
	
	Logger::debug("Connecting to KWP1281....");

	_kwp1281->getTransport().setBaudRate(_kwp1281->getBaudRate());
	auto ecuID = _kwp1281->connect(_controllerAddress);
	Logger::info("Connected to ECU : {}", ecuID);
}

void ECUSession::connectKWP2000()
{

	if (_kwp2000->isConnected() && !_kwp2000->isDisconnectedDueToInactivity()) {
		Logger::debug("KWP2000 already connected, skipping");
		return;
	}

	if (_kwp2000->getLastActivity() + _kwp2000->getTimeout() > std::chrono::steady_clock::now()) {
		Logger::debug("KWP2000 has recent activity, waiting for the ECU session to expire");
		Clock::wait(_kwp2000->getTimeout());
	}

	connectKWP1281();

	_kwp1281->disconnect();

	// Works between 110 and 2010
	Clock::wait(500);

	_kwp2000->getTransport().setBaudRate(_kwp2000->getBaudRate());

	Logger::debug("Connecting to KWP2000....");

	_kwp2000->wakeUp(_controllerAddress);


}

kwp1281::Protocol& ECUSession::kwp1281()
{
	return *_kwp1281;
}

kwp2000::Protocol& ECUSession::kwp2000()
{
	return *_kwp2000;
}
