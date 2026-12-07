// See pyvalue.h.
#include "pyvalue.h"

#include "canonjson.h"

#include <cmath>
#include <cstdio>

namespace mgevidence::py {

namespace {

bool numeric(const mg::Json& v) { return v.isNumber() || v.isBool(); }
double num(const mg::Json& v) { return v.isBool() ? (v.asBool() ? 1.0 : 0.0) : v.asDouble(); }

std::string reprString(const std::string& s) {
    const char q = (s.find('\'') != std::string::npos && s.find('"') == std::string::npos) ? '"' : '\'';
    std::string out(1, q);
    for (char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (c == '\\') out += "\\\\";
        else if (c == q) out += std::string("\\") + q;
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (u < 0x20 || u == 0x7f) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", u);
            out += buf;
        } else out.push_back(c);
    }
    return out + q;
}

}  // namespace

std::string repr(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return "None";
        case mg::Json::Type::Bool: return v.asBool() ? "True" : "False";
        case mg::Json::Type::Int: return std::to_string(v.asInt());
        case mg::Json::Type::Double: return pyFloatRepr(v.asDouble());
        case mg::Json::Type::String: return reprString(v.asString());
        case mg::Json::Type::Array: {
            std::string s = "[";
            for (std::size_t i = 0; i < v.asArray().size(); ++i) s += (i ? ", " : "") + repr(v.asArray()[i]);
            return s + "]";
        }
        case mg::Json::Type::Object: {
            std::string s = "{";
            bool first = true;
            for (const auto& [k, x] : v.asObject()) {
                s += (first ? "" : ", ") + reprString(k) + ": " + repr(x);
                first = false;
            }
            return s + "}";
        }
    }
    return "None";
}

std::string str(const mg::Json& v) { return v.isString() ? v.asString() : repr(v); }

bool eq(const mg::Json& a, const mg::Json& b) {
    if (numeric(a) && numeric(b)) return num(a) == num(b);
    if (a.type() != b.type()) return false;
    if (a.isArray()) {
        if (a.asArray().size() != b.asArray().size()) return false;
        for (std::size_t i = 0; i < a.asArray().size(); ++i)
            if (!eq(a.asArray()[i], b.asArray()[i])) return false;
        return true;
    }
    if (a.isObject()) {
        if (a.asObject().size() != b.asObject().size()) return false;
        for (const auto& [k, x] : a.asObject()) {
            if (!b.contains(k) || !eq(x, b[k])) return false;
        }
        return true;
    }
    return a == b;
}

std::optional<bool> less(const mg::Json& a, const mg::Json& b) {
    if (numeric(a) && numeric(b)) return num(a) < num(b);
    if (a.isString() && b.isString()) return a.asString() < b.asString();
    if (a.isArray() && b.isArray()) {
        const auto& x = a.asArray();
        const auto& y = b.asArray();
        for (std::size_t i = 0; i < x.size() && i < y.size(); ++i) {
            if (eq(x[i], y[i])) continue;
            return less(x[i], y[i]);
        }
        return x.size() < y.size();
    }
    return std::nullopt;
}

std::optional<bool> contains(const mg::Json& container, const mg::Json& item) {
    if (container.isString()) {
        if (!item.isString()) return std::nullopt;
        return container.asString().find(item.asString()) != std::string::npos;
    }
    if (container.isArray()) {
        for (const auto& x : container.asArray())
            if (eq(x, item)) return true;
        return false;
    }
    if (container.isObject()) {
        if (item.isArray() || item.isObject()) return std::nullopt;  // unhashable
        return item.isString() && container.contains(item.asString());
    }
    return std::nullopt;
}

bool truthy(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return false;
        case mg::Json::Type::Bool: return v.asBool();
        case mg::Json::Type::Int: return v.asInt() != 0;
        case mg::Json::Type::Double: return v.asDouble() != 0.0;
        case mg::Json::Type::String: return !v.asString().empty();
        default: return v.size() > 0;
    }
}

bool isNumber(const mg::Json& v) { return v.isInt() || (v.type() == mg::Json::Type::Double && std::isfinite(v.asDouble())); }

}  // namespace mgevidence::py
