#pragma once

#include "../Transport/ITransport.h"
#include "KWP1281/KWP1281.h"
#include "KWP2000/KWP2000.h"

#include <memory>
#include <string>

class ECUSession
{

public:
	ECUSession(int controllerAddress, std::shared_ptr<ITransport> transport);
	std::string connectKWP1281();
	void connectKWP2000();

	KWP1281& kwp1281();
	KWP2000& kwp2000();

private:
	KWP1281 _kwp1281;
	KWP2000 _kwp2000;
	int _controllerAddress;
	std::shared_ptr<ITransport> _transport;

};

