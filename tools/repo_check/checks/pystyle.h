#pragma once
// Batch R6-270 (MG-846): small inline helpers (namespace pyt, distinct from the py namespace of helpers/py_json.h) that reproduce the Python text and JSON semantics the five ported checks
// relied on (str.strip, str.split, repr, truthiness, numeric ==, universal-newline reads). Standard C++20 only.
// Python's Unicode rules for \s, \w and case folding are approximated with ASCII rules (the checked documents are
// ASCII; see the MG-846 plan, Known issues).
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "repo_check.h"

namespace mg::repo_check::pyt {

// Python str whitespace (ASCII part): space, \t, \n, \r, \v, \f and the separators \x1c..\x1f.
inline bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f' || (c >= '\x1c' && c <= '\x1f');
}
inline bool isDigit(char c) { return c >= '0' && c <= '9'; }
inline bool isAlpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
inline bool isAlnum(char c) { return isAlpha(c) || isDigit(c); }
// Python \w on UTF-8 bytes: ASCII letters, digits, underscore; non-ASCII bytes count as word characters (letters).
inline bool isWord(char c) { return isAlnum(c) || c == '_' || static_cast<unsigned char>(c) >= 0x80; }

inline std::string strip(std::string_view s) {
    std::size_t b = 0, e = s.size();
    while (b < e && isSpace(s[b])) ++b;
    while (e > b && isSpace(s[e - 1])) --e;
    return std::string(s.substr(b, e - b));
}
inline std::string rstrip(std::string_view s) {
    std::size_t e = s.size();
    while (e > 0 && isSpace(s[e - 1])) --e;
    return std::string(s.substr(0, e));
}
inline std::string stripChars(std::string_view s, std::string_view chars) {
    std::size_t b = 0, e = s.size();
    while (b < e && chars.find(s[b]) != std::string_view::npos) ++b;
    while (e > b && chars.find(s[e - 1]) != std::string_view::npos) --e;
    return std::string(s.substr(b, e - b));
}
// str.split(sep) with a one-character separator: always (count + 1) parts.
inline std::vector<std::string> split(std::string_view s, char sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i)
        if (i == s.size() || s[i] == sep) {
            out.emplace_back(s.substr(start, i - start));
            start = i + 1;
        }
    return out;
}
// str.split() without arguments.
inline std::vector<std::string> splitWs(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && isSpace(s[i])) ++i;
        std::size_t j = i;
        while (j < s.size() && !isSpace(s[j])) ++j;
        if (j > i) out.emplace_back(s.substr(i, j - i));
        i = j;
    }
    return out;
}
inline std::string join(const std::vector<std::string>& parts, std::string_view sep) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i) out += sep;
        out += parts[i];
    }
    return out;
}
inline bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
inline bool endsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.substr(s.size() - p.size()) == p;
}
inline std::string replaceAll(std::string s, std::string_view from, std::string_view to) {
    if (from.empty()) return s;
    std::size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}
inline std::string replaceFirst(std::string s, std::string_view from, std::string_view to) {
    const auto pos = s.find(from);
    if (pos != std::string::npos) s.replace(pos, from.size(), to);
    return s;
}
// "|".join(...)-style table cells: [c.strip() for c in line.strip().strip("|").split("|")].
inline std::vector<std::string> cells(std::string_view line) {
    std::vector<std::string> out;
    for (const auto& c : split(stripChars(strip(line), "|"), '|')) out.push_back(strip(c));
    return out;
}

// Path.read_text(encoding="utf-8"): universal newlines (CRLF and CR become LF).
inline std::optional<std::string> readText(const fs::path& p) {
    auto raw = ::mg::repo_check::readText(p);
    if (!raw) return std::nullopt;
    std::string out;
    out.reserve(raw->size());
    for (std::size_t i = 0; i < raw->size(); ++i) {
        const char c = (*raw)[i];
        if (c == '\r') {
            out.push_back('\n');
            if (i + 1 < raw->size() && (*raw)[i + 1] == '\n') ++i;
        } else {
            out.push_back(c);
        }
    }
    return out;
}
// Path.write_text(..., newline="\n").
inline bool writeText(const fs::path& p, std::string_view text) { return ::mg::repo_check::writeText(p, text); }

// text[:n] counted in code points of UTF-8 text.
inline std::string truncateCodepoints(std::string_view s, std::size_t n) {
    std::size_t count = 0, i = 0;
    while (i < s.size()) {
        if (count == n) break;
        const auto c = static_cast<unsigned char>(s[i]);
        std::size_t len = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 1;
        i += len;
        ++count;
    }
    return std::string(s.substr(0, std::min(i, s.size())));
}

