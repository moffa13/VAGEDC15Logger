#pragma once

#include "KWP2000.h"

class CustomKWP2000 : public KWP2000
{

	using KWP2000::KWP2000;

public:
	void customLogRamSetVars(std::vector<uint16_t> addresses);
	std::vector<uint16_t> customLogRead();

};

