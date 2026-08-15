#include "KWP1281Block.h"

#include <stdexcept>

std::vector<uint8_t> KWP1281Block::serialize(bool addEndByte) const
{
    std::vector<uint8_t> blockData;

    const size_t len = 1 + data.size();
    if (len > 255 - 3) {
        throw std::runtime_error{ "Data size too big (> 252 bytes)" };
    }

    // LEN COUNTER TYPE DATA 0x03

    blockData.reserve(blockData.size() + 4);

    blockData.push_back(static_cast<uint8_t>(data.size() + 3));
    blockData.push_back(counter);
    blockData.push_back(title);
    blockData.insert(blockData.end(), data.begin(), data.end());

    if(addEndByte)
        blockData.push_back(0x03);

    return blockData;
}
