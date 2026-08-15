#include "EDC15File.h"
#include "EDC15File.h"
#include "EDC15File.h"
#include "EDC15File.h"
#include "EDC15File.h"
#include <fstream>
#include <cstdint>
#include <vector>
#include <optional>
#include <string_view>
#include <map>
#include <span>

EDC15File::EDC15File(std::filesystem::path const& path) : _flash(readFile(path))
{
    _sizeAsWord = _flash.size() / 2;
}

std::vector<PatternByte> EDC15File::parsePattern(std::string_view pattern)
{
    std::vector<PatternByte> out;

    for (size_t i = 0; i < pattern.size(); ) {
        if (pattern[i] == ' ') { ++i; continue; }

        if (i + 1 >= pattern.size()) {
            throw std::invalid_argument{ "Pattern has an odd number of hex digits" };
        }

        const std::string_view pair = pattern.substr(i, 2);

        if (pair == "XX" || pair == "xx" || pair == "??") {
            out.push_back({ 0, true });
        }
        else {
            uint8_t value{};
            const auto [ptr, err] = std::from_chars(
                pair.data(), pair.data() + 2, value, 16);
            if (err != std::errc{} || ptr != pair.data() + 2) {
                throw std::invalid_argument{ std::format("Invalid hex pair '{}'", pair) };
            }
            out.push_back({ value, false });
        }
        i += 2;
    }

    return out;
}

std::vector<size_t> EDC15File::findPatterns(std::string_view pattern, size_t from,
    std::optional<size_t> to,
    SearchDirection dir) const
{
    std::vector<size_t> positions;
    size_t startOffset{ from };

    while (startOffset < _flash.size()) {
        auto pos = findPattern(pattern, startOffset, to, dir);
        if (pos) {
            positions.push_back(*pos);
            if (dir == SearchDirection::Forward) {
                startOffset = (*pos) + 1;
            }
            else {
                startOffset = (*pos);
            }
        }
        else {
            break;
        }
    }

    return positions;
}

/// <summary>
/// Find a pattern from a position in byte and to an optional position.
/// The resulting pattern positions are within the from<->to bounds.
/// </summary>
/// <param name="pattern"></param>
/// <param name="from"></param>
/// <param name="to"></param>
/// <param name="dir"></param>
/// <returns></returns>
std::optional<size_t> EDC15File::findPattern(std::string_view pattern, size_t from,
    std::optional<size_t> to,
    SearchDirection dir) const
{
    const auto pat = parsePattern(pattern);
    const size_t n = _flash.size();


    if (pat.empty()) {
        throw std::invalid_argument{ "Pattern is empty" };
    }
    else if (pat.size() > n) {
        throw std::invalid_argument{ "Pattern is greater than data" };
    }
    else if (from >= n) {
        throw std::invalid_argument{ "<From> has invalid value" };
    }
    else if (to && to >= n) {
        throw std::invalid_argument{ "<To> has invalid value" };
    }

    

    const auto match = [&](size_t pos) {
        for (size_t k = 0; k < pat.size(); ++k)
            if (!pat[k].wildcard && _flash[pos + k] != pat[k].value)
                return false;
        return true;
    };

    if (dir == SearchDirection::Forward) {
        const size_t last = n - pat.size();
        if (from > last) return std::nullopt;
        const size_t stop = std::min(to.value_or(last), last);
        if (from > stop)
            throw std::invalid_argument{ "findPattern: from > bound (forward)" };
        for (size_t pos = from; pos <= stop; ++pos)
            if (match(pos)) return pos;
    }
    else {
        if (from < pat.size()) return std::nullopt;
        const size_t start = from - pat.size();
        const size_t stop = to.value_or(0);
        if (stop > start)
            throw std::invalid_argument{ "findPattern: bound > from (backward)" };
        for (size_t pos = start + 1; pos-- > stop; )
            if (match(pos)) return pos;
    }

    return std::nullopt;
}

bool EDC15File::isEmptyBlock(size_t addr, size_t len, uint8_t emptyChar) {
    auto block = getBlock(addr, len);
    for (size_t i{ 0 }; i < len; ++i) {
        if (block[i] != emptyChar)
            return false;
    }
    return true;
}

std::span<const uint8_t> EDC15File::getBlock(size_t addr, size_t len) {
    return std::span{ _flash }.subspan(addr, len);
}


std::vector<uint8_t> EDC15File::readFile(const std::filesystem::path& path)
{
    std::ifstream file{ path, std::ios::binary | std::ios::ate };
    if (!file) {
        throw std::runtime_error{ std::format("Cannot open {}", path.string()) };
    }

    const auto size = file.tellg();
    file.seekg(0);

    std::vector<uint8_t> data(static_cast<size_t>(size));
    file.read(reinterpret_cast<char*>(data.data()), size);

    return data;
}

