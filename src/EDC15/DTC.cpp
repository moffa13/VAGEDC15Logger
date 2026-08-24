#include "DTC.h"

#include <format>
#include <vector>

std::string DTCListToString(const std::vector<DTC>& dtcs) {
	std::string dtcsStr{};
	int i{ 1 };
	for (const auto& dtc : dtcs) {
		std::string type = dtc.intermittent() ? "intermittent" : "permanent";
		dtcsStr += std::format("DTC #{}: code {}, status {} {}\n", i, dtc.code, dtc.statusVal(), type);
		i++;
	}
	return dtcsStr;
}