#pragma once

#include "KWP2000.h"
#include "../../MeasurementCatalog.h"

#include <vector>
#include <string>


class CustomKWP2000 : public KWP2000
{

	using KWP2000::KWP2000;
public:
	void prepareLogVariables(std::vector<std::string> const& vec, const MeasurementCatalog& catalog);
	std::vector<uint16_t> customLogRead();
private:
	void customLogRamSetVars(const std::vector<uint16_t>& addresses);
	void findFreeRam(uint32_t startAddr, uint32_t stopAddr, uint32_t nContiguousBytes);

};

