#pragma once

#include <cstdint>
#include <filesystem>
#include <format>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Conversion {
    double factor{ 1.0 };
    double offset{ 0.0 };
    int8_t decimals = 2;
    std::string unit = "(raw)";
};

struct Measurement {
    std::optional<uint16_t> ramVariable;         // 0xF94A 
    std::unordered_set<uint16_t> numbers;        // {0x000C, 0x00...}
    std::string boschName;                       // "dzmNmit"
    std::unordered_set<std::string> conversions; // {"xcdCARBN", ...}
    std::string description;                    // "Drehzahl"
    std::vector<std::string> aliases;           // {"RPM", "regime", "n"}
    std::unordered_map<uint16_t, std::string> conversionTable;
    bool useFactorOffset{ true };
    bool isSigned{ false };
    Conversion conversionInfo;
    std::string toPhysical(uint16_t raw) const {
        if (useFactorOffset) {
            int rawInt = isSigned ? static_cast<int16_t>(raw) : raw;
            return std::format("{:.{}f}", rawInt * conversionInfo.factor + conversionInfo.offset, conversionInfo.decimals);
        }
        else {
            auto it = conversionTable.find(raw);
            if (it == conversionTable.end()) {
                return std::format("Bit: Unknown val ({})", raw);
            }
            else {
                return it->second;
            }
            
        }
            
    }
};


class MeasurementCatalog
{

public:
    MeasurementCatalog(const std::filesystem::path& path);
    MeasurementCatalog(std::istream& stream);
    void loadCatalog(std::istream& stream);
    void associateECUSpecificBranching(std::map<uint16_t, uint16_t> const& association);
    std::string rawToPhysicalValue(uint16_t value, const Measurement* measurement) const;
    std::vector<std::string> rawToPhysicalValues(const std::vector<uint16_t>& values, const std::vector<const Measurement*>& measurements) const;
    std::vector<std::string> rawToPhysicalValuesNoUnit(const std::vector<uint16_t>& values, const std::vector<const Measurement*>& measurements) const;
    const std::vector<Measurement>& getCatalog() const;
    const Measurement& getFromName(const std::string_view name) const;
private:
    void setConversionInfos(Measurement& measurement);
    std::vector<Measurement> _items;
    std::map<std::string, size_t> _byName;
};

