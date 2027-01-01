#include "core/text.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace sv {

std::string format(const char* fmt, ...) {
    va_list a, b;
    va_start(a, fmt);
    va_copy(b, a);
    const int n = std::vsnprintf(nullptr, 0, fmt, a);
    va_end(a);
    std::string s(n > 0 ? static_cast<size_t>(n) : 0, '\0');
    if (n > 0) std::vsnprintf(s.data(), s.size() + 1, fmt, b);
    va_end(b);
    return s;
}

std::string lower(std::string_view s) {
    std::string r(s);
    for (char& c : r)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    return r;
}

std::string trim(std::string_view s) {
    const char* ws = " \t\r\n";
    const size_t a = s.find_first_not_of(ws);
    if (a == std::string_view::npos) return {};
    return std::string(s.substr(a, s.find_last_not_of(ws) - a + 1));
}

std::wstring widen(std::string_view s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::string narrow(std::wstring_view w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::vector<std::string> split(std::string_view s, char by) {
    std::vector<std::string> out;
    for (size_t at = 0;;) {
        const size_t end = s.find(by, at);
        out.emplace_back(s.substr(at, end == std::string_view::npos ? end : end - at));
        if (end == std::string_view::npos) return out;
        at = end + 1;
    }
}

std::string cutUtf8(std::string s, size_t max) {
    if (s.size() <= max) return s;
    while (max > 0 && (static_cast<uint8_t>(s[max]) & 0xC0) == 0x80) max--;
    s.resize(max);
    return s;
}

void popUtf8(std::string& s) {
    while (!s.empty()) {
        const bool more = (static_cast<uint8_t>(s.back()) & 0xC0) == 0x80;
        s.pop_back();
        if (!more) return;
    }
}

std::string prettyName(std::string_view id) {
    std::string r(id);
    std::replace(r.begin(), r.end(), '_', ' ');
    if (!r.empty() && r[0] >= 'a' && r[0] <= 'z') r[0] = static_cast<char>(r[0] - 32);
    return r;
}

std::string fold(std::string_view text) {
    std::string t(text);
    for (char& c : t) c = c == '_' ? ' ' : c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c;
    return t;
}

Matcher::Matcher(std::string_view query) : query_(fold(trim(query))) {
    for (std::string& w : split(query_, ' '))
        if (!w.empty()) words_.push_back(std::move(w));
}

int Matcher::score(std::string_view t) const {
    if (words_.empty()) return 0;
    if (t == query_) return 1000;
    int score = 1;
    for (const std::string& word : words_) {
        int best = 0;
        for (size_t at = t.find(word); at != std::string_view::npos; at = t.find(word, at + 1)) {
            const bool starts = at == 0 || !isalnum(static_cast<uint8_t>(t[at - 1]));
            const size_t end = at + word.size();
            const bool ends = end == t.size() || !isalnum(static_cast<uint8_t>(t[end]));
            best = std::max(best, 10 + (starts ? 30 : 0) + (ends ? 20 : 0) + (at == 0 ? 20 : 0));
        }
        if (!best) return 0;
        score += best;
    }
    const size_t whole = t.find(query_);
    if (whole == 0) score += 200;
    else if (whole != std::string_view::npos) score += 60;
    return std::max(1, score - static_cast<int>(t.size()) / 4);
}

int matchScore(std::string_view text, std::string_view query) { return Matcher(query).score(fold(text)); }

std::string safeFileName(std::string_view name) {
    std::string r;
    for (char c : name) {
        const auto u = static_cast<uint8_t>(c);
        if (u < 32 || u == 127) continue;
        r += std::string_view("<>:\"/\\|?*").find(c) != std::string_view::npos ? '-' : c;
    }
    r = cutUtf8(trim(r), kMaxFileName);
    while (!r.empty() && (r.back() == '.' || r.back() == ' ')) r.pop_back();
    while (!r.empty() && r.front() == '.') r.erase(r.begin());
    if (r.find_first_not_of("- ") == std::string::npos) return {};
    // Windows keeps these names for devices, with or without an extension.
    const std::string stem = lower(trim(r.substr(0, r.find('.'))));
    for (const char* d : {"con", "prn", "aux", "nul"})
        if (stem == d) return "_" + r;
    if (stem.size() == 4 && (stem.rfind("com", 0) == 0 || stem.rfind("lpt", 0) == 0) && stem[3] >= '0' && stem[3] <= '9')
        return "_" + r;
    return r;
}

std::string hex(uint64_t v, int digits) { return format("0x%0*llX", digits, static_cast<unsigned long long>(v)); }

std::optional<uint64_t> parseHex(std::string_view s) {
    if (s.rfind("0x", 0) == 0 || s.rfind("0X", 0) == 0) s.remove_prefix(2);
    if (s.empty() || s.size() > 16) return {};
    uint64_t v = 0;
    for (char c : s) {
        int d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else return {};
        v = v << 4 | static_cast<uint64_t>(d);
    }
    return v;
}

std::optional<float> parseFloat(std::string_view s) {
    const std::string t = trim(s);
    if (t.empty()) return {};
    char* end = nullptr;
    const float v = std::strtof(t.c_str(), &end);
    if (*end || !std::isfinite(v)) return {};
    return v;
}

std::optional<std::vector<float>> parseFloats(std::string_view s, size_t count) {
    std::string t(s);
    for (char& c : t)
        if (c == ',' || c == ';' || c == '\t') c = ' ';
    std::vector<float> out;
    for (const std::string& part : split(t, ' ')) {
        if (part.empty()) continue;
        const auto v = parseFloat(part);
        if (!v) return {};
        out.push_back(*v);
    }
    if (out.size() != count) return {};
    return out;
}

}  // namespace sv
