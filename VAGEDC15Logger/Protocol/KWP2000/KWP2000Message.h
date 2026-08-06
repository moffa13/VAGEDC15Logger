#pragma once

#include <cstdint>
#include <vector>
#include <string>

class KWP2000Message {
public:
    uint8_t format{};
    uint8_t target{};
    uint8_t source{};
    uint8_t sid{};
    std::vector<uint8_t> data;
    std::vector<uint8_t> serialize() const;
    static uint8_t checksum(const std::vector<uint8_t>& blockData);
    uint8_t subCommand() const;
    std::string toString() const;

};