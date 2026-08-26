#include "Response.h"
#include "EDC15/DTC.h"
#include "Protocol/KWP1281/Block.h"

#include <vector>
#include <stdexcept>
#include <format>
#include <optional>
#include <string>

namespace kwp1281 {

	std::string Response::asText() const
	{
		checkTitle(Block::BlockTitleResp::ASCII);
		return std::string{ _response.begin(), _response.end() };
	}

	std::vector<DTC> Response::asDTCList() const
	{

		checkTitle(Block::BlockTitleResp::DTC);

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

	std::vector<uint8_t> Response::concatenateMultipleBlocks(const std::vector<Block>& blocks, std::optional<Block::BlockTitleResp> expectedType)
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

	void Response::checkTitle(Block::BlockTitleResp respType) const
	{

		if (_title != static_cast<uint8_t>(respType)) {
			throw std::runtime_error{ std::format("Trying to read data as type {:02X} but data is of type {:02X}", static_cast<uint8_t>(respType), _title) };
		}

	}
}