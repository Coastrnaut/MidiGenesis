// MG-183 bounded JSON Schema subset (see header).
#include "midigenesis/mcp/schema_validator.h"

#include <cmath>
#include <map>
#include <mutex>
#include <regex>
#include <set>

namespace mg::mcp {

namespace {

const std::set<std::string, std::less<>>& allowedKeywords() {
    static const std::set<std::string, std::less<>> k{
        "$schema", "type", "properties", "required", "additionalProperties", "items", "enum", "minimum", "maximum",
        "minLength", "maxLength", "minItems", "maxItems", "pattern", "description", "title", "default"};
    return k;
}

const std::set<std::string, std::less<>>& allowedTypes() {
    static const std::set<std::string, std::less<>> t{"object", "array", "string", "integer", "number", "boolean", "null"};
    return t;
}

bool isNonNegativeInt(const Json& j) { return j.isInt() && j.asInt() >= 0; }

// Compiled patterns are cached; patterns are bounded (<= 256 bytes) and only registered schemas reach this.
const std::regex* compiledPattern(const std::string& pattern, std::string* error) {
    static std::mutex m;
    static std::map<std::string, std::regex> cache;
    std::lock_guard<std::mutex> lock(m);
    auto it = cache.find(pattern);
    if (it != cache.end()) return &it->second;
    try {
        auto [pos, ok] = cache.emplace(pattern, std::regex(pattern, std::regex::ECMAScript));
        (void)ok;
        return &pos->second;
    } catch (const std::regex_error& e) {
        if (error) *error = e.what();
        return nullptr;
    }
}

struct Checker {
    const SchemaRules& rules;
    std::vector<ValidationIssue>& out;
    void add(const std::string& path, std::string msg) {
        if (out.size() < kMaxIssues) out.push_back({path, std::move(msg)});
    }

