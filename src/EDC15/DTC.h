#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct DTC {
	uint16_t code;
	uint8_t status;
	bool intermittent() const {
		return status & 0x80;
	}
	uint8_t statusVal() const {
		return status & 0x7F;
	}
};

std::string DTCListToString(const std::vector<DTC>& dtcs);