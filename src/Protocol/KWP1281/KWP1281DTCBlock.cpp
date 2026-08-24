#include "KWP1281DTCBlock.h"

#include <stdexcept>

std::vector<DTC> KWP1281DTCBlock::getDTCs()
{
	std::vector<DTC> dtcs;

	if (title != static_cast<uint8_t>(BlockTitleResp::DTC)) {
		throw std::runtime_error{"Trying to retrieve DTC on a non DTC block"};
	}
	if (data.empty()) return dtcs;

	if (data.size() % 3 != 0) {
		throw std::runtime_error{ "DTC block data is corrupted" };
	}

	size_t dtcN{ data.size() / 3 };

	dtcs.reserve(dtcN);

	for (size_t i{ 0 }; i < dtcN; ++i) {
		size_t base = 3 * i;
		dtcs.push_back(DTC{
			static_cast<uint16_t>(data[base] << 8 | data[base + 1]),
			data[base + 2]
		});
	}

	return dtcs;

}
