// MG-966 (Round 7 HA): a test-only JSON reader, canonical writer and first-difference comparison.
// Independent of the product JSON code (T1): a converted test of a product JSON writer compares against this reader,
// never against a round trip through the code under test. Numbers keep their source spelling, so "1.0" and "1" differ.
// Product-free: standard library only.
#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace mgh {

class JsonError : public std::runtime_error {
public:
    JsonError(const std::string& what, std::size_t offset)
        : std::runtime_error(what + " at offset " + std::to_string(offset)), offset_(offset) {}
    std::size_t offset() const { return offset_; }

private:
    std::size_t offset_;
};

struct JsonValue {
    enum class Kind { Null, Bool, Number, String, Array, Object };
    Kind kind = Kind::Null;
    bool boolean = false;
    std::string text;  // number spelling or decoded string (UTF-8)
    std::vector<JsonValue> items;
    std::map<std::string, JsonValue> members;  // sorted keys; a duplicate key is a JsonError

    const JsonValue* find(const std::string& key) const;  // object member or nullptr
};

JsonValue parseJson(const std::string& text);  // throws JsonError
std::string canonical(const JsonValue& v);      // sorted keys, no whitespace
// The first difference as "<json pointer>: <canonical a> != <canonical b>" ("(missing)" for an absent member or
// item), or nullopt when equal.
std::optional<std::string> firstDifference(const JsonValue& a, const JsonValue& b);

}  // namespace mgh
