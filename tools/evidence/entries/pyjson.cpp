// Python-compatible JSON text, round and write_text for the entry analyses (pyjson.h).
#include "pyjson.h"

#include "canonjson.h"

#include <charconv>
#include <cmath>
#include <cstdlib>

namespace mgevidence::entries {

namespace {

void number(std::string& out, double d) {
    if (std::isnan(d)) out += "NaN";
    else if (std::isinf(d)) out += d > 0 ? "Infinity" : "-Infinity";
    else out += pyFloatRepr(d);
}

void dumpValue(std::string& out, const mg::Json& v, int indent, int level) {
    const bool nl = indent >= 0;
    auto newline = [&](int lvl) {
        out.push_back('\n');
        out.append(static_cast<std::size_t>(indent * lvl), ' ');
    };
    switch (v.type()) {
        case mg::Json::Type::Null: out += "null"; break;
        case mg::Json::Type::Bool: out += v.asBool() ? "true" : "false"; break;
        case mg::Json::Type::Int: out += std::to_string(v.asInt()); break;
        case mg::Json::Type::Double: number(out, v.asDouble()); break;
        case mg::Json::Type::String: out += dumps(v, Form::CompactAscii); break;
        case mg::Json::Type::Array: {
            const auto& a = v.asArray();
            if (a.empty()) {
                out += "[]";
                break;
            }
            out.push_back('[');
            for (std::size_t k = 0; k < a.size(); ++k) {
                if (k) out += nl ? "," : ", ";
                if (nl) newline(level + 1);
                dumpValue(out, a[k], indent, level + 1);
            }
            if (nl) newline(level);
            out.push_back(']');
            break;
        }
        case mg::Json::Type::Object: {
            const auto& o = v.asObject();
            if (o.empty()) {
                out += "{}";
                break;
            }
            out.push_back('{');
            bool first = true;
            for (const auto& [k, x] : o) {
                if (!first) out += nl ? "," : ", ";
                first = false;
                if (nl) newline(level + 1);
                out += dumps(mg::Json(k), Form::CompactAscii);
                out += ": ";
                dumpValue(out, x, indent, level + 1);
            }
            if (nl) newline(level);
            out.push_back('}');
            break;
        }
    }
}

}  // namespace

std::string pyDumps(const mg::Json& v, int indent) {
    std::string out;
    dumpValue(out, v, indent, 0);
    return out;
}

std::string pyDumpsLine(const mg::Json& v) { return pyDumps(v, -1); }

double pyRound(double x, int digits) {
    if (!std::isfinite(x)) return x;
    char buf[512];
    const auto r = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::fixed, digits);
    if (r.ec != std::errc()) return x;
    double back = 0.0;
    std::from_chars(buf, r.ptr, back);
    if (back == 0.0 && std::signbit(x)) back = -0.0;
    return back;
}

bool writeText(const fs::path& p, const std::string& text) {
#if defined(_WIN32)
    std::string native;
    native.reserve(text.size() + text.size() / 16);
    for (char ch : text) {
        if (ch == '\n') native += "\r\n";
        else native.push_back(ch);
    }
    return writeBytes(p, native);
#else
    return writeBytes(p, text);
#endif
}

std::string indentTail(const std::string& text) {
    std::string out;
    for (char ch : text) {
        out += ch;
        if (ch == '\n') out += ' ';
    }
    return out;
}

}  // namespace mgevidence::entries
