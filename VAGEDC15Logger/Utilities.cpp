#include <vector>
#include <string_view>
#include <cctype>
#include <string>

namespace Utilities
{


    std::string normalize(std::string_view s)
    {
        std::string out;
        out.reserve(s.size());
        for (char c : s) {
            if (c == '_' || c == ' ') continue;
            out.push_back(static_cast<char>(
                std::tolower(static_cast<unsigned char>(c))));
        }
        return out;
    }
}