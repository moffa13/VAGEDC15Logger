#include "Message.h"

#include <stdexcept>
#include <string>
#include <format>

namespace kwp2000 {
    std::vector<uint8_t> Message::serialize() const
    {
        const size_t len = 1 + data.size();
        if (len > 63) {
            throw std::runtime_error{ "Long format (len > 63) not implemented" };
        }

        std::vector<uint8_t> blockData;
        blockData.reserve(4 + data.size() + 1);

        blockData.push_back(static_cast<uint8_t>(0x80 | len));
        blockData.push_back(target);
        blockData.push_back(source);
        blockData.push_back(sid);
        blockData.insert(blockData.end(), data.begin(), data.end());
        blockData.push_back(checksum(blockData));

        return blockData;
    }

    uint8_t Message::checksum(const std::vector<uint8_t>& bytes) {
        uint8_t sum{ 0 };
        for (auto b : bytes) sum += b;
        return sum;
    }

    uint8_t Message::subCommand() const
    {
        if (data.size() == 0) {
            throw std::runtime_error{ "Data is empty, hence no sub command" };
        }
        return data[0];
    }

    std::string Message::toString() const
    {
        std::string out = std::format(
            "[fmt {:02X} | {:02X} -> {:02X} | SID {:02X}",
            format, source, target, sid);

        if (!data.empty()) {
            out += " |";
            for (auto b : data) {
                out += std::format(" {:02X}", b);
            }
        }

        return out + "]";
    }

}

