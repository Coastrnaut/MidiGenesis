// See canonjson.h.
#include "canonjson.h"

#include <charconv>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace mgevidence {

namespace {

// Next code point of valid UTF-8 at s[i]; advances i. Throws on invalid UTF-8.
std::uint32_t nextCodePoint(std::string_view s, std::size_t& i) {
    const auto b0 = static_cast<unsigned char>(s[i]);
    auto cont = [&](std::size_t k) {
        if (i + k >= s.size()) throw CanonError("invalid UTF-8 in a string");
        const auto b = static_cast<unsigned char>(s[i + k]);
        if ((b & 0xC0) != 0x80) throw CanonError("invalid UTF-8 in a string");
        return static_cast<std::uint32_t>(b & 0x3F);
    };
    std::uint32_t cp = 0;
    std::size_t n = 1;
    if (b0 < 0x80) {
        cp = b0;
    } else if ((b0 & 0xE0) == 0xC0) {
        cp = ((b0 & 0x1Fu) << 6) | cont(1);
        n = 2;
        if (cp < 0x80) throw CanonError("invalid UTF-8 in a string");
    } else if ((b0 & 0xF0) == 0xE0) {
        cp = ((b0 & 0x0Fu) << 12) | (cont(1) << 6) | cont(2);
        n = 3;
        if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) throw CanonError("invalid UTF-8 in a string");
    } else if ((b0 & 0xF8) == 0xF0) {
        cp = ((b0 & 0x07u) << 18) | (cont(1) << 12) | (cont(2) << 6) | cont(3);
        n = 4;
        if (cp < 0x10000 || cp > 0x10FFFF) throw CanonError("invalid UTF-8 in a string");
    } else {
        throw CanonError("invalid UTF-8 in a string");
    }
    i += n;
    return cp;
}

void hex4(std::string& out, std::uint32_t v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "\\u%04x", static_cast<unsigned>(v));
    out += buf;
}

void dumpString(std::string& out, std::string_view s, bool ascii) {
    out.push_back('"');
    std::size_t i = 0;
    while (i < s.size()) {
        const std::size_t start = i;
        const std::uint32_t cp = nextCodePoint(s, i);
        switch (cp) {
            case '"': out += "\\\""; continue;
            case '\\': out += "\\\\"; continue;
            case '\n': out += "\\n"; continue;
            case '\r': out += "\\r"; continue;
            case '\t': out += "\\t"; continue;
            case '\b': out += "\\b"; continue;
            case '\f': out += "\\f"; continue;
            default: break;
        }
        if (cp < 0x20) {
            hex4(out, cp);
        } else if (ascii && cp > 0x7E) {  // Python ESCAPE_ASCII: everything outside ' '..'~'
            if (cp >= 0x10000) {
                const std::uint32_t v = cp - 0x10000;
                hex4(out, 0xD800 | (v >> 10));
                hex4(out, 0xDC00 | (v & 0x3FF));
            } else {
                hex4(out, cp);
            }
        } else {
            out.append(s.substr(start, i - start));
        }
    }
    out.push_back('"');
}

// The JSON-pointer-like path of the value being written ("" for the document root, "/secondary/thresholds/A/k"),
// built only while writing, so a non-finite number names where it sits (the old message did not; E32 RC1, 2026-12-10).
void dumpValue(std::string& out, const mg::Json& v, Form form, int level, std::string& path) {
    const bool pretty = form == Form::Pretty || form == Form::PrettyUnicode || form == Form::Indent1;
    const bool ascii = form != Form::Compact && form != Form::PrettyUnicode;
    const int width = form == Form::Indent1 ? 1 : 2;
    const bool spaced = form == Form::Spaced;
    auto newline = [&](int lvl) {
        out.push_back('\n');
        out.append(static_cast<std::size_t>(width * lvl), ' ');
    };
    switch (v.type()) {
        case mg::Json::Type::Null: out += "null"; break;
        case mg::Json::Type::Bool: out += v.asBool() ? "true" : "false"; break;
        case mg::Json::Type::Int: out += std::to_string(v.asInt()); break;
        case mg::Json::Type::Double:
            if (!std::isfinite(v.asDouble()))
                throw CanonError(std::string("non-finite number (Python allow_nan=False) at ") + (path.empty() ? "/" : path));
            out += pyFloatRepr(v.asDouble());
            break;
        case mg::Json::Type::String: dumpString(out, v.asString(), ascii); break;
        case mg::Json::Type::Array: {
            const auto& a = v.asArray();
            if (a.empty()) {
                out += "[]";
                break;
            }
            out.push_back('[');
            for (std::size_t k = 0; k < a.size(); ++k) {
                if (k) out += spaced ? ", " : ",";
                if (pretty) newline(level + 1);
                const std::size_t mark = path.size();
                path += "/" + std::to_string(k);
                dumpValue(out, a[k], form, level + 1, path);
                path.resize(mark);
            }
            if (pretty) newline(level);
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
                if (!first) out += spaced ? ", " : ",";
                first = false;
                if (pretty) newline(level + 1);
                dumpString(out, k, ascii);
                out += pretty || spaced ? ": " : ":";
                const std::size_t mark = path.size();
                path += "/" + k;
                dumpValue(out, x, form, level + 1, path);
                path.resize(mark);
            }
            if (pretty) newline(level);
            out.push_back('}');
            break;
        }
    }
}

}  // namespace

