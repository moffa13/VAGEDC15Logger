#pragma once

#include <cinttypes>
#include <vector>

class KWP1281Block
{
public:
    uint8_t counter;
    uint8_t title;
    std::vector<uint8_t> data;

    std::vector<uint8_t> serialize() const;
};