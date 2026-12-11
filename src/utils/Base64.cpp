#include "utils/Base64.hpp"

#include <cstdint>

namespace HyprLarp::Utils {

std::string encodeBase64(std::string_view input) {
    constexpr char ALPHABET[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string output;
    std::uint32_t bits = 0;
    int available = 0;

    for (const unsigned char byte : input) {
        bits = (bits << 8) | byte;
        available += 8;
        while (available >= 6) {
            available -= 6;
            output.push_back(ALPHABET[(bits >> available) & 0x3F]);
        }
    }
    if (available > 0)
        output.push_back(ALPHABET[(bits << (6 - available)) & 0x3F]);
    while (output.size() % 4 != 0)
        output.push_back('=');
    return output;
}

} // namespace HyprLarp::Utils
