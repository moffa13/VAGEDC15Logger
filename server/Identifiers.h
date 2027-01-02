#pragma once

#include <cstdint>
#include <string>

std::string toHex(uint32_t value, int digits);

// Name of a live value, used both in the map axes and in the live frames
std::string makeChannelId(uint16_t ramAddr);
