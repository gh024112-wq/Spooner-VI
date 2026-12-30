// Calls a script native through the host. natives.gen.h has the ones SPOONER-VI uses, by name.
#pragma once
#include <cstring>
#include <type_traits>

#include "host/igame.h"

namespace sv::native {

struct Name { uint64_t id; const char* name; };

// TRUE when the start-up check found that this game has no such native: the call is left out (host/compat.cpp).
bool left(uint64_t id);

template <typename T>
int cells(uint64_t* to, const T& v) {
    static_assert(std::is_trivially_copyable_v<T> && sizeof(T) <= 16, "an argument is one or two cells");
    constexpr int n = sizeof(T) <= 8 ? 1 : 2;
    std::memset(to, 0, sizeof(uint64_t) * n);
    std::memcpy(to, &v, sizeof(T));
    return n;
}

template <typename R, typename... A>
R call(uint64_t id, A... args) {
    uint64_t in[2 * sizeof...(A) + 1] = {}, result[2] = {};
    int n = 0;
    ((n += cells(in + n, args)), ...);
    if (!left(id)) host().native(id, in, n, result);
    if constexpr (!std::is_void_v<R>) {
        static_assert(sizeof(R) <= sizeof result);
        R out{};
        std::memcpy(&out, result, sizeof(R));
        return out;
    }
}

}  // namespace sv::native
