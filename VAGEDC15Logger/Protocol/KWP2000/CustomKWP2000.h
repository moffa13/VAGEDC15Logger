#pragma once
#include "KWP2000.h"

#include <string>
#include <vector>


class CustomKWP2000 : public KWP2000
{

	using KWP2000::KWP2000;
public:
	void prepareLogVariables(const std::vector<uint16_t>& addresses);
	std::vector<uint16_t> customLogRead();
private:
	void customLogRamSetVars(const std::vector<uint16_t>& addresses);
	void findFreeRam(uint32_t startAddr, uint32_t stopAddr, uint32_t nContiguousBytes);

};

