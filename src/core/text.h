// Text helpers: UTF-8 and UTF-16, search scores, safe file names.
#pragma once
#include <cstdarg>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sv {

std::string format(const char* fmt, ...);
std::string lower(std::string_view s);
std::string trim(std::string_view s);
std::wstring widen(std::string_view utf8);
std::string narrow(std::wstring_view wide);
std::vector<std::string> split(std::string_view s, char by);

// S cut to at most MAX bytes, never inside a UTF-8 character.
std::string cutUtf8(std::string s, size_t max);
// Takes the last whole UTF-8 character off.
void popUtf8(std::string& s);

// "prop_chair_01a" -> "Prop chair 01a".
std::string prettyName(std::string_view id);

// How well TEXT answers QUERY: every word of the query has to be in it. 0 is no match, higher is better.
int matchScore(std::string_view text, std::string_view query);
// The same for one query and many texts. SCORE takes a text that went through fold(), which keeps its length.
std::string fold(std::string_view text);
class Matcher {
public:
    explicit Matcher(std::string_view query);
    int score(std::string_view folded) const;

private:
    std::string query_;
    std::vector<std::string> words_;
};

// A name that is safe as a Windows file name: no path parts, reserved names or characters. Empty when nothing is left.
std::string safeFileName(std::string_view name);
inline constexpr size_t kMaxFileName = 80;  // bytes, of what it gives

std::string hex(uint64_t v, int digits);
std::optional<uint64_t> parseHex(std::string_view s);
std::optional<float> parseFloat(std::string_view s);
// "x, y, z" or "x y z".
std::optional<std::vector<float>> parseFloats(std::string_view s, size_t count);

}  // namespace sv