std::optional<Form> formFromName(std::string_view name) {
    if (name == "pretty") return Form::Pretty;
    if (name == "compact") return Form::Compact;
    if (name == "compact-ascii") return Form::CompactAscii;
    return std::nullopt;
}

const char* formName(Form f) {
    switch (f) {
        case Form::Pretty: return "pretty";
        case Form::Compact: return "compact";
        case Form::CompactAscii: return "compact-ascii";
        case Form::PrettyUnicode: return "pretty-unicode";
        case Form::Indent1: return "indent1";
        case Form::Spaced: return "spaced";
    }
    return "pretty";
}

std::string pyFloatRepr(double d) {
    if (!std::isfinite(d)) throw CanonError("non-finite number (Python allow_nan=False)");
    if (d == 0.0) return std::signbit(d) ? "-0.0" : "0.0";
    char buf[64];
    const auto res = std::to_chars(buf, buf + sizeof buf, d, std::chars_format::scientific);
    const std::string sci(buf, res.ptr);  // [-]d[.ddd]e(+|-)XX
    const bool neg = sci[0] == '-';
    const std::size_t epos = sci.find('e');
    std::string digits;
    for (std::size_t k = neg ? 1 : 0; k < epos; ++k)
        if (sci[k] != '.') digits.push_back(sci[k]);
    const int exp = std::stoi(sci.substr(epos + 1));
    std::string out = neg ? "-" : "";
    const int n = static_cast<int>(digits.size());
    if (exp >= -4 && exp < 16) {
        if (exp >= 0) {
            if (n <= exp + 1) {
                out += digits + std::string(static_cast<std::size_t>(exp + 1 - n), '0') + ".0";
            } else {
                out += digits.substr(0, static_cast<std::size_t>(exp + 1)) + "." +
                       digits.substr(static_cast<std::size_t>(exp + 1));
            }
        } else {
            out += "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
        }
    } else {
        out += digits.substr(0, 1);
        if (n > 1) out += "." + digits.substr(1);
        char e[16];
        std::snprintf(e, sizeof e, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
        out += e;
    }
    return out;
}

std::string dumps(const mg::Json& v, Form form) {
    std::string out;
    std::string path;
    dumpValue(out, v, form, 0, path);
    if (form == Form::Pretty) out.push_back('\n');
    return out;
}

std::optional<mg::Json> parseJson(std::string_view text, std::string* error) {
    // Python's json.loads accepts a leading UTF-8 BOM only through utf-8-sig; the pipeline reads utf-8, so a BOM is an
    // error there too (json.decoder: "Unexpected UTF-8 BOM").
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF) {
        if (error) *error = "unexpected UTF-8 BOM";
        return std::nullopt;
    }
    try {
        std::size_t i = 0;
        while (i < text.size()) nextCodePoint(text, i);
    } catch (const CanonError& e) {
        if (error) *error = e.what();
        return std::nullopt;
    }
    // An integer token outside int64 would become a double in mg::Json; Python keeps it exact, so refuse it.
    bool inString = false;
    for (std::size_t k = 0; k < text.size(); ++k) {
        const char c = text[k];
        if (inString) {
            if (c == '\\') ++k;
            else if (c == '"') inString = false;
            continue;
        }
        if (c == '"') {
            inString = true;
            continue;
        }
        if (c == '-' || (c >= '0' && c <= '9')) {
            std::size_t e = k + 1;
            bool isFloat = false;
            while (e < text.size() && (std::isdigit(static_cast<unsigned char>(text[e])) || text[e] == '.' ||
                                       text[e] == 'e' || text[e] == 'E' || text[e] == '+' || text[e] == '-')) {
                if (text[e] == '.' || text[e] == 'e' || text[e] == 'E') isFloat = true;
                ++e;
            }
            if (!isFloat) {
                std::int64_t iv = 0;
                const auto r = std::from_chars(text.data() + k, text.data() + e, iv);
                if (r.ec == std::errc::result_out_of_range) {
                    if (error) *error = "integer outside the signed 64-bit range at offset " + std::to_string(k);
                    return std::nullopt;
                }
            }
            k = e - 1;
        }
    }
    auto r = mg::Json::parse(text);
    if (!r) {
        if (error) *error = r.error().message;
        return std::nullopt;
    }
    return std::move(r).value();
}

}  // namespace mgevidence
