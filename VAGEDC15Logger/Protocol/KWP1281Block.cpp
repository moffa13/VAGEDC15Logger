#include "KWP1281Block.h"

std::vector<uint8_t> KWP1281Block::serialize(bool addEndByte) const
{
    std::vector<uint8_t> blockData;

    // LEN COUNTER TYPE DATA 0x03

    blockData.push_back(data.size() + 3);
    blockData.push_back(counter);
    blockData.push_back(title);
    blockData.insert(blockData.end(), data.begin(), data.end());

    if(addEndByte)
        blockData.push_back(0x03);

    return blockData;
}
