#include "core/json.h"

#include <charconv>
#include <cmath>

#include "core/text.h"

namespace sv {
namespace {

const Json kNull;
constexpr int kMaxDepth = 64;

void quote(std::string& out, const std::string& s) {
    out += '"';
    for (char c : s) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (static_cast<uint8_t>(c) < 0x20) out += format("\\u%04x", c);
            else out += c;
        }
    }
    out += '"';
}

struct Parser {
    std::string_view s;
    size_t at = 0;
    std::string error;

    bool fail(const char* what) {
        if (error.empty()) {
            int line = 1;
            for (size_t i = 0; i < at && i < s.size(); i++) line += s[i] == '\n';
            error = format("line %d: %s", line, what);
        }
        return false;
    }
    void space() {
        while (at < s.size() && (s[at] == ' ' || s[at] == '\t' || s[at] == '\n' || s[at] == '\r')) at++;
    }
    bool word(std::string_view w) {
        if (s.substr(at, w.size()) != w) return fail("unknown word");
        at += w.size();
        return true;
    }
    static void utf8(std::string& out, uint32_t c) {
        if (c < 0x80) out += static_cast<char>(c);
        else if (c < 0x800) out += static_cast<char>(0xC0 | c >> 6), out += static_cast<char>(0x80 | (c & 63));
        else if (c < 0x10000)
            out += static_cast<char>(0xE0 | c >> 12), out += static_cast<char>(0x80 | (c >> 6 & 63)),
                out += static_cast<char>(0x80 | (c & 63));
        else
            out += static_cast<char>(0xF0 | c >> 18), out += static_cast<char>(0x80 | (c >> 12 & 63)),
                out += static_cast<char>(0x80 | (c >> 6 & 63)), out += static_cast<char>(0x80 | (c & 63));
    }
    bool hex4(uint32_t& v) {
        if (at + 4 > s.size()) return fail("a \\u escape is cut short");
        const auto r = std::from_chars(s.data() + at, s.data() + at + 4, v, 16);
        if (r.ptr != s.data() + at + 4) return fail("a \\u escape is wrong");
        at += 4;
        return true;
    }
    bool text(std::string& out) {
        at++;  // the opening quote
        while (at < s.size()) {
            const char c = s[at++];
            if (c == '"') return true;
            if (static_cast<uint8_t>(c) < 0x20) return fail("a line break or control character in a text");
            if (c != '\\') { out += c; continue; }
            if (at >= s.size()) break;
            switch (const char e = s[at++]) {
            case '"': case '\\': case '/': out += e; break;
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'u': {
                uint32_t v = 0, low = 0;
                if (!hex4(v)) return false;
                if (v >= 0xD800 && v < 0xDC00) {
                    if (s.substr(at, 2) != "\\u") return fail("half a surrogate pair");
                    at += 2;
                    if (!hex4(low)) return false;
                    if (low < 0xDC00 || low > 0xDFFF) return fail("half a surrogate pair");
                    v = 0x10000 + ((v - 0xD800) << 10) + (low - 0xDC00);
                } else if (v >= 0xDC00 && v < 0xE000) return fail("half a surrogate pair");
                utf8(out, v);
                break;
            }
            default: return fail("an unknown escape");
            }
        }
        return fail("a text has no end");
    }
    bool value(Json& out, int depth) {
        if (depth > kMaxDepth) return fail("nested too deep");
        space();
        if (at >= s.size()) return fail("the file ends too early");
        switch (s[at]) {
        case 'n': out = Json(); return word("null");
        case 't': out = Json(true); return word("true");
        case 'f': out = Json(false); return word("false");
        case '"': {
            std::string t;
            if (!text(t)) return false;
            out = Json(std::move(t));
            return true;
        }
        case '[': {
            out = Json::array();
            at++, space();
            if (at < s.size() && s[at] == ']') return at++, true;
            for (;;) {
                Json v;
                if (!value(v, depth + 1)) return false;
                out.push(std::move(v));
                space();
                if (at < s.size() && s[at] == ',') { at++; continue; }
                if (at < s.size() && s[at] == ']') return at++, true;
                return fail("expected , or ]");
            }
        }
        case '{': {
            out = Json::object();
            at++, space();
            if (at < s.size() && s[at] == '}') return at++, true;
            for (;;) {
                space();
                if (at >= s.size() || s[at] != '"') return fail("expected a name in quotes");
                std::string name;
                if (!text(name)) return false;
                space();
                if (at >= s.size() || s[at] != ':') return fail("expected :");
                at++;
                Json v;
                if (!value(v, depth + 1)) return false;
                out.set(name, std::move(v));
                space();
                if (at < s.size() && s[at] == ',') { at++; continue; }
                if (at < s.size() && s[at] == '}') return at++, true;
                return fail("expected , or }");
            }
        }
        default: {
            if (s[at] != '-' && !(s[at] >= '0' && s[at] <= '9')) return fail("unexpected character");
            double d = 0;
            const auto r = std::from_chars(s.data() + at, s.data() + s.size(), d);
            if (r.ec != std::errc() || !std::isfinite(d)) return fail("a number out of range");
            at = static_cast<size_t>(r.ptr - s.data());
            out = Json(d);
            return true;
        }
        }
    }
};

}  // namespace

