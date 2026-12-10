// Canonical JSON output of mg_oracle_stats_methods (MG-1047). Standard C++20 only.
#include "out.h"

#include <charconv>
#include <cmath>
#include <system_error>

namespace sm {

Field num(double v) { Field f; f.kind = Field::Kind::Number; f.num = v; return f; }
Field integer(std::int64_t v) { Field f; f.kind = Field::Kind::Integer; f.integer = v; return f; }
Field text(const std::string& v) { Field f; f.kind = Field::Kind::Text; f.text = v; return f; }
Field list(const std::vector<double>& v) { Field f; f.kind = Field::Kind::List; f.list = v; return f; }
Field null() { return Field{}; }

std::string formatNumber(double v) {
    if (!std::isfinite(v)) return "null";
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, v);
    if (res.ec != std::errc()) throw std::runtime_error("number format failed");
    std::string s(buf, res.ptr);
    if (s.find_first_of(".eEn") == std::string::npos) s += ".0";
    return s;
}

std::string quote(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') {
            o += '\\';
            o += c;
        } else if (c == '\n') {
            o += "\\n";
        } else {
            o += c;
        }
    }
    return o + "\"";
}

std::string fieldJson(const Field& f) {
    switch (f.kind) {
    case Field::Kind::Number: return formatNumber(f.num);
    case Field::Kind::Integer: return std::to_string(f.integer);
    case Field::Kind::Text: return quote(f.text);
    case Field::Kind::List: {
        std::string o = "[";
        for (std::size_t i = 0; i < f.list.size(); ++i) o += (i ? ", " : "") + formatNumber(f.list[i]);
        return o + "]";
    }
    case Field::Kind::Null: break;
    }
    return "null";
}

std::string resultJson(const std::string& name, const Result& r) {
    Result all = r;
    all["name"] = text(name);
    std::string o = "{";
    bool first = true;
    for (const auto& [k, v] : all) {
        if (!first) o += ", ";
        first = false;
        o += quote(k) + ": " + fieldJson(v);
    }
    return o + "}";
}

}  // namespace sm
