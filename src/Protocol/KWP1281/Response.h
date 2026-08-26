#pragma once

#include "Protocol/KWP1281/Block.h"
#include "EDC15/DTC.h"

#include <optional>
#include <cstdint>
#include <vector>
#include <string>
#include <stdexcept>
namespace kwp1281 {
	class Response {
	public:
		Response(const std::vector<kwp1281::Block>& blocks,
			std::optional<kwp1281::Block::BlockTitleResp> expectedType = std::nullopt
		) :
			_title(blocks.empty() ? 0 : blocks[0].title),
			_response(concatenateMultipleBlocks(blocks, expectedType))


		{
			if (blocks.empty()) throw std::runtime_error{ "No blocks provided" };
		}

		std::string asText() const;
		std::vector<DTC> asDTCList() const;
	private:
		static std::vector<uint8_t> concatenateMultipleBlocks(const std::vector<kwp1281::Block>& blocks, std::optional<kwp1281::Block::BlockTitleResp> expectedType = std::nullopt);
		void checkTitle(kwp1281::Block::BlockTitleResp respType) const;
		uint8_t _title;
		std::vector<uint8_t> _response;

	};
}