#pragma once

#include "Transport/ITransport.h"
#include "KWP1281/Protocol.h"
#include "KWP2000/Protocol.h"

#include <memory>

class ECUSession
{

public:
	ECUSession(uint8_t controllerAddress, std::unique_ptr<kwp1281::Protocol> kwp1281, std::unique_ptr<kwp2000::Protocol> kwp2000);
	ECUSession(uint8_t controllerAddress, std::shared_ptr<ITransport> transport);
	void connectKWP1281();
	void connectKWP2000();

	kwp1281::Protocol& kwp1281();
	kwp2000::Protocol& kwp2000();

private:
	uint8_t _controllerAddress;
	std::unique_ptr<kwp1281::Protocol> _kwp1281;
	std::unique_ptr<kwp2000::Protocol> _kwp2000;
	

};

