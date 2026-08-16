#pragma once

#include "Transport/ITransport.h"
#include "KWP1281/KWP1281.h"
#include "KWP2000/KWP2000.h"

#include <memory>

class ECUSession
{

public:
	ECUSession(uint8_t controllerAddress, std::unique_ptr<KWP1281> kwp1281, std::unique_ptr<KWP2000> kwp2000);
	ECUSession(uint8_t controllerAddress, std::shared_ptr<ITransport> transport);
	void connectKWP1281();
	void connectKWP2000();

	KWP1281& kwp1281();
	KWP2000& kwp2000();

private:
	uint8_t _controllerAddress;
	std::unique_ptr<KWP1281> _kwp1281;
	std::unique_ptr<KWP2000> _kwp2000;
	

};