int Json::integer(int def) const {
    if (type_ != Type::Number || number_ < -2147483648.0 || number_ > 2147483647.0) return def;
    return static_cast<int>(number_);
}

Json& Json::set(std::string_view name, Json v) {
    type_ = Type::Object;
    for (Member& m : members_)
        if (m.first == name) return m.second = std::move(v), *this;
    members_.emplace_back(std::string(name), std::move(v));
    return *this;
}

const Json& Json::operator[](std::string_view name) const {
    for (const Member& m : members_)
        if (m.first == name) return m.second;
    return kNull;
}

bool Json::has(std::string_view name) const {
    for (const Member& m : members_)
        if (m.first == name) return true;
    return false;
}

void Json::write(std::string& out, bool pretty, int depth) const {
    auto line = [&](int d) {
        if (!pretty) return;
        out += '\n';
        out.append(static_cast<size_t>(d) * 2, ' ');
    };
    switch (type_) {
    case Type::Null: out += "null"; break;
    case Type::Bool: out += bool_ ? "true" : "false"; break;
    case Type::Number: {
        if (!std::isfinite(number_)) { out += "0"; break; }
        char b[40];
        // Values come from floats: the shortest text that reads back as the same float.
        const auto f = static_cast<float>(number_);
        const auto r = static_cast<double>(f) == number_ ? std::to_chars(b, b + sizeof b, f) : std::to_chars(b, b + sizeof b, number_);
        out.append(b, r.ptr);
        break;
    }
    case Type::String: quote(out, string_); break;
    case Type::Array: {
        // Lists of plain values stay on one line.
        bool flat = true;
        for (const Json& v : items_) flat &= !v.isArray() && !v.isObject();
        out += '[';
        for (size_t i = 0; i < items_.size(); i++) {
            if (i) out += flat && pretty ? ", " : ",";
            if (!flat) line(depth + 1);
            items_[i].write(out, pretty, depth + 1);
        }
        if (!flat && !items_.empty()) line(depth);
        out += ']';
        break;
    }
    case Type::Object:
        out += '{';
        for (size_t i = 0; i < members_.size(); i++) {
            if (i) out += ',';
            line(depth + 1);
            quote(out, members_[i].first);
            out += pretty ? ": " : ":";
            members_[i].second.write(out, pretty, depth + 1);
        }
        if (!members_.empty()) line(depth);
        out += '}';
        break;
    }
}

std::string Json::dump(bool pretty) const {
    std::string s;
    write(s, pretty, 0);
    if (pretty) s += '\n';
    return s;
}

bool Json::parse(std::string_view text, Json& out, std::string& error) {
    if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    Parser p{text};
    bool ok = p.value(out, 0);
    if (ok) {
        p.space();
        if (p.at != text.size()) ok = p.fail("text after the end");
    }
    error = p.error;
    if (!ok) out = Json();
    return ok;
}

}  // namespace sv
