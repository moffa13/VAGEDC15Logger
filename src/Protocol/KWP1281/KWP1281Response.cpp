#include "KWP1281Response.h"
#include "EDC15/DTC.h"
#include "Protocol/KWP1281/KWP1281Block.h"

#include <vector>
#include <stdexcept>
#include <format>
#include <optional>
#include <string>


std::string KWP1281Response::asText() const
{
	checkTitle(KWP1281Block::BlockTitleResp::ASCII);
	return std::string{ _response.begin(), _response.end() };
}

std::vector<DTC> KWP1281Response::asDTCList() const
{

	checkTitle(KWP1281Block::BlockTitleResp::DTC);

	std::vector<DTC> dtcs;

	if (_response.empty()) return dtcs;

	if (_response.size() % 3 != 0) {
		throw std::runtime_error{ "DTC block data is corrupted" };
	}

	size_t dtcN{ _response.size() / 3 };

	dtcs.reserve(dtcN);

	for (size_t i{ 0 }; i < dtcN; ++i) {
		size_t base = 3 * i;
		dtcs.push_back(DTC{
			static_cast<uint16_t>(_response[base] << 8 | _response[base + 1]),
			_response[base + 2]
		});
	}

	return dtcs;
}

std::vector<uint8_t> KWP1281Response::concatenateMultipleBlocks(const std::vector<KWP1281Block>& blocks, std::optional<KWP1281Block::BlockTitleResp> expectedType)
{
	if (blocks.empty()) throw std::runtime_error{ "Block list is empty" };

	const uint8_t title = expectedType ? static_cast<uint8_t>(*expectedType) : blocks[0].title;

	std::vector<uint8_t> finalBlob;

	size_t total = 0;
	for (const auto& b : blocks) {
		total += b.data.size();
	}
	finalBlob.reserve(total);

	for (size_t i = 0; i < blocks.size(); ++i) {
		if (blocks[i].title != title) {
			throw std::logic_error{ std::format("Block #{}: expected title 0x{:02X}, got 0x{:02X}", i, title, blocks[i].title) };
		}
		finalBlob.insert(finalBlob.end(), blocks[i].data.begin(), blocks[i].data.end());
	}

	return finalBlob;
}

void KWP1281Response::checkTitle(KWP1281Block::BlockTitleResp respType) const
{

	if (_title != static_cast<uint8_t>(respType)) {
		throw std::runtime_error{std::format("Trying to read data as type {:02X} but data is of type {:02X}", static_cast<uint8_t>(respType), _title)};
	}

}
