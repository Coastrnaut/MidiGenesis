// Ordered JSON value with Python json semantics (MG-837, R6-261). See json.h.
#include "json.h"

#include <charconv>
#include <cmath>
#include <cstdio>
#include <limits>
#include <system_error>

namespace mgledger {

const Value* Value::find(std::string_view key) const {
    for (const auto& m : obj)
        if (m.key == key) return &m.value;
    return nullptr;
}

Value* Value::find(std::string_view key) {
    for (auto& m : obj)
        if (m.key == key) return &m.value;
    return nullptr;
}

void Value::set(std::string_view key, Value v) {
    if (Value* p = find(key)) {
        *p = std::move(v);
        return;
    }
    obj.push_back(Member{std::string(key), std::move(v)});
}

Value Value::boolean(bool v) {
    Value x;
    x.kind = Kind::Bool;
    x.b = v;
    return x;
}

Value Value::str(std::string s) {
    Value x;
    x.kind = Kind::String;
    x.text = std::move(s);
    return x;
}

Value Value::integer(long long v) {
    Value x;
    x.kind = Kind::Int;
    x.text = std::to_string(v);
    return x;
}

namespace {

void appendUtf8(std::string& out, unsigned cp) {
    // Encodes any code point including lone surrogates (WTF-8), as Python keeps them in str.
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

class Parser {
public:
    explicit Parser(std::string_view s) : s_(s) {}

    Value document() {
        ws();
        Value v = value(0);
        ws();
        if (i_ != s_.size()) fail("Extra data");
        return v;
    }

private:
    std::string_view s_;
    size_t i_ = 0;

    [[noreturn]] void fail(const char* what) const {
        throw ParseError(std::string(what) + " at char " + std::to_string(i_));
    }

    void ws() {
        while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\t' || s_[i_] == '\n' || s_[i_] == '\r')) ++i_;
    }

    bool lit(std::string_view w) {
        if (s_.substr(i_, w.size()) == w) {
            i_ += w.size();
            return true;
        }
        return false;
    }

    Value value(int depth) {
        if (depth > 10000) fail("nesting too deep");
        if (i_ >= s_.size()) fail("Expecting value");
        char c = s_[i_];
        if (c == '"') return Value::str(string());
        if (c == '{') return object(depth);
        if (c == '[') return array(depth);
        if (lit("null")) return Value{};
        if (lit("true")) return Value::boolean(true);
        if (lit("false")) return Value::boolean(false);
        if (lit("NaN")) return flt(std::numeric_limits<double>::quiet_NaN());
        if (lit("Infinity")) return flt(std::numeric_limits<double>::infinity());
        if (lit("-Infinity")) return flt(-std::numeric_limits<double>::infinity());
        if (c == '-' || (c >= '0' && c <= '9')) return number();
        fail("Expecting value");
    }

    static Value flt(double d) {
        Value v;
        v.kind = Value::Kind::Float;
        v.f = d;
        return v;
    }

    static bool digit(char c) { return c >= '0' && c <= '9'; }

    Value number() {
        size_t start = i_;
        if (s_[i_] == '-') ++i_;
        if (i_ >= s_.size() || !digit(s_[i_])) {
            i_ = start;
            fail("Expecting value");
        }
        if (s_[i_] == '0') {
            ++i_;
        } else {
            while (i_ < s_.size() && digit(s_[i_])) ++i_;
        }
        bool isFloat = false;
        if (i_ + 1 < s_.size() && s_[i_] == '.' && digit(s_[i_ + 1])) {
            isFloat = true;
            ++i_;
            while (i_ < s_.size() && digit(s_[i_])) ++i_;
        }
        if (i_ < s_.size() && (s_[i_] == 'e' || s_[i_] == 'E')) {
            size_t j = i_ + 1;
            if (j < s_.size() && (s_[j] == '+' || s_[j] == '-')) ++j;
            if (j < s_.size() && digit(s_[j])) {
                isFloat = true;
                i_ = j;
                while (i_ < s_.size() && digit(s_[i_])) ++i_;
            }
        }
        std::string_view tok = s_.substr(start, i_ - start);
        if (!isFloat) {
            Value v;
            v.kind = Value::Kind::Int;
            v.text = (tok == "-0") ? std::string("0") : std::string(tok);
            return v;
        }
        double d = 0.0;
        auto r = std::from_chars(tok.data(), tok.data() + tok.size(), d);
        if (r.ec == std::errc::result_out_of_range) {
            // Python float(): overflow gives +-inf, underflow +-0.0.
            bool neg = tok.front() == '-';
            size_t e = tok.find_first_of("eE");
            bool negExp = e != std::string_view::npos && e + 1 < tok.size() && tok[e + 1] == '-';
            d = negExp ? (neg ? -0.0 : 0.0)
                       : (neg ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity());
        } else if (r.ec != std::errc()) {
            fail("bad number");
        }
        return flt(d);
    }

    unsigned hex4() {
        if (i_ + 4 > s_.size()) fail("Invalid \\uXXXX escape");
        unsigned v = 0;
        for (int k = 0; k < 4; ++k) {
            char c = s_[i_ + static_cast<size_t>(k)];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= static_cast<unsigned>(c - '0');
            else if (c >= 'a' && c <= 'f') v |= static_cast<unsigned>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= static_cast<unsigned>(c - 'A' + 10);
            else fail("Invalid \\uXXXX escape");
        }
        i_ += 4;
        return v;
    }

    std::string string() {
        ++i_;  // opening quote
        std::string out;
        for (;;) {
            if (i_ >= s_.size()) fail("Unterminated string");
            unsigned char c = static_cast<unsigned char>(s_[i_]);
            if (c == '"') {
                ++i_;
                return out;
            }
            if (c < 0x20) fail("Invalid control character");
            if (c != '\\') {
                out.push_back(static_cast<char>(c));
                ++i_;
                continue;
            }
            ++i_;
            if (i_ >= s_.size()) fail("Unterminated string");
            char e = s_[i_++];
            switch (e) {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'u': {
                unsigned cp = hex4();
                if (cp >= 0xD800 && cp <= 0xDBFF && i_ + 1 < s_.size() && s_[i_] == '\\' && s_[i_ + 1] == 'u') {
                    size_t save = i_;
                    i_ += 2;
                    unsigned lo = hex4();
                    if (lo >= 0xDC00 && lo <= 0xDFFF) {
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    } else {
                        i_ = save;
                    }
                }
                appendUtf8(out, cp);
                break;
            }
            default:
                fail("Invalid \\escape");
            }
        }
    }

    Value array(int depth) {
        ++i_;
        Value v;
        v.kind = Value::Kind::Array;
        ws();
        if (i_ < s_.size() && s_[i_] == ']') {
            ++i_;
            return v;
        }
        for (;;) {
            ws();
            v.arr.push_back(value(depth + 1));
            ws();
            if (i_ < s_.size() && s_[i_] == ',') {
                ++i_;
                continue;
            }
            if (i_ < s_.size() && s_[i_] == ']') {
                ++i_;
                return v;
            }
            fail("Expecting ',' delimiter");
        }
    }

    Value object(int depth) {
        ++i_;
        Value v;
        v.kind = Value::Kind::Object;
        ws();
        if (i_ < s_.size() && s_[i_] == '}') {
            ++i_;
            return v;
        }
        for (;;) {
            ws();
            if (i_ >= s_.size() || s_[i_] != '"') fail("Expecting property name enclosed in double quotes");
            std::string key = string();
            ws();
            if (i_ >= s_.size() || s_[i_] != ':') fail("Expecting ':' delimiter");
            ++i_;
            ws();
            Value item = value(depth + 1);
            v.set(key, std::move(item));  // duplicate key: last value, first position (Python dict)
            ws();
            if (i_ < s_.size() && s_[i_] == ',') {
                ++i_;
                continue;
            }
            if (i_ < s_.size() && s_[i_] == '}') {
                ++i_;
                return v;
            }
            fail("Expecting ',' delimiter");
        }
    }
};

const char kHex[] = "0123456789abcdef";

void escU(std::string& out, unsigned v) {
    out += "\\u";
    out.push_back(kHex[(v >> 12) & 0xF]);
    out.push_back(kHex[(v >> 8) & 0xF]);
    out.push_back(kHex[(v >> 4) & 0xF]);
    out.push_back(kHex[v & 0xF]);
}

// Decode one WTF-8 sequence at s[i]; advances i. Input was produced by the parser or validated UTF-8.
unsigned nextCp(const std::string& s, size_t& i) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) {
        ++i;
        return c;
    }
    int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1;
    unsigned cp = c & (n == 3 ? 0x07u : n == 2 ? 0x0Fu : 0x1Fu);
    ++i;
    for (int k = 0; k < n && i < s.size(); ++k, ++i) cp = (cp << 6) | (static_cast<unsigned char>(s[i]) & 0x3Fu);
    return cp;
}

void encodeString(std::string& out, const std::string& s) {
    out.push_back('"');
    size_t i = 0;
    while (i < s.size()) {
        unsigned cp = nextCp(s, i);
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
        if (cp >= 0x20 && cp <= 0x7E) {
            out.push_back(static_cast<char>(cp));
        } else if (cp >= 0x10000) {
            unsigned v = cp - 0x10000;
            escU(out, 0xD800 | (v >> 10));
            escU(out, 0xDC00 | (v & 0x3FF));
        } else {
            escU(out, cp);
        }
    }
    out.push_back('"');
}

void dumpValue(std::string& out, const Value& v, int level) {
    switch (v.kind) {
    case Value::Kind::Null: out += "null"; return;
    case Value::Kind::Bool: out += v.b ? "true" : "false"; return;
    case Value::Kind::Int: out += v.text; return;
    case Value::Kind::Float:
        if (std::isnan(v.f)) out += "NaN";
        else if (std::isinf(v.f)) out += v.f > 0 ? "Infinity" : "-Infinity";
        else out += floatRepr(v.f);
        return;
    case Value::Kind::String: encodeString(out, v.text); return;
    case Value::Kind::Array: {
        if (v.arr.empty()) {
            out += "[]";
            return;
        }
        std::string ind = "\n" + std::string(static_cast<size_t>(2 * (level + 1)), ' ');
        out.push_back('[');
        bool first = true;
        for (const auto& x : v.arr) {
            if (!first) out.push_back(',');
            first = false;
            out += ind;
            dumpValue(out, x, level + 1);
        }
        out += "\n" + std::string(static_cast<size_t>(2 * level), ' ') + "]";
        return;
    }
    case Value::Kind::Object: {
        if (v.obj.empty()) {
            out += "{}";
            return;
        }
        std::string ind = "\n" + std::string(static_cast<size_t>(2 * (level + 1)), ' ');
        out.push_back('{');
        bool first = true;
        for (const auto& m : v.obj) {
            if (!first) out.push_back(',');
            first = false;
            out += ind;
            encodeString(out, m.key);
            out += ": ";
            dumpValue(out, m.value, level + 1);
        }
        out += "\n" + std::string(static_cast<size_t>(2 * level), ' ') + "}";
        return;
    }
    }
}

}  // namespace

