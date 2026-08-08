#pragma once

#include "../Transport/ITransport.h"
#include "KWP1281/KWP1281.h"
#include "KWP2000/KWP2000.h"

#include <memory>
#include <string>

class ECUSession
{

public:
	ECUSession(int controllerAddress, std::unique_ptr<KWP1281> kwp1281, std::unique_ptr<KWP2000> kwp2000);
	ECUSession(int controllerAddress, std::shared_ptr<ITransport> transport);
	std::string connectKWP1281();
	void connectKWP2000();

	KWP1281& kwp1281();
	KWP2000& kwp2000();

private:
	std::unique_ptr<KWP1281> _kwp1281;
	std::unique_ptr<KWP2000> _kwp2000;
	int _controllerAddress;

};

