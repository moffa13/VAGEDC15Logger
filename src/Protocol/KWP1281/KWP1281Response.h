#pragma once

#include "Protocol/KWP1281/KWP1281Block.h"
#include "EDC15/DTC.h"

#include <optional>
#include <cstdint>
#include <vector>
#include <string>
#include <stdexcept>

class KWP1281Response {
public:
	KWP1281Response(const std::vector<KWP1281Block>& blocks, 
		std::optional<KWP1281Block::BlockTitleResp> expectedType = std::nullopt
	) : 
		_title(blocks.empty() ? 0: blocks[0].title),
		_response(concatenateMultipleBlocks(blocks, expectedType))
		
	
	{
		if (blocks.empty()) throw std::runtime_error{"No blocks provided"};
	}

	std::string asText() const;
	std::vector<DTC> asDTCList() const;
private:
	static std::vector<uint8_t> concatenateMultipleBlocks(const std::vector<KWP1281Block>& blocks, std::optional<KWP1281Block::BlockTitleResp> expectedType = std::nullopt);
	void checkTitle(KWP1281Block::BlockTitleResp respType) const;
	uint8_t _title;
	std::vector<uint8_t> _response;

};