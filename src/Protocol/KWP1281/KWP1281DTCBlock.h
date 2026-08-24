#pragma once

#include "Protocol/KWP1281/KWP1281Block.h"
#include "EDC15/DTC.h"

#include <vector>

class KWP1281DTCBlock : public KWP1281Block {

	public:
		std::vector<DTC> getDTCs();

};