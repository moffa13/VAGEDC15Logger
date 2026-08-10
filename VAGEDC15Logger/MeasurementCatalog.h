#pragma once

#include <string>
#include <cstdint>
#include <vector>
#include <map>
#include <string>
#include <filesystem>

struct Conversion {
    double factor{ 1.0 };
    double offset{ 0.0 };
    int8_t decimals = 2;
    std::string unit;
};

struct Measurement {
    uint16_t ramVariable = 0x0000;        // 0xF94A 
    uint16_t number = 0x0000;            // 0x000C
    std::string boschName;              // "dzmNmit"
    std::vector<std::string> conversions;             // "xcdCARBN"
    std::string description;            // "Drehzahl"
    std::vector<std::string> aliases;   // {"RPM", "regime", "n"}
    Conversion conversionInfo;
    double toPhysical(uint16_t raw) const {
        return raw * conversionInfo.factor + conversionInfo.offset;
    }
};


class MeasurementCatalog
{

public:
    MeasurementCatalog(const std::filesystem::path& path);
    void assocRamVToMsgNumber(std::map<uint16_t, uint16_t> const& association);
    std::string rawToPhysicalValue(uint16_t value, const Measurement* measurement);
    std::string rawToPhysicalValues(const std::vector<uint16_t>& values, const std::vector<const Measurement*>& measurements);
    std::map<uint16_t, uint16_t> readAssocRamVToMsgNumberFromFile(const std::filesystem::path& path);
    const Measurement& getFromName(std::string const& name) const;
private:
    std::vector<Measurement> _items;
    std::map<std::string, size_t> _byName;
    void loadCatalog(const std::filesystem::path& path);
    void setConversionInfos(Measurement& measurement);
	

};

