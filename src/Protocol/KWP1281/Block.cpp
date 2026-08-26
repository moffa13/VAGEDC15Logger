#include "Block.h"

#include <stdexcept>

namespace kwp1281 {

    std::vector<uint8_t> Block::serialize(bool addEndByte) const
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

        if (addEndByte)
            blockData.push_back(0x03);

        return blockData;
    }

    Block Block::makeACKBlock()
    {
        Block ackBlock{};
        ackBlock.title = static_cast<uint8_t>(Block::BlockTitleCommon::ACK);
        return ackBlock;
    }

    Block Block::makeDTCRequestBlock()
    {
        Block ackBlock{};
        ackBlock.title = static_cast<uint8_t>(Block::BlockTitleReq::DTC);
        return ackBlock;
    }

    Block Block::makeDTCClearBlock()
    {
        Block ackBlock{};
        ackBlock.title = static_cast<uint8_t>(Block::BlockTitleReq::CLEAR_DTC);
        return ackBlock;
    }

    Block Block::makeECUIDBlock()
    {
        Block ackBlock{};
        ackBlock.title = static_cast<uint8_t>(Block::BlockTitleReq::ECU_ID);
        return ackBlock;
    }

    Block Block::makeEndOfCommunicationBlock()
    {
        Block ackBlock{};
        ackBlock.title = static_cast<uint8_t>(Block::BlockTitleReq::END_OF_COMMUNICATION);
        return ackBlock;
    }
}