    void check(const Json& s, const std::string& path, int depth, bool root) {
        if (out.size() >= kMaxIssues) return;
        if (depth > kMaxSchemaDepth) return add(path, "schema nesting deeper than 16");
        if (!s.isObject()) return add(path, "schema must be an object");
        for (const auto& [k, v] : s.asObject()) {
            (void)v;
            if (!allowedKeywords().count(k)) add(pointerAppend(path, k), "unsupported schema keyword '" + k + "'");
        }
        if (s.contains("$schema") && (!root || s["$schema"].asString() != kSchemaDialect || !s["$schema"].isString()))
            add(pointerAppend(path, "$schema"), "only the root may name a dialect, and only JSON Schema 2020-12");
        if (!s["type"].isString() || !allowedTypes().count(s["type"].asString()))
            return add(pointerAppend(path, "type"), "type must be one of object, array, string, integer, number, boolean, null");
        const std::string type = s["type"].asString();
        if (root && rules.requireObjectRoot && type != "object") add(pointerAppend(path, "type"), "tool schema root must be an object");
        for (const char* k : {"description", "title"})
            if (s.contains(k) && !s[k].isString()) add(pointerAppend(path, k), std::string(k) + " must be a string");
        auto only = [&](const char* kw, std::initializer_list<const char*> types) {
            if (!s.contains(kw)) return;
            for (const char* t : types)
                if (type == t) return;
            add(pointerAppend(path, kw), std::string("'") + kw + "' does not apply to type " + type);
        };
        only("properties", {"object"});
        only("required", {"object"});
        only("additionalProperties", {"object"});
        only("items", {"array"});
        only("minItems", {"array"});
        only("maxItems", {"array"});
        only("minLength", {"string"});
        only("maxLength", {"string"});
        only("pattern", {"string"});
        only("minimum", {"integer", "number"});
        only("maximum", {"integer", "number"});
        if (s.contains("enum")) {
            const Json& e = s["enum"];
            if (!e.isArray() || e.size() == 0 || e.size() > 256) add(pointerAppend(path, "enum"), "enum must be a non-empty array of at most 256 values");
            else
                for (const auto& v : e.asArray())
                    if (v.isArray() || v.isObject()) { add(pointerAppend(path, "enum"), "enum values must be scalars"); break; }
        }
        for (const char* k : {"minimum", "maximum"})
            if (s.contains(k) && !s[k].isNumber()) add(pointerAppend(path, k), std::string(k) + " must be a number");
        for (const char* k : {"minLength", "maxLength", "minItems", "maxItems"})
            if (s.contains(k) && !isNonNegativeInt(s[k])) add(pointerAppend(path, k), std::string(k) + " must be a non-negative integer");
        if (type == "object") {
            if (s.contains("properties")) {
                if (!s["properties"].isObject()) add(pointerAppend(path, "properties"), "properties must be an object");
                else {
                    if (s["properties"].size() > kMaxSchemaProperties) add(pointerAppend(path, "properties"), "more than 64 properties");
                    for (const auto& [name, sub] : s["properties"].asObject())
                        check(sub, pointerAppend(pointerAppend(path, "properties"), name), depth + 1, false);
                }
            }
            if (s.contains("required")) {
                const Json& r = s["required"];
                std::set<std::string> seen;
                if (!r.isArray()) add(pointerAppend(path, "required"), "required must be an array of property names");
                else
                    for (const auto& n : r.asArray()) {
                        if (!n.isString() || !seen.insert(n.asString()).second || !s["properties"].contains(n.asString())) {
                            add(pointerAppend(path, "required"), "required names must be unique declared properties");
                            break;
                        }
                    }
            }
            if (s.contains("additionalProperties") && !s["additionalProperties"].isBool())
                add(pointerAppend(path, "additionalProperties"), "additionalProperties must be a boolean");
            if (rules.requireBounds && !(s["additionalProperties"].isBool() && !s["additionalProperties"].asBool()))
                add(pointerAppend(path, "additionalProperties"), "input objects must be closed (additionalProperties: false)");
        } else if (type == "array") {
            if (!s.contains("items")) add(pointerAppend(path, "items"), "arrays must declare items");
            else check(s["items"], pointerAppend(path, "items"), depth + 1, false);
            if (rules.requireBounds && !(isNonNegativeInt(s["maxItems"]) && static_cast<std::size_t>(s["maxItems"].asInt()) <= kMaxBoundedArrayItems))
                add(pointerAppend(path, "maxItems"), "input arrays need maxItems <= 10000");
        } else if (type == "string") {
            if (rules.requireBounds && !(isNonNegativeInt(s["maxLength"]) && static_cast<std::size_t>(s["maxLength"].asInt()) <= kMaxBoundedStringLength))
                add(pointerAppend(path, "maxLength"), "input strings need maxLength <= 1048576");
            if (s.contains("pattern")) {
                std::string err;
                if (!s["pattern"].isString() || s["pattern"].asString().size() > kMaxPatternBytes)
                    add(pointerAppend(path, "pattern"), "pattern must be a string of at most 256 bytes");
                else if (!compiledPattern(s["pattern"].asString(), &err))
                    add(pointerAppend(path, "pattern"), "pattern does not compile: " + err);
            }
        }
    }
};

struct Validator {
    std::vector<ValidationIssue>& out;
    void add(const std::string& path, std::string msg) {
        if (out.size() < kMaxIssues) out.push_back({path, std::move(msg)});
    }

    static bool isIntegral(const Json& v) {
        if (v.isInt()) return true;
        if (v.type() != Json::Type::Double) return false;
        const double d = v.asDouble();
        return std::isfinite(d) && std::floor(d) == d && std::fabs(d) <= 9007199254740991.0;
    }

    static std::string typeName(const Json& v) {
        switch (v.type()) {
            case Json::Type::Null: return "null";
            case Json::Type::Bool: return "boolean";
            case Json::Type::Int: return "integer";
            case Json::Type::Double: return "number";
            case Json::Type::String: return "string";
            case Json::Type::Array: return "array";
            case Json::Type::Object: return "object";
        }
        return "unknown";
    }

