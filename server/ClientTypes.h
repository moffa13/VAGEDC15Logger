#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

// JSON types exchanged with the web client, the field names are part of the protocol

struct MapInfoClient {
    std::string id;
    std::string name;
    std::string category;
    std::string description;
    uint32_t address;
    int rows;
    int cols;
    std::string dataType;
    double factor;
    double offset;
    std::string unit;
    int decimals;
    uint16_t xRamAddr;
    uint16_t yRamAddr;
};

struct MapAxis {
    std::string name;
    std::string unit;
    std::vector<int16_t> values;
    std::string channel;
};

struct MapData {
    std::string id;
    MapAxis x;
    MapAxis y;
    std::vector<std::vector<int16_t>> raw;
    std::vector<std::vector<int16_t>> original;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    MapAxis,
    name, unit, values, channel
);

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    MapData,
    id, x, y, raw, original
);

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    MapInfoClient,
    id, name, category, description, address, rows, cols,
    dataType, factor, offset, unit, decimals, xRamAddr, yRamAddr
);
