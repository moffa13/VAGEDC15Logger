#include "Utilities.h"

#include <iostream>
#include <string>
#include <format>

/*assert(Utilities::matchParity(0b01110000, true) == 0b11110000);
assert(Utilities::matchParity(0b01110000, false) == 0b01110000);
assert(Utilities::matchParity(0b01110001, true) == 0b01110001);
assert(Utilities::matchParity(0b01110001, false) == 0b11110001);*/
uint8_t Protocol::Utilities::matchParity(uint8_t byte, bool even)
{
    byte = byte & 0x7F;
    bool isOdd = false;
    for (int i{ 0 }; i < 7; ++i) {
        isOdd ^= (byte >> i & 1);
    }

    if (isOdd == even) {
        return byte | 0x80;
    }

    return byte;
}


