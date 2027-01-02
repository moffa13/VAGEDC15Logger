#include "MapService.h"
#include "Identifiers.h"

#include <filesystem>
#include <stdexcept>
#include <vagedc15/EDC15/EDC15File.h>

namespace {

    std::string makeMapId(const Map2D& map)
    {
        return toHex(map.address, 5);
    }

    MapInfoClient toMapInfo(const Map2D& map)
    {
        MapInfoClient info;
        info.id = makeMapId(map);
        info.name = "Map " + info.id;
        info.category = "Non identifiées";
        info.address = map.address;
        info.rows = map.YSize;
        info.cols = map.XSize;

        // Raw values until the map is identified
        info.dataType = "s16";
        info.factor = 1.0;
        info.offset = 0.0;
        info.unit = "";
        info.decimals = 0;

        info.xRamAddr = map.XRamAddr;
        info.yRamAddr = map.YRamAddr;

        return info;
    }

    std::vector<int16_t> readValues(const EDC15File& file, size_t pos, size_t count)
    {
        std::vector<int16_t> values;
        values.reserve(count);

        for (size_t i = 0; i < count; ++i) {
            values.push_back(static_cast<int16_t>(file.readWord(pos + i * 2)));
        }

        return values;
    }

    // Expected layout, in 16-bit words:
    // YID, YSize, Y values, XID, XSize, X values, data
    MapData readMap(const EDC15File& file, const Map2D& map)
    {
        const size_t yHeader = map.address;
        const size_t yValues = yHeader + 4;
        const size_t xHeader = yValues + map.YSize * 2;
        const size_t xValues = xHeader + 4;
        const size_t cells = xValues + map.XSize * 2;
        const size_t end = cells + static_cast<size_t>(map.YSize) * map.XSize * 2;

        if (end > file.data().size()) {
            throw std::runtime_error("Map out of file bounds: " + makeMapId(map));
        }

        // Make sure the address and the layout are the ones we expect
        const bool validHeader =
            file.readWord(yHeader) == map.YID &&
            file.readWord(yHeader + 2) == map.YSize &&
            file.readWord(xHeader) == map.XID &&
            file.readWord(xHeader + 2) == map.XSize;

        if (!validHeader) {
            throw std::runtime_error("Unexpected map header at " + makeMapId(map));
        }

        MapData data;
        data.id = makeMapId(map);
        data.x.name = "X " + toHex(map.XID, 4);
        data.x.values = readValues(file, xValues, map.XSize);
        data.x.channel = makeChannelId(map.XRamAddr);
        data.y.name = "Y " + toHex(map.YID, 4);
        data.y.values = readValues(file, yValues, map.YSize);
        data.y.channel = makeChannelId(map.YRamAddr);

        for (size_t row = 0; row < map.YSize; ++row) {
            const size_t rowPos = cells + row * map.XSize * 2;
            data.raw.push_back(readValues(file, rowPos, map.XSize));
        }

        data.original = data.raw;

        return data;
    }

    struct LoadedFile {
        EDC15File file;
        Map2DList list;

        explicit LoadedFile(const std::filesystem::path& path)
            : file(path)
            , list(file.findMaps())
        {
            file.addAxisRamAddresses(list);
        }
    };

    // Load and scan the binary only once, on first use
    const LoadedFile& loadedFile()
    {
        static const LoadedFile loaded{
            "M:\\Projects\\VAGEDC15Logger\\tests\\data\\binaries\\038906019NJ.bin"
        };

        return loaded;
    }
}

namespace MapService {

    std::vector<MapInfoClient> listMaps()
    {
        std::vector<MapInfoClient> infos;

        for (const Map2D& map : loadedFile().list.maps) {
            infos.push_back(toMapInfo(map));
        }

        return infos;
    }

    MapData getMap(const std::string& id)
    {
        const LoadedFile& loaded = loadedFile();

        for (const Map2D& map : loaded.list.maps) {
            if (makeMapId(map) == id) {
                return readMap(loaded.file, map);
            }
        }

        throw std::runtime_error("Unknown map: " + id);
    }

    std::string_view getPartNumber()
    {
        return loadedFile().file.getVAGPartnumber();
    }
}
