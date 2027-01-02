#include "Identifiers.h"

#include <cstdio>

std::string toHex(uint32_t value, int digits)
{
    char hex[16];
    std::snprintf(
        hex, sizeof(hex),
        "0x%0*X", digits, static_cast<unsigned>(value)
    );

    return hex;
}

std::string makeChannelId(uint16_t ramAddr)
{
    // An empty channel disables the live pointer on this axis
    if (ramAddr == 0) {
        return "";
    }

    return "ram_" + toHex(ramAddr, 4);
}
