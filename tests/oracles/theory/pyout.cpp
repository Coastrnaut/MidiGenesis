// Python-compatible output of mg_oracle_theory (MG-1049). Standard C++20 only.
#include "pyout.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <system_error>

namespace th {

PV PV::null() { return PV{}; }
PV PV::boolean(bool v) { PV p; p.kind = Kind::Bool; p.b = v; return p; }
PV PV::integer(std::int64_t v) { PV p; p.kind = Kind::Int; p.i = v; return p; }
PV PV::real(double v) { PV p; p.kind = Kind::Float; p.f = v; return p; }
PV PV::str(const std::string& v) { PV p; p.kind = Kind::Str; p.s = v; return p; }
PV PV::array(std::vector<PV> v) { PV p; p.kind = Kind::Arr; p.arr = std::move(v); return p; }
PV PV::object() { PV p; p.kind = Kind::Obj; return p; }

PV& PV::set(const std::string& key, PV v) {
    for (auto& [k, x] : obj)
        if (k == key) { x = std::move(v); return x; }
    obj.emplace_back(key, std::move(v));
    return obj.back().second;
}

const PV* PV::get(const std::string& key) const {
    for (const auto& [k, x] : obj)
        if (k == key) return &x;
    return nullptr;
}

PV* PV::get(const std::string& key) {
    for (auto& [k, x] : obj)
        if (k == key) return &x;
    return nullptr;
}

std::string floatRepr(double v) {
    if (std::isnan(v)) return "NaN";
    if (std::isinf(v)) return v > 0 ? "Infinity" : "-Infinity";
    if (v == 0.0) return std::signbit(v) ? "-0.0" : "0.0";
    // Shortest round-trip digits in scientific form "d.ddde+XX".
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::scientific);
    if (res.ec != std::errc()) throw std::runtime_error("float format failed");
    std::string sci(buf, res.ptr);
    std::string sign;
    if (sci[0] == '-') { sign = "-"; sci.erase(0, 1); }
    const std::size_t e = sci.find('e');
    std::string digits = sci.substr(0, e);
    digits.erase(std::remove(digits.begin(), digits.end(), '.'), digits.end());
    const int exp10 = std::stoi(sci.substr(e + 1));
    const int decpt = exp10 + 1;  // position of the decimal point after the first digit group
    std::string out;
    if (decpt > -4 && decpt <= 16) {
        if (decpt <= 0) {
            out = "0." + std::string(static_cast<std::size_t>(-decpt), '0') + digits;
        } else if (static_cast<std::size_t>(decpt) >= digits.size()) {
            out = digits + std::string(static_cast<std::size_t>(decpt) - digits.size(), '0') + ".0";
        } else {
            out = digits.substr(0, static_cast<std::size_t>(decpt)) + "." + digits.substr(static_cast<std::size_t>(decpt));
        }
    } else {
        out = digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        const int x = decpt - 1;
        char eb[16];
        std::snprintf(eb, sizeof eb, "e%c%02d", x < 0 ? '-' : '+', x < 0 ? -x : x);
        out += eb;
    }
    return sign + out;
}

double round12(double v) {
    if (!std::isfinite(v)) return v;
    // Correctly rounded fixed notation with 12 decimals (round half to even on the exact binary value), read back.
    char buf[512];
    auto res = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::fixed, 12);
    if (res.ec != std::errc()) throw std::runtime_error("round format failed");
    double out = 0.0;
    auto back = std::from_chars(buf, res.ptr, out);
    if (back.ec != std::errc()) throw std::runtime_error("round parse failed");
    return out;
}

double pySum(const std::vector<double>& values) {
    double result = 0.0, c = 0.0;
    for (double x : values) {
        const double t = result + x;
        if (std::fabs(result) >= std::fabs(x)) c += (result - t) + x;
        else c += (x - t) + result;
        result = t;
    }
    if (c != 0.0 && std::isfinite(c)) result += c;
    return result;
}

namespace {

void escapeString(const std::string& s, std::string& out) {
    static const char* hex = "0123456789abcdef";
    auto u4 = [&](unsigned cp) {
        out += "\\u";
        for (int sh = 12; sh >= 0; sh -= 4) out += hex[(cp >> sh) & 0xF];
    };
    out += '"';
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        unsigned cp = c;
        std::size_t len = 1;
        if (c >= 0xF0) { cp = c & 0x07u; len = 4; }
        else if (c >= 0xE0) { cp = c & 0x0Fu; len = 3; }
        else if (c >= 0xC0) { cp = c & 0x1Fu; len = 2; }
        for (std::size_t k = 1; k < len && i + k < s.size(); ++k)
            cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3Fu);
        i += len;
        if (cp == '"') out += "\\\"";
        else if (cp == '\\') out += "\\\\";
        else if (cp == '\n') out += "\\n";
        else if (cp == '\r') out += "\\r";
        else if (cp == '\t') out += "\\t";
        else if (cp == '\b') out += "\\b";
        else if (cp == '\f') out += "\\f";
        else if (cp >= 0x20 && cp <= 0x7E) out += static_cast<char>(cp);
        else if (cp >= 0x10000) {
            const unsigned v = cp - 0x10000;
            u4(0xD800 + (v >> 10));
            u4(0xDC00 + (v & 0x3FF));
        } else {
            u4(cp);
        }
    }
    out += '"';
}

void dumpTo(const PV& v, std::string& out) {
    switch (v.kind) {
    case PV::Kind::Null: out += "null"; return;
    case PV::Kind::Bool: out += v.b ? "true" : "false"; return;
    case PV::Kind::Int: out += std::to_string(v.i); return;
    case PV::Kind::Float: out += floatRepr(v.f); return;
    case PV::Kind::Str: escapeString(v.s, out); return;
    case PV::Kind::Arr:
        out += '[';
        for (std::size_t k = 0; k < v.arr.size(); ++k) {
            if (k) out += ',';
            dumpTo(v.arr[k], out);
        }
        out += ']';
        return;
    case PV::Kind::Obj: {
        std::vector<const std::pair<std::string, PV>*> items;
        for (const auto& kv : v.obj) items.push_back(&kv);
        std::sort(items.begin(), items.end(), [](auto* a, auto* b) { return a->first < b->first; });
        out += '{';
        for (std::size_t k = 0; k < items.size(); ++k) {
            if (k) out += ',';
            escapeString(items[k]->first, out);
            out += ':';
            dumpTo(items[k]->second, out);
        }
        out += '}';
        return;
    }
    }
}

}  // namespace

std::string dumps(const PV& v) {
    std::string out;
    dumpTo(v, out);
    return out;
}

}  // namespace th
