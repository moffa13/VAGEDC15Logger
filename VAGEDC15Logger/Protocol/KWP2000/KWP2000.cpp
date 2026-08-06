#include "KWP2000.h"
#include "../../Transport/Utilities.h"
#include "../../Logger.h"

#include <iostream>

void KWP2000::onWakeUp(uint16_t version)
{

	std::cout << version << std::endl;
	
	if (version < 2000) {
		throw std::runtime_error{ std::format(
			"Expected KWP >= 2000, ECU announced {}", version) };
	}

	readACK(Utilities::matchParity(_controllerAddress, _parityEven));


	Logger::log("Connected to KWP2000 !");

}

int KWP2000::getBaudRate()
{
	return 10400;
}
