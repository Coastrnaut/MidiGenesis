// Python value semantics and the ordered answer writer shared by the review-serve helper units: experiment_rows.cpp
// (MG-3696, "rows.*") and review_modules.cpp (MG-3699, "review.*"). Moved unchanged from experiment_rows.cpp; the
// equivalence fixtures of both features guard it.
#pragma once

#include "canonjson.h"
#include "midigenesis/core/json.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence::pysem {

using mg::Json;
using mg::JsonArray;
using mg::JsonObject;
using Type = mg::Json::Type;

struct PyError {
    std::string kind;     // value | key | type | zero (ZeroDivisionError)
    std::string message;
    Json key;             // the missing key (kind key)
};

[[noreturn]] inline void raiseValue(const std::string& message) { throw PyError{"value", message, Json()}; }
[[noreturn]] inline void raiseType(const std::string& message) { throw PyError{"type", message, Json()}; }
[[noreturn]] inline void raiseZero() { throw PyError{"zero", "integer division or modulo by zero", Json()}; }
inline void require(bool ok, const char* message) {
    if (!ok) raiseValue(message);
}

inline const char* typeName(const Json& v) {
    switch (v.type()) {
        case Type::Null: return "NoneType";
        case Type::Bool: return "bool";
        case Type::Int: return "int";
        case Type::Double: return "float";
        case Type::String: return "str";
        case Type::Array: return "list";
        case Type::Object: return "dict";
    }
    return "object";
}

// --- Python value semantics -------------------------------------------------------------------------------------

inline bool isNum(const Json& v) { return v.type() == Type::Bool || v.type() == Type::Int || v.type() == Type::Double; }
inline bool isIntLike(const Json& v) { return v.type() == Type::Bool || v.type() == Type::Int; }
inline std::int64_t intOf(const Json& v) { return v.type() == Type::Bool ? (v.asBool() ? 1 : 0) : v.asInt(); }
inline double numOf(const Json& v) { return v.type() == Type::Double ? v.asDouble() : static_cast<double>(intOf(v)); }

inline bool truthy(const Json& v) {
    switch (v.type()) {
        case Type::Null: return false;
        case Type::Bool: return v.asBool();
        case Type::Int: return v.asInt() != 0;
        case Type::Double: return v.asDouble() != 0.0;
        case Type::String: return !v.asString().empty();
        case Type::Array: return !v.asArray().empty();
        case Type::Object: return !v.asObject().empty();
    }
    return false;
}

inline bool pyEq(const Json& a, const Json& b) {
    if (isNum(a) && isNum(b)) {
        if (isIntLike(a) && isIntLike(b)) return intOf(a) == intOf(b);
        return numOf(a) == numOf(b);
    }
    if (a.type() != b.type()) return false;
    switch (a.type()) {
        case Type::Null: return true;
        case Type::String: return a.asString() == b.asString();
        case Type::Array: {
            const auto &x = a.asArray(), &y = b.asArray();
            if (x.size() != y.size()) return false;
            for (std::size_t i = 0; i < x.size(); ++i)
                if (!pyEq(x[i], y[i])) return false;
            return true;
        }
        case Type::Object: {
            const auto &x = a.asObject(), &y = b.asObject();
            if (x.size() != y.size()) return false;
            for (const auto& [k, v] : x) {
                const auto it = y.find(k);
                if (it == y.end() || !pyEq(v, it->second)) return false;
            }
            return true;
        }
        default: return false;
    }
}
inline bool pyEq(const Json& a, const char* s) { return a.isString() && a.asString() == s; }

inline bool isTrue(const Json* v) { return v != nullptr && v->type() == Type::Bool && v->asBool(); }

// a < b for numbers (Python's exact int-int comparison; floats as double).
inline bool numLess(const Json& a, const Json& b) {
    if (!isNum(a) || !isNum(b))
        raiseType(std::string("'<' not supported between instances of '") + typeName(a) + "' and '" + typeName(b) + "'");
    if (isIntLike(a) && isIntLike(b)) return intOf(a) < intOf(b);
    return numOf(a) < numOf(b);
}

inline Json numAdd(const Json& a, const Json& b, const char* op = "+") {
    if (!isNum(a) || !isNum(b))
        raiseType(std::string("unsupported operand type(s) for ") + op + ": '" + typeName(a) + "' and '" + typeName(b) + "'");
    if (isIntLike(a) && isIntLike(b)) return Json(intOf(a) + intOf(b));
    return Json(numOf(a) + numOf(b));
}
inline Json numSub(const Json& a, const Json& b) {
    if (!isNum(a) || !isNum(b))
        raiseType(std::string("unsupported operand type(s) for -: '") + typeName(a) + "' and '" + typeName(b) + "'");
    if (isIntLike(a) && isIntLike(b)) return Json(intOf(a) - intOf(b));
    return Json(numOf(a) - numOf(b));
}
inline Json numAbs(const Json& a) {
    if (!isNum(a)) raiseType(std::string("bad operand type for abs(): '") + typeName(a) + "'");
    if (isIntLike(a)) return Json(intOf(a) < 0 ? -intOf(a) : intOf(a));
    return Json(std::fabs(a.asDouble()));
}

