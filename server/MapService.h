#pragma once

#include "ClientTypes.h"

#include <string>
#include <string_view>
#include <vector>

// Gives access to the maps found in the binary file
namespace MapService {

    std::vector<MapInfoClient> listMaps();
    MapData getMap(const std::string& id);

    // VAG part number written in the binary file
    std::string_view getPartNumber();
}
