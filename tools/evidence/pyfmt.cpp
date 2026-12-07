// See pyfmt.h.
#include "pyfmt.h"

#include "canonjson.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace mgevidence {

namespace {

// Code point at s[i] (lenient: an invalid byte is returned as itself); n receives the byte length.
std::uint32_t codePoint(const std::string& s, std::size_t i, std::size_t& n) {
    const auto b = static_cast<unsigned char>(s[i]);
    auto c = [&](std::size_t k) { return static_cast<std::uint32_t>(static_cast<unsigned char>(s[i + k]) & 0x3F); };
    if (b < 0x80) { n = 1; return b; }
    if ((b & 0xE0) == 0xC0 && i + 1 < s.size()) { n = 2; return ((b & 0x1Fu) << 6) | c(1); }
    if ((b & 0xF0) == 0xE0 && i + 2 < s.size()) { n = 3; return ((b & 0x0Fu) << 12) | (c(1) << 6) | c(2); }
    if ((b & 0xF8) == 0xF0 && i + 3 < s.size()) { n = 4; return ((b & 0x07u) << 18) | (c(1) << 12) | (c(2) << 6) | c(3); }
    n = 1;
    return b;
}

// Python str.isspace() for one code point.
bool isSpace(std::uint32_t cp) {
    return (cp >= 0x09 && cp <= 0x0D) || (cp >= 0x1C && cp <= 0x20) || cp == 0x85 || cp == 0xA0 || cp == 0x1680 ||
           (cp >= 0x2000 && cp <= 0x200A) || cp == 0x2028 || cp == 0x2029 || cp == 0x202F || cp == 0x205F ||
           cp == 0x3000;
}

// Python str.isprintable() approximation for repr: controls and the separators above are escaped.
bool printable(std::uint32_t cp) {
    if (cp < 0x20 || cp == 0x7F) return false;
    if (cp >= 0x80 && cp < 0xA0) return false;
    if (cp == 0xA0 || cp == 0xAD || cp == 0x1680 || (cp >= 0x2000 && cp <= 0x200F) || (cp >= 0x2028 && cp <= 0x202F) ||
        (cp >= 0x205F && cp <= 0x206F) || cp == 0x3000 || cp == 0xFEFF)
        return false;
    if (cp >= 0xD800 && cp <= 0xDFFF) return false;
    return true;
}

}  // namespace

std::string pyReprStr(const std::string& s) {
    const char q = (s.find('\'') != std::string::npos && s.find('"') == std::string::npos) ? '"' : '\'';
    std::string out(1, q);
    for (std::size_t i = 0; i < s.size();) {
        std::size_t n = 1;
        const std::uint32_t cp = codePoint(s, i, n);
        char buf[16];
        if (cp == '\\') out += "\\\\";
        else if (cp == static_cast<unsigned char>(q)) out += std::string("\\") + q;
        else if (cp == '\n') out += "\\n";
        else if (cp == '\r') out += "\\r";
        else if (cp == '\t') out += "\\t";
        else if (printable(cp)) out.append(s, i, n);
        else {
            if (cp < 0x100) std::snprintf(buf, sizeof buf, "\\x%02x", static_cast<unsigned>(cp));
            else if (cp < 0x10000) std::snprintf(buf, sizeof buf, "\\u%04x", static_cast<unsigned>(cp));
            else std::snprintf(buf, sizeof buf, "\\U%08x", static_cast<unsigned>(cp));
            out += buf;
        }
        i += n;
    }
    return out + q;
}

std::string pyReprAll(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return "None";
        case mg::Json::Type::Bool: return v.asBool() ? "True" : "False";
        case mg::Json::Type::Int: return std::to_string(v.asInt());
        case mg::Json::Type::Double: {
            const double d = v.asDouble();
            if (std::isnan(d)) return "nan";
            if (std::isinf(d)) return d > 0 ? "inf" : "-inf";
            return pyFloatRepr(d);
        }
        case mg::Json::Type::String: return pyReprStr(v.asString());
        case mg::Json::Type::Array: {
            std::string out = "[";
            bool first = true;
            for (const auto& x : v.asArray()) {
                if (!first) out += ", ";
                first = false;
                out += pyReprAll(x);
            }
            return out + "]";
        }
        case mg::Json::Type::Object: {
            std::string out = "{";
            bool first = true;
            for (const auto& [k, x] : v.asObject()) {
                if (!first) out += ", ";
                first = false;
                out += pyReprStr(k) + ": " + pyReprAll(x);
            }
            return out + "}";
        }
    }
    return "None";
}

