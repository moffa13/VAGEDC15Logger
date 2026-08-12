#pragma once
#include "KWP2000.h"
#include <vector>


class CustomKWP2000 : public KWP2000
{

	using KWP2000::KWP2000;
public:
	std::vector<uint16_t> customLogRead();
	void prepareLogVariables(const std::vector<uint16_t>& addresses);
private:
	void findFreeRam(uint32_t startAddr, uint32_t stopAddr, uint32_t nContiguousBytes);
	size_t _preparedCount{ 0 };
};

