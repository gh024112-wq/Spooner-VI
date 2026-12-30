#include "core/hash.h"

#include <bit>
#include <string>

namespace sv {

uint64_t modelKey(std::string_view name) {
    std::string s(name);
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    const auto* d = reinterpret_cast<const uint8_t*>(s.data());
    const size_t len = s.size(), blocks = len / 16;
    constexpr uint64_t c1 = 0x87c37b91114253d5ull, c2 = 0x4cf5ad432745937full;
    uint64_t h1 = 0, h2 = 0;
    auto read = [](const uint8_t* p, size_t n) {
        uint64_t v = 0;
        for (size_t i = 0; i < n; i++) v |= static_cast<uint64_t>(p[i]) << (8 * i);
        return v;
    };
    for (size_t i = 0; i < blocks; i++) {
        uint64_t k1 = read(d + i * 16, 8), k2 = read(d + i * 16 + 8, 8);
        h1 ^= std::rotl(k1 * c1, 31) * c2;
        h1 = (std::rotl(h1, 27) + h2) * 5 + 0x52dce729;
        h2 ^= std::rotl(k2 * c2, 33) * c1;
        h2 = (std::rotl(h2, 31) + h1) * 5 + 0x38495ab5;
    }
    const uint8_t* tail = d + blocks * 16;
    const size_t rest = len & 15;
    if (rest > 8) h2 ^= std::rotl(read(tail + 8, rest - 8) * c2, 33) * c1;
    if (rest > 0) h1 ^= std::rotl(read(tail, rest < 8 ? rest : 8) * c1, 31) * c2;
    h1 ^= len, h2 ^= len;
    h1 += h2, h2 += h1;
    auto mix = [](uint64_t k) {
        k ^= k >> 33, k *= 0xff51afd7ed558ccdull;
        k ^= k >> 33, k *= 0xc4ceb9fe1a85ec53ull;
        return k ^ (k >> 33);
    };
    h1 = mix(h1), h2 = mix(h2);
    return h1 + h2;
}

}  // namespace sv
