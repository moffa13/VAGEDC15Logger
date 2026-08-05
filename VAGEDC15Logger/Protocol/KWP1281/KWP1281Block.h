#pragma once

#include <cinttypes>
#include <vector>

class KWP1281Block

{
public:

    enum class BlockTitle : uint8_t {
        ECU_ID = 0x00,
        END_OF_COMMUNICATION = 0x06,
        ACK = 0x09,
        NAK = 0x0A,
        ASCII = 0xF6
    };

    uint8_t counter = -1;
    uint8_t title = -1;
    std::vector<uint8_t> data;

    std::vector<uint8_t> serialize(bool addEndByte = false) const;
};