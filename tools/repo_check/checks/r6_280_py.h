#pragma once
// Python-faithful values for the checks of batch R6-280 (MG-862): metric-validity-table, role-toolsets-doc,
// daw-reaper-reports and daw-ableton-reports print values exactly as the Python scripts they replace did (int vs
// float, repr of lists, tuples and strings, format(x, '.6f'), round(x, 6), json.dumps(indent=2, sort_keys=True)).
// Header-only and batch-local so parallel porting batches share no file; standard C++20 only.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::repo_check::r6_280 {

struct V {
    enum class K { None, Bool, Int, Float, Str, List, Tuple, Dict };
    K k = K::None;
    bool b = false;
    std::int64_t i = 0;
    double f = 0.0;
    std::string s;
    std::vector<V> items;                         // List, Tuple
    std::vector<std::pair<std::string, V>> dict;  // Dict (string keys; dumped with sorted keys)

    // Special members declared here and defaulted after the class: left implicit, clang with libstdc++ 13 defines them
    // while std::pair<std::string, V> is still being instantiated and rejects the incomplete pair (fix round F1).
    V();
    V(const V&);
    V(V&&) noexcept;
    V& operator=(const V&);
    V& operator=(V&&) noexcept;
    ~V();

    bool isNone() const { return k == K::None; }
    bool isNumber() const { return k == K::Bool || k == K::Int || k == K::Float; }
    bool isSeq() const { return k == K::List || k == K::Tuple; }
    double num() const { return k == K::Bool ? (b ? 1.0 : 0.0) : k == K::Int ? static_cast<double>(i) : f; }
    // dict.get(key) / d[key]: None when missing or not a dict
    const V& get(std::string_view key) const;
    bool has(std::string_view key) const;
    void set(const std::string& key, V v);
};

inline V::V() = default;
inline V::V(const V&) = default;
inline V::V(V&&) noexcept = default;
inline V& V::operator=(const V&) = default;
inline V& V::operator=(V&&) noexcept = default;
inline V::~V() = default;
inline const V& V::get(std::string_view key) const {
    static const V none;
    if (k != K::Dict) return none;
    for (const auto& [name, v] : dict)
        if (name == key) return v;
    return none;
}
inline bool V::has(std::string_view key) const {
    if (k != K::Dict) return false;
    for (const auto& kv : dict)
        if (kv.first == key) return true;
    return false;
}
inline void V::set(const std::string& key, V v) {
    for (auto& kv : dict)
        if (kv.first == key) {
            kv.second = std::move(v);
            return;
        }
    dict.emplace_back(key, std::move(v));
}

inline V none() { return {}; }
inline V boolean(bool x) { V v; v.k = V::K::Bool; v.b = x; return v; }
inline V integer(std::int64_t x) { V v; v.k = V::K::Int; v.i = x; return v; }
inline V real(double x) { V v; v.k = V::K::Float; v.f = x; return v; }
inline V str(std::string x) { V v; v.k = V::K::Str; v.s = std::move(x); return v; }
inline V list(std::vector<V> x = {}) { V v; v.k = V::K::List; v.items = std::move(x); return v; }
inline V tuple(std::vector<V> x) { V v; v.k = V::K::Tuple; v.items = std::move(x); return v; }
inline V dict() { V v; v.k = V::K::Dict; return v; }

// json.loads semantics: integer tokens int, other numbers float, objects dicts (keys sorted, as mg::Json keeps them).
inline V fromJson(const mg::Json& j) {
    switch (j.type()) {
        case mg::Json::Type::Null: return none();
        case mg::Json::Type::Bool: return boolean(j.asBool());
        case mg::Json::Type::Int: return integer(j.asInt());
        case mg::Json::Type::Double: return real(j.asDouble());
        case mg::Json::Type::String: return str(j.asString());
        case mg::Json::Type::Array: {
            V v = list();
            for (const auto& e : j.asArray()) v.items.push_back(fromJson(e));
            return v;
        }
        case mg::Json::Type::Object: {
            V v = dict();
            for (const auto& [key, e] : j.asObject()) v.dict.emplace_back(key, fromJson(e));
            return v;
        }
    }
    return none();
}

