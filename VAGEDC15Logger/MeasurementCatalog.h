#pragma once

#include <string>
#include <cstdint>
#include <vector>
#include <map>
#include <filesystem>

struct Measurement {
    uint16_t ramVariable;                    // 0x000C
    uint16_t number;                    // 0x000C
    std::string boschName;              // "dzmNmit"
    std::string conversion;             // "xcdCARBN"
    std::string description;            // "Drehzahl"
    std::vector<std::string> aliases;   // {"RPM", "regime", "n"}
};


class MeasurementCatalog
{

public:
    MeasurementCatalog(const std::filesystem::path& path);
    void assocRamVToMsgNumber(std::map<uint16_t, uint16_t> const& association);
    std::map<uint16_t, uint16_t> readAssocRamVToMsgNumberFromFile(const std::filesystem::path& path);
    const Measurement& getFromName(std::string const& name) const;
private:
    std::vector<Measurement> _items;
    std::map<std::string, size_t> _byName;
    void loadCatalog(const std::filesystem::path& path);
	

};