inline const JsonObject& dictOf(const Json& v) {
    if (!v.isObject()) raiseType(std::string("'") + typeName(v) + "' object is not a dict");
    return v.asObject();
}
// d.get(key): nullptr when missing.
inline const Json* get(const Json& d, const std::string& key) {
    const auto& o = dictOf(d);
    const auto it = o.find(key);
    return it == o.end() ? nullptr : &it->second;
}
// d[key]: KeyError when missing.
inline const Json& at(const Json& d, const Json& key) {
    const auto& o = dictOf(d);
    if (key.isString()) {
        const auto it = o.find(key.asString());
        if (it != o.end()) return it->second;
    }
    throw PyError{"key", "missing key", key};
}
inline const Json& at(const Json& d, const char* key) { return at(d, Json(key)); }
inline bool has(const Json& d, const char* key) { return get(d, key) != nullptr; }

// d.values() in iteration order (sorted keys).
inline std::vector<const Json*> values(const Json& d) {
    std::vector<const Json*> out;
    for (const auto& [k, v] : dictOf(d)) out.push_back(&v);
    return out;
}

inline bool contains(const std::vector<Json>& seen, const Json& v) {
    return std::any_of(seen.begin(), seen.end(), [&](const Json& s) { return pyEq(s, v); });
}

// The elements iter(v) yields: list items, string characters, dict keys (sorted).
inline std::vector<Json> iterate(const Json& v) {
    std::vector<Json> out;
    if (v.isArray()) {
        out = v.asArray();
    } else if (v.isString()) {
        const std::string& s = v.asString();
        for (std::size_t i = 0; i < s.size();) {
            std::size_t n = 1;
            const auto c = static_cast<unsigned char>(s[i]);
            if (c >= 0xF0) n = 4;
            else if (c >= 0xE0) n = 3;
            else if (c >= 0xC0) n = 2;
            out.emplace_back(s.substr(i, n));
            i += n;
        }
    } else if (v.isObject()) {
        for (const auto& [k, x] : v.asObject()) out.emplace_back(k);
    } else {
        raiseType(std::string("'") + typeName(v) + "' object is not iterable");
    }
    return out;
}
inline std::vector<Json> distinctOf(const std::vector<Json>& items) {
    std::vector<Json> out;
    for (const auto& x : items)
        if (!contains(out, x)) out.push_back(x);
    return out;
}

inline std::string concat(const Json& a, const std::string& middle, const Json& b) {
    if (!a.isString()) raiseType(std::string("unsupported operand type(s) for +: '") + typeName(a) + "' and 'str'");
    if (!b.isString()) raiseType(std::string("can only concatenate str (not \"") + typeName(b) + "\") to str");
    return a.asString() + middle + b.asString();
}

// str(v) as far as an ID pattern can match it: floats, lists and dicts always contain a character outside the pattern.
inline std::string pyStr(const Json& v) {
    switch (v.type()) {
        case Type::Null: return "None";
        case Type::Bool: return v.asBool() ? "True" : "False";
        case Type::Int: return std::to_string(v.asInt());
        case Type::String: return v.asString();
        default: return ".";
    }
}
inline bool idMatch(const std::string& s) {  // [a-zA-Z0-9_-]{1,48}
    if (s.empty() || s.size() > 48) return false;
    return std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
}

// --- ordered answer text ----------------------------------------------------------------------------------------

inline std::string lit(const Json& v) { return dumps(v, Form::CompactAscii); }
inline std::string obj(const std::vector<std::pair<std::string, std::string>>& fields) {
    std::string out = "{";
    for (const auto& [k, v] : fields) {
        if (out.size() > 1) out += ",";
        out += lit(Json(k)) + ":" + v;
    }
    return out + "}";
}
inline std::string arr(const std::vector<std::string>& items) {
    std::string out = "[";
    for (const auto& v : items) {
        if (out.size() > 1) out += ",";
        out += v;
    }
    return out + "]";
}
inline std::string strings(const std::vector<std::string>& items) {
    std::vector<std::string> quoted;
    for (const auto& s : items) quoted.push_back(lit(Json(s)));
    return arr(quoted);
}
inline std::string boolText(bool b) { return b ? "true" : "false"; }

inline const Json& field(const JsonObject& r, const char* name) {
    static const Json none;
    const auto it = r.find(name);
    return it == r.end() ? none : it->second;
}

// The reply to one helper op: {"text"} from the helper, or what the old Python raised, or a protocol error.
template <typename F>
mg::Json answer(const char* family, F&& helper) {
    try {
        return Json(JsonObject{{"text", helper()}});
    } catch (const PyError& e) {
        if (e.kind == "key") return Json(JsonObject{{"raises", "KeyError"}, {"key", e.key}});
        const char* name = e.kind == "type" ? "TypeError" : e.kind == "zero" ? "ZeroDivisionError" : "ValueError";
        return Json(JsonObject{{"raises", name}, {"message", e.message}});
    } catch (const std::exception& e) {  // a malformed request or a non-finite number: a protocol error
        return Json(JsonObject{{"error", std::string("invalid ") + family + " request: " + e.what()}, {"kind", "value"}});
    }
}

}  // namespace mgevidence::pysem