void EDC15File::writeFile(const std::filesystem::path& path, const std::vector<uint8_t>& content)
{
    std::ofstream file{ path, std::ios::binary | std::ios::out | std::ios::trunc };
    if (!file) {
        throw std::runtime_error{ std::format("Cannot open {} for writing", path.string()) };
    }

    file.write(reinterpret_cast<const char*>(content.data()), content.size());
}

uint16_t EDC15File::readWord(size_t pos) const {

    if (pos > _flash.size() / 2) {
        throw std::invalid_argument{std::format("Trying to access out of range address 0x{:05X} from file ", pos)};
    }

    size_t posBase = pos * 2;

    return (static_cast<uint16_t>(_flash[posBase + 1]) << 8) | _flash[posBase];
  
}

// Find the most important map that maps VAG message number to ram address
std::map<uint16_t, uint16_t> EDC15File::getMessageToRamAddrFromMap() {
    std::map<uint16_t, uint16_t> messageLink;
    size_t startOffset{ 0 };


        auto potentialPositions = findPatterns("XX XX 04 00 05 00 0B 00 0C", startOffset);

        for (auto pos : potentialPositions) {

            // Map size is a word so should be on an even address
            if (pos % 2 != 0) { startOffset = pos + 1; continue; }

            const size_t posWord = pos / 2;
            size_t mapSize = readWord(posWord);

            if (mapSize < 512 && _sizeAsWord >= posWord + 1 + mapSize * 2) {
                for (size_t i{ posWord + 1 }; i < posWord + mapSize + 1; ++i) {
                    messageLink[readWord(i)] = readWord(i + mapSize);
                }
                return messageLink;
            }
            startOffset = pos + 1;
        }
        


    throw std::logic_error{"No candidate for VAG message number translation found"};
   
    
}

void EDC15File::writeVagMessagesToFile(const std::filesystem::path& path)
{
    std::ofstream file{ path, std::ios::out | std::ios::trunc };
    if (!file) {
        throw std::runtime_error{ std::format("Cannot open {}", path.string()) };
    }

    auto VAGMessagesToRamAddr = getMessageToRamAddrFromMap();

    for (const auto& [message, addr] : VAGMessagesToRamAddr) {
        file << std::format("{:04X} {:04X}\n", message, addr);
    }

}

void EDC15File::findKWP2000TimingsP() {
    auto movE404 = findPatterns("46 XX 2E 00 ED XX", 0);
    int t = 0xFF;
}

void EDC15File::patchFileSegmentJump(const std::filesystem::path& path, std::vector<uint8_t> patch, size_t patchAddress, std::vector<uint8_t> padding, size_t callingAddress) {
    if (patchAddress + patch.size() > _flash.size()) {
        throw std::runtime_error{ "The patch overflows the file" };
    }
    
    if (!isEmptyBlock(patchAddress, patch.size(), 0xC3)) {
        throw std::runtime_error{"The place to insert patch is not empty in the original file"};
    }

    // Copy the patch
    std::copy(patch.begin(), patch.end(), _flash.begin() + patchAddress);


    // The 4 msbits represent the segment
    // Flash is loaded at 0x80000 in ECU so +8
    int segment = static_cast<uint8_t>(patchAddress >> 16) + 8;

    std::vector<uint8_t> instruction{};
    instruction.push_back(0xFA); // jmps
    instruction.push_back(segment); // segment in ecu
    instruction.push_back(static_cast<uint8_t>(patchAddress));
    instruction.push_back(static_cast<uint8_t>(patchAddress >> 8));


    // Copy the jump instruction
    std::copy(instruction.begin(), instruction.end(), _flash.begin() + callingAddress);

    // Copy the padding after instruction
    std::copy(padding.begin(), padding.end(), _flash.begin() + callingAddress + instruction.size());


    writeFile(path, _flash);
}

void EDC15File::patchKWP2000CustomHandler(const std::filesystem::path& finalFile, const std::filesystem::path& handlerBin) {

    // nop nop
    std::vector<uint8_t> padding{ 0xCC, 0x00, 0xCC, 0x00 };

    size_t patchAddress{0xC420};
    size_t callingAddress{0x346CA};

    auto patch = readFile(handlerBin);

    // The patch starts a patchAddress in the handlerBin file
    patch.assign(patch.begin() + patchAddress, patch.end());

    patchFileSegmentJump(finalFile, patch, patchAddress, padding, callingAddress);
}

void EDC15File::writeCustomLoggerToFile()
{
    
    // Yet to be implemented

}

void EDC15File::writeTofile(uint32_t startAddr, std::vector<uint8_t> contents)
{

    // yet to be implemented

}
