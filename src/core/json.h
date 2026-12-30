// A small JSON value, reader and writer. Objects keep the order they were made in, so saved files read well.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sv {

class Json {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };
    using Member = std::pair<std::string, Json>;

    Json() = default;
    Json(bool v) : type_(Type::Bool), bool_(v) {}
    Json(int v) : type_(Type::Number), number_(v) {}
    Json(float v) : type_(Type::Number), number_(v) {}
    Json(double v) : type_(Type::Number), number_(v) {}
    Json(const char* v) : type_(Type::String), string_(v) {}
    Json(std::string v) : type_(Type::String), string_(std::move(v)) {}
    static Json array() { Json j; j.type_ = Type::Array; return j; }
    static Json object() { Json j; j.type_ = Type::Object; return j; }

    Type type() const { return type_; }
    bool isNull() const { return type_ == Type::Null; }
    bool isNumber() const { return type_ == Type::Number; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    // The value, or DEF when this is something else.
    bool boolean(bool def = false) const { return type_ == Type::Bool ? bool_ : def; }
    double number(double def = 0) const { return type_ == Type::Number ? number_ : def; }
    float real(float def = 0) const { return static_cast<float>(number(def)); }
    int integer(int def = 0) const;
    const std::string& string() const { return string_; }
    std::string string(const char* def) const { return type_ == Type::String ? string_ : def; }

    const std::vector<Json>& items() const { return items_; }
    const std::vector<Member>& members() const { return members_; }
    void push(Json v) { items_.push_back(std::move(v)); }
    // Sets a member, over one of the same name.
    Json& set(std::string_view name, Json v);
    // The member NAME, or a null value.
    const Json& operator[](std::string_view name) const;
    bool has(std::string_view name) const;

    std::string dump(bool pretty = true) const;
    // FALSE, with ERROR saying what and at which line, for text that isn't JSON.
    static bool parse(std::string_view text, Json& out, std::string& error);

private:
    void write(std::string& out, bool pretty, int depth) const;
    Type type_ = Type::Null;
    bool bool_ = false;
    double number_ = 0;
    std::string string_;
    std::vector<Json> items_;
    std::vector<Member> members_;
};

}  // namespace sv