std::string pyStr(const mg::Json& v) { return v.isString() ? v.asString() : pyReprAll(v); }

std::string pyStrip(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e) {
        std::size_t n = 1;
        if (!isSpace(codePoint(s, b, n))) break;
        b += n;
    }
    while (e > b) {
        std::size_t k = e - 1;
        while (k > b && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80) --k;
        std::size_t n = 1;
        if (!isSpace(codePoint(s, k, n))) break;
        e = k;
    }
    return s.substr(b, e - b);
}

std::vector<std::string> pySplit(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    bool in = false;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t n = 1;
        const std::uint32_t cp = codePoint(s, i, n);
        if (isSpace(cp)) {
            if (in) out.push_back(cur);
            cur.clear();
            in = false;
        } else {
            cur.append(s, i, n);
            in = true;
        }
        i += n;
    }
    if (in) out.push_back(cur);
    return out;
}

std::string asciiLower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0 && s.size() >= p.size(); }
bool endsWith(const std::string& s, const std::string& x) {
    return s.size() >= x.size() && s.compare(s.size() - x.size(), x.size(), x) == 0;
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) return s;
    std::size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

std::string cell(const mg::Json& v) {
    if (v.isNull()) return "-";
    if (v.isArray()) {
        if (v.asArray().empty()) return "-";
        std::string out;
        bool first = true;
        for (const auto& x : v.asArray()) {
            if (!first) out += ", ";
            first = false;
            out += cell(x);
        }
        return out;
    }
    return replaceAll(pyStr(v), "|", "\\|");
}

double pyRound(double x, int places) {
    if (!std::isfinite(x)) return x;
    char buf[512];
    std::snprintf(buf, sizeof buf, "%.*f", places, x);
    return std::strtod(buf, nullptr);
}

bool pyEqual(const mg::Json& a, const mg::Json& b) {
    auto num = [](const mg::Json& v) { return v.isNumber() || v.isBool(); };
    auto val = [](const mg::Json& v) { return v.isBool() ? (v.asBool() ? 1.0 : 0.0) : v.asDouble(); };
    if (num(a) && num(b)) {
        if (a.isInt() && b.isInt()) return a.asInt() == b.asInt();
        return val(a) == val(b);
    }
    if (a.type() != b.type()) return false;
    if (a.isArray()) {
        const auto& x = a.asArray();
        const auto& y = b.asArray();
        if (x.size() != y.size()) return false;
        for (std::size_t i = 0; i < x.size(); ++i)
            if (!pyEqual(x[i], y[i])) return false;
        return true;
    }
    if (a.isObject()) {
        const auto& x = a.asObject();
        const auto& y = b.asObject();
        if (x.size() != y.size()) return false;
        for (auto i = x.begin(), j = y.begin(); i != x.end(); ++i, ++j)
            if (i->first != j->first || !pyEqual(i->second, j->second)) return false;
        return true;
    }
    return a == b;
}

std::string pyFormatG(double x, const char* spec) {
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
    char buf[512];
    std::snprintf(buf, sizeof buf, spec, x);
    return buf;
}

bool pyTruthy(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return false;
        case mg::Json::Type::Bool: return v.asBool();
        case mg::Json::Type::Int: return v.asInt() != 0;
        case mg::Json::Type::Double: return v.asDouble() != 0.0;
        case mg::Json::Type::String: return !v.asString().empty();
        case mg::Json::Type::Array: return !v.asArray().empty();
        case mg::Json::Type::Object: return !v.asObject().empty();
    }
    return false;
}

std::string pyTypeName(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return "NoneType";
        case mg::Json::Type::Bool: return "bool";
        case mg::Json::Type::Int: return "int";
        case mg::Json::Type::Double: return "float";
        case mg::Json::Type::String: return "str";
        case mg::Json::Type::Array: return "list";
        case mg::Json::Type::Object: return "dict";
    }
    return "object";
}