inline bool truthy(const V& v) {
    switch (v.k) {
        case V::K::None: return false;
        case V::K::Bool: return v.b;
        case V::K::Int: return v.i != 0;
        case V::K::Float: return v.f != 0.0;
        case V::K::Str: return !v.s.empty();
        case V::K::List:
        case V::K::Tuple: return !v.items.empty();
        case V::K::Dict: return !v.dict.empty();
    }
    return false;
}

// Python ==: numbers compare across int/float/bool; list != tuple.
inline bool eq(const V& a, const V& b) {
    if (a.isNumber() && b.isNumber()) {
        if (a.k != V::K::Float && b.k != V::K::Float)
            return (a.k == V::K::Bool ? std::int64_t(a.b) : a.i) == (b.k == V::K::Bool ? std::int64_t(b.b) : b.i);
        return a.num() == b.num();
    }
    if (a.k != b.k) return false;
    switch (a.k) {
        case V::K::None: return true;
        case V::K::Str: return a.s == b.s;
        case V::K::List:
        case V::K::Tuple:
            if (a.items.size() != b.items.size()) return false;
            for (std::size_t n = 0; n < a.items.size(); ++n)
                if (!eq(a.items[n], b.items[n])) return false;
            return true;
        case V::K::Dict:
            if (a.dict.size() != b.dict.size()) return false;
            for (const auto& [key, v] : a.dict)
                if (!b.has(key) || !eq(v, b.get(key))) return false;
            return true;
        default: return false;
    }
}

// Python <: numbers, strings (code point order equals UTF-8 byte order), sequences lexicographically.
inline bool lt(const V& a, const V& b) {
    if (a.isNumber() && b.isNumber()) {
        if (a.k != V::K::Float && b.k != V::K::Float)
            return (a.k == V::K::Bool ? std::int64_t(a.b) : a.i) < (b.k == V::K::Bool ? std::int64_t(b.b) : b.i);
        return a.num() < b.num();
    }
    if (a.k == V::K::Str && b.k == V::K::Str) return a.s < b.s;
    if (a.isSeq() && b.isSeq()) {
        const std::size_t n = std::min(a.items.size(), b.items.size());
        for (std::size_t x = 0; x < n; ++x)
            if (!eq(a.items[x], b.items[x])) return lt(a.items[x], b.items[x]);
        return a.items.size() < b.items.size();
    }
    return false;  // unorderable in Python (TypeError); never reached by these checks
}

inline void sortPy(std::vector<V>& v) { std::stable_sort(v.begin(), v.end(), [](const V& a, const V& b) { return lt(a, b); }); }
inline const V& minPy(const V& a, const V& b) { return lt(b, a) ? b : a; }  // min(a, b) keeps a on ties
inline const V& maxPy(const V& a, const V& b) { return lt(a, b) ? b : a; }  // max(a, b) keeps a on ties
inline V add(const V& a, const V& b) {
    if (a.k != V::K::Float && b.k != V::K::Float) return integer((a.k == V::K::Bool ? a.b : a.i) + (b.k == V::K::Bool ? b.b : b.i));
    return real(a.num() + b.num());
}

// float.__repr__: shortest round-trip digits, exponent form when the exponent is < -4 or >= 16.
inline std::string floatRepr(double v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::scientific);
    const std::string sci(buf, r.ptr);
    const auto epos = sci.find('e');
    const int exp = std::stoi(sci.substr(epos + 1));
    std::string digits;
    bool neg = false;
    for (char c : sci.substr(0, epos)) {
        if (c == '-') neg = true;
        else if (c != '.') digits += c;
    }
    std::string out = neg ? "-" : "";
    if (exp < -4 || exp >= 16) {
        out += digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        char e[16];
        std::snprintf(e, sizeof e, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
        return out + e;
    }
    if (exp < 0) return out + "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
    const std::size_t intLen = static_cast<std::size_t>(exp) + 1;
    if (digits.size() <= intLen) return out + digits + std::string(intLen - digits.size(), '0') + ".0";
    return out + digits.substr(0, intLen) + "." + digits.substr(intLen);
}

