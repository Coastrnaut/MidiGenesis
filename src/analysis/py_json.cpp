// MG-927: see include/midigenesis/analysis/py_json.h.
#include "midigenesis/analysis/py_json.h"

#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <system_error>

namespace mg::analysis::pyjson {

std::string repr(double x) {
    if (std::isnan(x)) return "NaN";
    if (std::isinf(x)) return x > 0 ? "Infinity" : "-Infinity";
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::scientific);
    std::string s(buf, res.ptr);  // [-]d[.ddd]e[+-]XX
    std::string sign;
    if (!s.empty() && s[0] == '-') {
        sign = "-";
        s.erase(0, 1);
    }
    const auto e = s.find('e');
    std::string mant = s.substr(0, e);
    const int exp = std::atoi(s.c_str() + e + 1);
    std::string digits;
    for (char c : mant)
        if (c != '.') digits.push_back(c);
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    if (exp >= -4 && exp < 16) {
        std::string out;
        if (exp < 0) {
            out = "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
        } else {
            const std::size_t intLen = static_cast<std::size_t>(exp) + 1;
            if (digits.size() <= intLen) {
                out = digits + std::string(intLen - digits.size(), '0') + ".0";
            } else {
                out = digits.substr(0, intLen) + "." + digits.substr(intLen);
            }
        }
        return sign + out;
    }
    std::string out = digits.substr(0, 1);
    if (digits.size() > 1) out += "." + digits.substr(1);
    char eb[16];
    std::snprintf(eb, sizeof eb, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
    return sign + out + eb;
}

namespace {

void escape(std::string& out, const std::string& s) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char b[8];
                    std::snprintf(b, sizeof b, "\\u%04x", c);
                    out += b;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out.push_back('"');
}

void dumpTo(std::string& out, const Json& v, int indent, int level) {
    auto nl = [&](int lvl) {
        out.push_back('\n');
        out.append(static_cast<std::size_t>(indent * lvl), ' ');
    };
    switch (v.type()) {
        case Json::Type::Null: out += "null"; break;
        case Json::Type::Bool: out += v.asBool() ? "true" : "false"; break;
        case Json::Type::Int: out += std::to_string(v.asInt()); break;
        case Json::Type::Double: out += repr(v.asDouble()); break;
        case Json::Type::String: escape(out, v.asString()); break;
        case Json::Type::Array: {
            const auto& a = v.asArray();
            if (a.empty()) {
                out += "[]";
                break;
            }
            out.push_back('[');
            for (std::size_t i = 0; i < a.size(); ++i) {
                if (i) out += indent >= 0 ? "," : ", ";
                if (indent >= 0) nl(level + 1);
                dumpTo(out, a[i], indent, level + 1);
            }
            if (indent >= 0) nl(level);
            out.push_back(']');
            break;
        }
        case Json::Type::Object: {
            const auto& o = v.asObject();
            if (o.empty()) {
                out += "{}";
                break;
            }
            out.push_back('{');
            bool first = true;
            for (const auto& [k, x] : o) {
                if (!first) out += indent >= 0 ? "," : ", ";
                first = false;
                if (indent >= 0) nl(level + 1);
                escape(out, k);
                out += ": ";
                dumpTo(out, x, indent, level + 1);
            }
            if (indent >= 0) nl(level);
            out.push_back('}');
            break;
        }
    }
}

// Minimal scanner over JSON text: skips one value starting at i (whitespace first); returns the index after it.
std::size_t skipWs(std::string_view t, std::size_t i) {
    while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\n' || t[i] == '\r')) ++i;
    return i;
}
std::size_t skipString(std::string_view t, std::size_t i, std::string* value) {
    ++i;  // opening quote
    while (i < t.size() && t[i] != '"') {
        if (t[i] == '\\') {
            if (value) value->push_back(t[i]);
            ++i;
        }
        if (i < t.size() && value) value->push_back(t[i]);
        ++i;
    }
    return i + 1;
}
std::size_t skipValue(std::string_view t, std::size_t i) {
    i = skipWs(t, i);
    if (i >= t.size()) return i;
    if (t[i] == '"') return skipString(t, i, nullptr);
    if (t[i] == '{' || t[i] == '[') {
        int depth = 0;
        while (i < t.size()) {
            if (t[i] == '"') {
                i = skipString(t, i, nullptr);
                continue;
            }
            if (t[i] == '{' || t[i] == '[') ++depth;
            if (t[i] == '}' || t[i] == ']') {
                --depth;
                if (depth == 0) return i + 1;
            }
            ++i;
        }
        return i;
    }
    while (i < t.size() && t[i] != ',' && t[i] != '}' && t[i] != ']') ++i;
    return i;
}
// Member names of the object starting at i ('{'); calls back with (name, value start).
template <class F>
void members(std::string_view t, std::size_t i, F&& f) {
    i = skipWs(t, i);
    if (i >= t.size() || t[i] != '{') return;
    ++i;
    while (true) {
        i = skipWs(t, i);
        if (i >= t.size() || t[i] == '}') return;
        if (t[i] != '"') return;
        std::string name;
        i = skipString(t, i, &name);
        i = skipWs(t, i);
        if (i >= t.size() || t[i] != ':') return;
        ++i;
        const std::size_t vs = skipWs(t, i);
        f(name, vs);
        i = skipWs(t, skipValue(t, vs));
        if (i < t.size() && t[i] == ',') ++i;
    }
}

}  // namespace

std::string dumps(const Json& v, int indent) {
    std::string out;
    dumpTo(out, v, indent, 0);
    return out;
}

std::string fixed(double x, int precision) {
    char buf[512];
    auto res = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::fixed, precision);
    return std::string(buf, res.ptr);
}

double round(double x, int ndigits) {
    const std::string s = fixed(x, ndigits);
    double out = 0.0;
    std::from_chars(s.data(), s.data() + s.size(), out);
    return out;
}

std::string str(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return "None";
        case Json::Type::Bool: return v.asBool() ? "True" : "False";
        case Json::Type::Int: return std::to_string(v.asInt());
        case Json::Type::Double: return repr(v.asDouble());
        case Json::Type::String: return v.asString();
        default: return dumps(v);
    }
}

std::vector<std::string> objectKeyOrder(std::string_view text, std::string_view key) {
    std::vector<std::string> out;
    std::size_t at = std::string_view::npos;
    members(text, 0, [&](const std::string& name, std::size_t vs) {
        if (name == key && at == std::string_view::npos) at = vs;
    });
    if (at == std::string_view::npos) return out;
    members(text, at, [&](const std::string& name, std::size_t) { out.push_back(name); });
    return out;
}

std::string lf(std::string_view bytes) {
    std::string out;
    out.reserve(bytes.size());
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (bytes[i] == '\r' && i + 1 < bytes.size() && bytes[i + 1] == '\n') continue;
        out.push_back(bytes[i]);
    }
    return out;
}

}  // namespace mg::analysis::pyjson
