#pragma once

#include <cinttypes>
#include <vector>

class KWP1281Block

{
public:

    enum class BlockTitle : uint8_t {
        ACK = 0x09,
        NAK = 0x0A,
        ASCII = 0xF6
    };

    uint8_t counter;
    uint8_t title;
    std::vector<uint8_t> data;

    std::vector<uint8_t> serialize(bool addEndByte = false) const;
};