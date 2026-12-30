// The two hashes the game names things with.
#pragma once
#include <cstdint>
#include <string_view>

namespace sv {

// 32-bit joaat of the lower-case name: weapons, animation dictionaries and clips, weather, scenarios, parts.
constexpr uint32_t joaat(std::string_view s) {
    uint32_t h = 0;
    for (char c : s) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
        h += static_cast<uint8_t>(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

// 64-bit model key: the low half of MurmurHash3 x64_128 (seed 0) of the lower-case name.
uint64_t modelKey(std::string_view name);

}  // namespace sv
