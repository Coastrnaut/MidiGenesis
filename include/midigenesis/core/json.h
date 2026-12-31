#pragma once
// Minimal deterministic JSON value, bounded parser and canonical serializer (MG-013).
// Objects use std::map so serialization order is stable (sorted keys).
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg {

class Json;
using JsonArray = std::vector<Json>;
using JsonObject = std::map<std::string, Json, std::less<>>;

class Json {
public:
    enum class Type { Null, Bool, Int, Double, String, Array, Object };

    Json() = default;
    Json(std::nullptr_t) {}
    Json(bool b) : v_(b) {}
    Json(int i) : v_(static_cast<std::int64_t>(i)) {}
    Json(std::int64_t i) : v_(i) {}
    // In-range values only (<= INT64_MAX); a larger value wraps. Use fromUint64 for a checked conversion (MG-1024).
    Json(std::uint64_t i) : v_(static_cast<std::int64_t>(i)) {}
    Json(double d) : v_(d) {}
    Json(const char* s) : v_(std::string(s)) {}
    Json(std::string s) : v_(std::move(s)) {}
    Json(std::string_view s) : v_(std::string(s)) {}
    Json(JsonArray a) : v_(std::make_shared<JsonArray>(std::move(a))) {}
    Json(JsonObject o) : v_(std::make_shared<JsonObject>(std::move(o))) {}

    static Json array() { return Json(JsonArray{}); }
    static Json object() { return Json(JsonObject{}); }

    Type type() const;
    bool isNull() const { return type() == Type::Null; }
    bool isBool() const { return type() == Type::Bool; }
    bool isInt() const { return type() == Type::Int; }
    bool isNumber() const { return type() == Type::Int || type() == Type::Double; }
    bool isString() const { return type() == Type::String; }
    bool isArray() const { return type() == Type::Array; }
    bool isObject() const { return type() == Type::Object; }

    bool asBool(bool def = false) const;
    std::int64_t asInt(std::int64_t def = 0) const;
    // MG-1024: the integer only when the value is stored as an integer; otherwise json.not_int (asInt truncates).
    Result<std::int64_t> asIntExact() const;
    // MG-1024: checked unsigned conversion; above INT64_MAX gives json.int_range.
    static Result<Json> fromUint64(std::uint64_t v);
    double asDouble(double def = 0.0) const;
    std::string asString(const std::string& def = {}) const;
    const JsonArray& asArray() const;
    const JsonObject& asObject() const;
    JsonArray& mutArray();
    JsonObject& mutObject();

    bool contains(std::string_view key) const;
    const Json& operator[](std::string_view key) const;  // returns null Json if missing
    Json& operator[](const std::string& key);            // creates object/key
    void push(Json v);
    std::size_t size() const;

    std::string dump(int indent = -1) const;  // canonical: sorted keys, shortest round-trip doubles

    struct Limits {
        std::size_t maxBytes = 64u * 1024u * 1024u;
        int maxDepth = 128;
        std::size_t maxElements = 10'000'000;
        // MG-1024 (opt-in, default off so every existing parse is unchanged): an integer literal outside int64 gives
        // json.int_range instead of a double; a string or key with invalid UTF-8 bytes gives json.utf8.
        bool strictIntegers = false;
        bool strictUtf8 = false;
    };
    // MG-4922: for text that this program wrote and that is at most `bytes` long: the size is the only limit. A value needs one
    // character and a separator, or it is a list and brings two brackets, so no such text has more values than this.
    static Limits ownTextLimits(std::size_t bytes) {
        Limits lim;
        lim.maxBytes = bytes;
        lim.maxElements = bytes / 2 + 1;
        return lim;
    }
    static Result<Json> parse(std::string_view text, const Limits& limits);
    static Result<Json> parse(std::string_view text) { return parse(text, Limits{}); }
    // MG-1024: default limits with strictIntegers and strictUtf8 on.
    static Result<Json> parseStrict(std::string_view text);

    bool operator==(const Json& o) const;

private:
    std::variant<std::monostate, bool, std::int64_t, double, std::string,
                 std::shared_ptr<JsonArray>, std::shared_ptr<JsonObject>> v_;
    void dumpTo(std::string& out, int indent, int level) const;
};

}  // namespace mg