// repr(str).
inline std::string repr(std::string_view s) {
    const bool hasSingle = s.find('\'') != std::string_view::npos;
    const bool hasDouble = s.find('"') != std::string_view::npos;
    const char q = (hasSingle && !hasDouble) ? '"' : '\'';
    std::string out(1, q);
    for (char ch : s) {
        const auto c = static_cast<unsigned char>(ch);
        if (ch == q || ch == '\\') {
            out.push_back('\\');
            out.push_back(ch);
        } else if (ch == '\n') {
            out += "\\n";
        } else if (ch == '\r') {
            out += "\\r";
        } else if (ch == '\t') {
            out += "\\t";
        } else if (c < 0x20 || c == 0x7f) {
            static const char* hex = "0123456789abcdef";
            out += "\\x";
            out.push_back(hex[c >> 4]);
            out.push_back(hex[c & 15]);
        } else {
            out.push_back(ch);
        }
    }
    out.push_back(q);
    return out;
}
// repr(list[str]).
inline std::string reprList(const std::vector<std::string>& items) {
    std::string out = "[";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i) out += ", ";
        out += repr(items[i]);
    }
    return out + "]";
}

// ---- JSON values with Python semantics ----

inline std::string floatRepr(double d) {
    if (std::isnan(d)) return "nan";
    if (std::isinf(d)) return d > 0 ? "inf" : "-inf";
    std::string s = mg::Json(d).dump();
    if (s.find_first_of(".eEn") == std::string::npos) s += ".0";
    return s;
}
inline std::string reprJson(const mg::Json& v);
// str(value) of a value json.loads produced (None for a missing key or null).
inline std::string str(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return "None";
        case mg::Json::Type::Bool: return v.asBool() ? "True" : "False";
        case mg::Json::Type::Int: return std::to_string(v.asInt());
        case mg::Json::Type::Double: return floatRepr(v.asDouble());
        case mg::Json::Type::String: return v.asString();
        default: return reprJson(v);
    }
}
inline std::string reprJson(const mg::Json& v) {
    if (v.isString()) return repr(v.asString());
    if (v.isArray()) {
        std::string out = "[";
        bool first = true;
        for (const auto& x : v.asArray()) {
            if (!first) out += ", ";
            first = false;
            out += reprJson(x);
        }
        return out + "]";
    }
    if (v.isObject()) {
        std::string out = "{";
        bool first = true;
        for (const auto& [k, x] : v.asObject()) {
            if (!first) out += ", ";
            first = false;
            out += repr(k) + ": " + reprJson(x);
        }
        return out + "}";
    }
    return str(v);
}
// bool(value).
inline bool truthy(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return false;
        case mg::Json::Type::Bool: return v.asBool();
        case mg::Json::Type::Int: return v.asInt() != 0;
        case mg::Json::Type::Double: return v.asDouble() != 0.0;
        case mg::Json::Type::String: return !v.asString().empty();
        default: return v.size() != 0;
    }
}
// isinstance(value, int) (bool included) / isinstance(value, (int, float)).
inline bool isInt(const mg::Json& v) { return v.isInt() || v.isBool(); }
inline bool isNumber(const mg::Json& v) { return v.isNumber() || v.isBool(); }
inline double number(const mg::Json& v) { return v.isBool() ? (v.asBool() ? 1.0 : 0.0) : v.asDouble(); }
// Python ==: numbers (bool included) compare by value, containers element-wise, otherwise type and value.
inline bool equal(const mg::Json& a, const mg::Json& b) {
    if (isNumber(a) && isNumber(b)) {
        if (isInt(a) && isInt(b)) {
            const auto ai = a.isBool() ? (a.asBool() ? 1 : 0) : a.asInt();
            const auto bi = b.isBool() ? (b.asBool() ? 1 : 0) : b.asInt();
            return ai == bi;
        }
        return number(a) == number(b);
    }
    if (a.type() != b.type()) return false;
    if (a.isArray()) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (!equal(a.asArray()[i], b.asArray()[i])) return false;
        return true;
    }
    if (a.isObject()) {
        if (a.size() != b.size()) return false;
        for (const auto& [k, x] : a.asObject()) {
            if (!b.contains(k)) return false;
            if (!equal(x, b[k])) return false;
        }
        return true;
    }
    return a == b;
}
// obj.get(key, default) for an object; any non-object yields the default.
inline const mg::Json& get(const mg::Json& obj, std::string_view key, const mg::Json& def) {
    if (obj.isObject() && obj.contains(key)) return obj[key];
    return def;
}
inline const mg::Json& nullJson() {
    static const mg::Json n;
    return n;
}
inline const mg::Json& emptyString() {
    static const mg::Json s(std::string{});
    return s;
}
inline const mg::Json& emptyArray() {
    static const mg::Json a = mg::Json::array();
    return a;
}
inline const mg::Json& emptyObject() {
    static const mg::Json o = mg::Json::object();
    return o;
}

}  // namespace mg::repo_check::pyt
