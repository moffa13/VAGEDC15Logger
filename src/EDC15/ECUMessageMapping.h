#pragma once

#include <cstdint>
#include <filesystem>
#include <map>

namespace ECUMessageMapping {
    std::map<uint16_t, uint16_t> parse(std::istream& in);
    std::map<uint16_t, uint16_t> read(const std::filesystem::path& p);
}