// format(x, '.Nf'): exact decimal rounding (std::to_chars fixed is correctly rounded, as CPython's dtoa).
inline std::string fixed(double v, int prec) {
    char buf[512];
    const auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::fixed, prec);
    return std::string(buf, r.ptr);
}

// round(x, n) on a float: the correctly rounded decimal, parsed back; ints are returned unchanged.
inline V roundTo(const V& v, int n) {
    if (v.k != V::K::Float) return v;
    if (!std::isfinite(v.f)) return v;
    const std::string s = fixed(v.f, n);
    double out = 0.0;
    std::from_chars(s.data(), s.data() + s.size(), out);
    return real(out);
}
// int(round(x)): half to even; ints unchanged.
inline V roundInt(const V& v) {
    if (v.k != V::K::Float) return v.k == V::K::Bool ? integer(v.b) : v;
    return integer(static_cast<std::int64_t>(std::nearbyint(v.f)));
}

namespace detail {
inline char32_t nextCp(std::string_view s, std::size_t& i) {
    const unsigned char c = static_cast<unsigned char>(s[i]);
    int len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
    if (i + len > s.size()) len = 1;
    char32_t cp = len == 1 ? c : len == 2 ? (c & 0x1F) : len == 3 ? (c & 0x0F) : (c & 0x07);
    for (int n = 1; n < len; ++n) cp = (cp << 6) | (static_cast<unsigned char>(s[i + n]) & 0x3F);
    i += len;
    return cp;
}
inline std::string hex(unsigned v, int width) {
    static const char* d = "0123456789abcdef";
    std::string out(static_cast<std::size_t>(width), '0');
    for (int n = width - 1; n >= 0; --n, v >>= 4) out[static_cast<std::size_t>(n)] = d[v & 0xF];
    return out;
}
}  // namespace detail

// repr(str): Python's quote choice and escapes (control and C1 characters as \xNN; other text kept).
inline std::string strRepr(std::string_view s) {
    const bool hasSingle = s.find('\'') != std::string_view::npos, hasDouble = s.find('"') != std::string_view::npos;
    const char q = (hasSingle && !hasDouble) ? '"' : '\'';
    std::string out(1, q);
    for (std::size_t i = 0; i < s.size();) {
        const std::size_t start = i;
        const char32_t cp = detail::nextCp(s, i);
        if (cp == '\\') out += "\\\\";
        else if (cp == static_cast<char32_t>(q)) { out += '\\'; out += q; }
        else if (cp == '\n') out += "\\n";
        else if (cp == '\r') out += "\\r";
        else if (cp == '\t') out += "\\t";
        else if (cp < 0x20 || (cp >= 0x7F && cp <= 0xA0) || cp == 0xAD) out += "\\x" + detail::hex(static_cast<unsigned>(cp), 2);
        else out.append(s.substr(start, i - start));
    }
    out += q;
    return out;
}

inline std::string repr(const V& v);
inline std::string toStr(const V& v) { return v.k == V::K::Str ? v.s : repr(v); }  // str()
inline std::string repr(const V& v) {
    switch (v.k) {
        case V::K::None: return "None";
        case V::K::Bool: return v.b ? "True" : "False";
        case V::K::Int: return std::to_string(v.i);
        case V::K::Float: return floatRepr(v.f);
        case V::K::Str: return strRepr(v.s);
        case V::K::List:
        case V::K::Tuple: {
            std::string out = v.k == V::K::List ? "[" : "(";
            for (std::size_t n = 0; n < v.items.size(); ++n) {
                if (n) out += ", ";
                out += repr(v.items[n]);
            }
            if (v.k == V::K::Tuple && v.items.size() == 1) out += ",";
            return out + (v.k == V::K::List ? "]" : ")");
        }
        case V::K::Dict: {
            std::string out = "{";
            for (std::size_t n = 0; n < v.dict.size(); ++n) {
                if (n) out += ", ";
                out += strRepr(v.dict[n].first) + ": " + repr(v.dict[n].second);
            }
            return out + "}";
        }
    }
    return "";
}

