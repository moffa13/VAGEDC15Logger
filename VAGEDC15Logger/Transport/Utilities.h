#pragma once
#include <cinttypes>
#include <string>

class Utilities
{
public:
	static uint8_t matchParity(uint8_t byte, bool makeEven);

	static void debugByte(std::string name, uint8_t byte);

};

