#pragma once
#include <cinttypes>
#include <string>

namespace Protocol {

	class Utilities
	{
	public:
		static uint8_t matchParity(uint8_t byte, bool makeEven);

	};

}



