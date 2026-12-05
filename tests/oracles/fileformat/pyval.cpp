// Python-style values (MG-861, R6-286). Standard C++20 only; see pyval.h.
#include "pyval.h"

#include <charconv>
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace oracle {

bool pyEq(const Py& a, const Py& b) {
    if (a.isNumber() && b.isNumber()) {
        if (a.k != Py::K::Float && b.k != Py::K::Float) {
            std::int64_t x = a.k == Py::K::Bool ? (a.b ? 1 : 0) : a.i;
            std::int64_t y = b.k == Py::K::Bool ? (b.b ? 1 : 0) : b.i;
            return x == y;
        }
        return a.num() == b.num();
    }
    if (a.k != b.k) return false;
    switch (a.k) {
        case Py::K::None: return true;
        case Py::K::Str: return a.s == b.s;
        case Py::K::List:
        case Py::K::Tuple:
            if (a.items.size() != b.items.size()) return false;
            for (std::size_t n = 0; n < a.items.size(); ++n)
                if (!pyEq(a.items[n], b.items[n])) return false;
            return true;
        default: return false;
    }
}

namespace {

std::string floatRepr(double v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    // Python repr: shortest round-trip digits; exponent form when exp < -4 or exp >= 16.
    char buf[64];
    auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::scientific);
    std::string sci(buf, r.ptr);
    auto epos = sci.find('e');
    std::string mant = sci.substr(0, epos);
    int exp = std::stoi(sci.substr(epos + 1));
    std::string digits;
    bool neg = false;
    for (char c : mant) {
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
    if (exp < 0) {
        out += "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
        return out;
    }
    std::size_t intLen = static_cast<std::size_t>(exp) + 1;
    if (digits.size() <= intLen) {
        out += digits + std::string(intLen - digits.size(), '0') + ".0";
    } else {
        out += digits.substr(0, intLen) + "." + digits.substr(intLen);
    }
    return out;
}

std::string strRepr(const std::string& s) {
    bool hasSingle = s.find('\'') != std::string::npos, hasDouble = s.find('"') != std::string::npos;
    char q = (hasSingle && !hasDouble) ? '"' : '\'';
    std::string out(1, q);
    for (unsigned char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == static_cast<unsigned char>(q)) { out += '\\'; out += static_cast<char>(c); }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20 || c == 0x7F) {
            char b[8];
            std::snprintf(b, sizeof b, "\\x%02x", c);
            out += b;
        } else out += static_cast<char>(c);
    }
    out += q;
    return out;
}

}  // namespace

std::string pyRepr(const Py& v) {
    switch (v.k) {
        case Py::K::None: return "None";
        case Py::K::Bool: return v.b ? "True" : "False";
        case Py::K::Int: return std::to_string(v.i);
        case Py::K::Float: return floatRepr(v.f);
        case Py::K::Str: return strRepr(v.s);
        case Py::K::List:
        case Py::K::Tuple: {
            std::string out = v.k == Py::K::List ? "[" : "(";
            for (std::size_t n = 0; n < v.items.size(); ++n) {
                if (n) out += ", ";
                out += pyRepr(v.items[n]);
            }
            if (v.k == Py::K::Tuple && v.items.size() == 1) out += ",";
            out += v.k == Py::K::List ? "]" : ")";
            return out;
        }
    }
    return "?";
}

Py fromJson(const JValue& v) {
    switch (v.kind) {
        case JValue::Kind::Null: return Py::none();
        case JValue::Kind::Bool: return Py::boolean(v.b);
        case JValue::Kind::Number:
            return v.isInt ? Py::integer(static_cast<std::int64_t>(v.num)) : Py::real(v.num);
        case JValue::Kind::String: return Py::str(v.str);
        case JValue::Kind::Array: {
            std::vector<Py> items;
            for (const auto& e : v.arr) items.push_back(fromJson(e));
            return Py::list(std::move(items));
        }
        case JValue::Kind::Object: break;
    }
    throw std::runtime_error("JSON object has no Python value form here");
}

}  // namespace oracle