Value parse(std::string_view text) {
    return Parser(text).document();
}

std::string dumpIndent2(const Value& v) {
    std::string out;
    dumpValue(out, v, 0);
    return out;
}

std::string floatRepr(double v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    if (v == 0.0) return std::signbit(v) ? "-0.0" : "0.0";
    char buf[64];
    auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::scientific);
    std::string sci(buf, r.ptr);  // shortest round-trip digits, e.g. "-1.2345e+02"
    bool neg = false;
    size_t p = 0;
    if (sci[0] == '-') {
        neg = true;
        p = 1;
    }
    size_t epos = sci.find('e');
    std::string mant = sci.substr(p, epos - p);
    int exp = std::stoi(sci.substr(epos + 1));
    std::string digits;
    for (char c : mant)
        if (c != '.') digits.push_back(c);
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    std::string out = neg ? "-" : "";
    if (exp >= -4 && exp < 16) {
        if (exp >= 0) {
            size_t intLen = static_cast<size_t>(exp) + 1;
            if (digits.size() <= intLen) {
                out += digits + std::string(intLen - digits.size(), '0') + ".0";
            } else {
                out += digits.substr(0, intLen) + "." + digits.substr(intLen);
            }
        } else {
            out += "0." + std::string(static_cast<size_t>(-exp - 1), '0') + digits;
        }
    } else {
        out += digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        out += "e";
        out += exp < 0 ? "-" : "+";
        int a = exp < 0 ? -exp : exp;
        if (a < 10) out += "0";
        out += std::to_string(a);
    }
    return out;
}

}  // namespace mgledger