// json.dumps string with ensure_ascii=True.
inline std::string jsonString(std::string_view s) {
    std::string out = "\"";
    for (std::size_t i = 0; i < s.size();) {
        const char32_t cp = detail::nextCp(s, i);
        switch (cp) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (cp < 0x20 || cp >= 0x7F) {
                    if (cp >= 0x10000) {
                        const char32_t c = cp - 0x10000;
                        out += "\\u" + detail::hex(static_cast<unsigned>(0xD800 + (c >> 10)), 4);
                        out += "\\u" + detail::hex(static_cast<unsigned>(0xDC00 + (c & 0x3FF)), 4);
                    } else {
                        out += "\\u" + detail::hex(static_cast<unsigned>(cp), 4);
                    }
                } else {
                    out += static_cast<char>(cp);
                }
        }
    }
    return out + "\"";
}

// json.dumps(v, indent=2, sort_keys=True) (tuples dump as lists).
inline void dumpTo(const V& v, std::string& out, int level) {
    const std::string pad(static_cast<std::size_t>(2 * (level + 1)), ' '), close(static_cast<std::size_t>(2 * level), ' ');
    switch (v.k) {
        case V::K::None: out += "null"; return;
        case V::K::Bool: out += v.b ? "true" : "false"; return;
        case V::K::Int: out += std::to_string(v.i); return;
        case V::K::Float:
            out += std::isnan(v.f) ? "NaN" : std::isinf(v.f) ? (v.f > 0 ? "Infinity" : "-Infinity") : floatRepr(v.f);
            return;
        case V::K::Str: out += jsonString(v.s); return;
        case V::K::List:
        case V::K::Tuple:
            if (v.items.empty()) { out += "[]"; return; }
            out += "[\n";
            for (std::size_t n = 0; n < v.items.size(); ++n) {
                if (n) out += ",\n";
                out += pad;
                dumpTo(v.items[n], out, level + 1);
            }
            out += "\n" + close + "]";
            return;
        case V::K::Dict: {
            if (v.dict.empty()) { out += "{}"; return; }
            std::vector<const std::pair<std::string, V>*> kv;
            for (const auto& p : v.dict) kv.push_back(&p);
            std::stable_sort(kv.begin(), kv.end(), [](auto* a, auto* b) { return a->first < b->first; });
            out += "{\n";
            for (std::size_t n = 0; n < kv.size(); ++n) {
                if (n) out += ",\n";
                out += pad + jsonString(kv[n]->first) + ": ";
                dumpTo(kv[n]->second, out, level + 1);
            }
            out += "\n" + close + "}";
            return;
        }
    }
}
inline std::string dumps(const V& v) {
    std::string out;
    dumpTo(v, out, 0);
    return out;
}

// Python str.join on already-converted parts.
inline std::string join(const std::vector<std::string>& parts, std::string_view sep) {
    std::string out;
    for (std::size_t n = 0; n < parts.size(); ++n) {
        if (n) out += sep;
        out += parts[n];
    }
    return out;
}

// Text read with Python's universal newlines (read_text): CRLF and CR become LF.
inline std::string universalNewlines(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r') {
            out += '\n';
            if (i + 1 < s.size() && s[i + 1] == '\n') ++i;
        } else {
            out += s[i];
        }
    }
    return out;
}

// Python int(x) for a JSON value (int, float truncated, numeric string); def when unusable.
inline std::int64_t toInt(const V& v, std::int64_t def) {
    if (v.k == V::K::Int) return v.i;
    if (v.k == V::K::Bool) return v.b;
    if (v.k == V::K::Float) return static_cast<std::int64_t>(v.f);
    if (v.k == V::K::Str) {
        std::int64_t out = def;
        const std::string t = [&] {
            std::size_t a = 0, b = v.s.size();
            while (a < b && (v.s[a] == ' ' || v.s[a] == '\t')) ++a;
            while (b > a && (v.s[b - 1] == ' ' || v.s[b - 1] == '\t' || v.s[b - 1] == '\n')) --b;
            return v.s.substr(a, b - a);
        }();
        const char* first = t.data() + (t.size() && t[0] == '+' ? 1 : 0);
        std::from_chars(first, t.data() + t.size(), out);
        return out;
    }
    return def;
}

}  // namespace mg::repo_check::r6_280