std::vector<std::string> pySplitlines(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t n = 1;
        const std::uint32_t cp = codePoint(s, i, n);
        const bool brk = cp == 0x0A || cp == 0x0D || cp == 0x0B || cp == 0x0C || (cp >= 0x1C && cp <= 0x1E) ||
                         cp == 0x85 || cp == 0x2028 || cp == 0x2029;
        if (brk) {
            out.push_back(cur);
            cur.clear();
            if (cp == 0x0D && i + 1 < s.size() && s[i + 1] == 0x0A) ++n;
        } else {
            cur.append(s, i, n);
        }
        i += n;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool validUtf8(std::string_view s) {
    for (std::size_t i = 0; i < s.size();) {
        const auto b = static_cast<unsigned char>(s[i]);
        std::size_t n = 0;
        std::uint32_t cp = 0;
        if (b < 0x80) {
            ++i;
            continue;
        }
        if (b >= 0xC2 && b <= 0xDF) { n = 1; cp = b & 0x1Fu; }
        else if (b >= 0xE0 && b <= 0xEF) { n = 2; cp = b & 0x0Fu; }
        else if (b >= 0xF0 && b <= 0xF4) { n = 3; cp = b & 0x07u; }
        else return false;
        if (i + n >= s.size()) return false;  // truncated sequence
        for (std::size_t k = 1; k <= n; ++k) {
            const auto c = static_cast<unsigned char>(s[i + k]);
            if ((c & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (c & 0x3Fu);
        }
        if ((n == 2 && (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF))) || (n == 3 && (cp < 0x10000 || cp > 0x10FFFF)))
            return false;
        i += n + 1;
    }
    return true;
}

std::optional<mg::Json> loadsBytes(std::string_view data) {
    if (data.size() >= 3 && data.substr(0, 3) == "\xEF\xBB\xBF") data.remove_prefix(3);
    return parseJson(data);
}

void raise(const std::string& type, const std::string& text) { throw PyError{type, text}; }

std::vector<mg::Json> pyIter(const mg::Json& v) {
    std::vector<mg::Json> out;
    if (v.isArray()) return v.asArray();
    if (v.isObject()) {
        for (const auto& kv : v.asObject()) out.emplace_back(kv.first);
        return out;
    }
    if (v.isString()) {
        const std::string s = v.asString();
        for (std::size_t i = 0; i < s.size();) {
            std::size_t n = 1;
            codePoint(s, i, n);
            out.emplace_back(s.substr(i, n));
            i += n;
        }
        return out;
    }
    raise("TypeError", "'" + pyTypeName(v) + "' object is not iterable");
}

const mg::Json& pyGet(const mg::Json& d, const char* key) {
    if (!d.isObject()) raise("AttributeError", "'" + pyTypeName(d) + "' object has no attribute 'get'");
    return d[key];
}

const mg::Json& pyItem(const mg::Json& d, const std::string& key) {
    if (d.isObject()) {
        if (!d.contains(key)) raise("KeyError", pyReprStr(key));
        return d[key];
    }
    if (d.isArray()) raise("TypeError", "list indices must be integers or slices, not str");
    if (d.isString()) raise("TypeError", "string indices must be integers, not 'str'");
    raise("TypeError", "'" + pyTypeName(d) + "' object is not subscriptable");
}

mg::Json pyIndex(const mg::Json& v, std::size_t i) {
    if (v.isArray()) {
        if (i >= v.asArray().size()) raise("IndexError", "list index out of range");
        return v.asArray()[i];
    }
    if (v.isString()) {
        const auto chars = pyIter(v);
        if (i >= chars.size()) raise("IndexError", "string index out of range");
        return chars[i];
    }
    if (v.isObject()) raise("KeyError", std::to_string(i));
    raise("TypeError", "'" + pyTypeName(v) + "' object is not subscriptable");
}

void hashable(const mg::Json& v) {
    if (v.isArray() || v.isObject()) raise("TypeError", "unhashable type: '" + pyTypeName(v) + "'");
}

}  // namespace mgevidence