    void run(const Json& s, const Json& v, const std::string& path) {
        if (out.size() >= kMaxIssues) return;
        const std::string type = s["type"].asString();
        bool typeOk = false;
        if (type == "object") typeOk = v.isObject();
        else if (type == "array") typeOk = v.isArray();
        else if (type == "string") typeOk = v.isString();
        else if (type == "integer") typeOk = isIntegral(v);
        else if (type == "number") typeOk = v.isNumber();
        else if (type == "boolean") typeOk = v.isBool();
        else if (type == "null") typeOk = v.isNull();
        if (!typeOk) return add(path, "expected " + type + ", got " + typeName(v));
        if (s.contains("enum")) {
            bool found = false;
            for (const auto& e : s["enum"].asArray())
                if (e == v || (e.isNumber() && v.isNumber() && e.asDouble() == v.asDouble())) { found = true; break; }
            if (!found) add(path, "value is not one of the allowed values");
        }
        if (type == "integer" || type == "number") {
            const double d = v.asDouble();
            if (s.contains("minimum") && d < s["minimum"].asDouble()) add(path, "value below minimum " + s["minimum"].dump());
            if (s.contains("maximum") && d > s["maximum"].asDouble()) add(path, "value above maximum " + s["maximum"].dump());
        } else if (type == "string") {
            const std::string str = v.asString();
            const std::size_t n = utf8Length(str);
            if (s.contains("minLength") && n < static_cast<std::size_t>(s["minLength"].asInt())) add(path, "string shorter than minLength " + s["minLength"].dump());
            if (s.contains("maxLength") && n > static_cast<std::size_t>(s["maxLength"].asInt())) return add(path, "string longer than maxLength " + s["maxLength"].dump());
            if (s.contains("pattern")) {
                const std::regex* re = compiledPattern(s["pattern"].asString(), nullptr);
                bool match = false;
                try {
                    match = re && std::regex_search(str, *re);
                } catch (const std::regex_error&) {
                    match = false;
                }
                if (!match) add(path, "string does not match the required pattern");
            }
        } else if (type == "array") {
            const auto& a = v.asArray();
            if (s.contains("minItems") && a.size() < static_cast<std::size_t>(s["minItems"].asInt())) add(path, "fewer than minItems " + s["minItems"].dump());
            if (s.contains("maxItems") && a.size() > static_cast<std::size_t>(s["maxItems"].asInt())) return add(path, "more than maxItems " + s["maxItems"].dump());
            for (std::size_t i = 0; i < a.size() && out.size() < kMaxIssues; ++i) run(s["items"], a[i], pointerAppend(path, std::to_string(i)));
        } else if (type == "object") {
            const auto& props = s["properties"];
            if (s["required"].isArray())
                for (const auto& r : s["required"].asArray())
                    if (!v.contains(r.asString())) add(pointerAppend(path, r.asString()), "required property missing");
            const bool closed = s["additionalProperties"].isBool() && !s["additionalProperties"].asBool();
            for (const auto& [k, sub] : v.asObject()) {
                if (out.size() >= kMaxIssues) break;
                if (props.isObject() && props.contains(k)) run(props[k], sub, pointerAppend(path, k));
                else if (closed) add(pointerAppend(path, k), "unknown property");
            }
        }
    }
};

}  // namespace

std::string pointerAppend(const std::string& base, const std::string& token) {
    std::string out = base + "/";
    for (char c : token) {
        if (c == '~') out += "~0";
        else if (c == '/') out += "~1";
        else out += c;
    }
    return out;
}

std::size_t utf8Length(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

std::vector<ValidationIssue> checkSchema(const Json& schema, const SchemaRules& rules) {
    std::vector<ValidationIssue> out;
    Checker{rules, out}.check(schema, "", 0, true);
    return out;
}

std::vector<ValidationIssue> validate(const Json& schema, const Json& value) {
    std::vector<ValidationIssue> out;
    Validator{out}.run(schema, value, "");
    return out;
}

}  // namespace mg::mcp
