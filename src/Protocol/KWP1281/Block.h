#pragma once

#include <cstdint>
#include <vector>
namespace kwp1281 {
    class Block

    {
    public:

        enum class BlockTitleReq : uint8_t {
            ECU_ID = 0x00,
            CLEAR_DTC = 0x05,
            END_OF_COMMUNICATION = 0x06,
            DTC = 0x07
        };

        enum class BlockTitleResp : uint8_t {
            NAK = 0x0A,
            ASCII = 0xF6,
            DTC = 0xFC
        };

        enum class BlockTitleCommon : uint8_t {
            ACK = 0x09
        };

        uint8_t counter = 0;
        uint8_t title = 0;
        std::vector<uint8_t> data;

        std::vector<uint8_t> serialize(bool addEndByte = false) const;

        static Block makeACKBlock();
        static Block makeDTCRequestBlock();
        static Block makeDTCClearBlock();
        static Block makeECUIDBlock();
        static Block makeEndOfCommunicationBlock();
    };
}