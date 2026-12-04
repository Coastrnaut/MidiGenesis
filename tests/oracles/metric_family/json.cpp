// Minimal JSON reader of the independent metric-family oracle (MG-843, R6-267). Standard C++20 only.
#include "json.h"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace oracle {

namespace {

class Parser {
public:
    explicit Parser(const std::string& t) : t_(t) {}

    JValue document() {
        JValue v = value();
        ws();
        if (p_ != t_.size()) fail("trailing characters");
        return v;
    }

private:
    const std::string& t_;
    std::size_t p_ = 0;

    [[noreturn]] void fail(const std::string& what) const {
        throw std::runtime_error("JSON " + what + " at byte " + std::to_string(p_));
    }
    void ws() {
        while (p_ < t_.size() && (t_[p_] == ' ' || t_[p_] == '\t' || t_[p_] == '\n' || t_[p_] == '\r')) ++p_;
    }
    bool lit(const char* word) {
        std::size_t n = std::char_traits<char>::length(word);
        if (t_.compare(p_, n, word) == 0) { p_ += n; return true; }
        return false;
    }
    JValue value() {
        ws();
        if (p_ >= t_.size()) fail("unexpected end");
        char c = t_[p_];
        JValue v;
        if (c == '{') {
            v.kind = JValue::Kind::Object;
            ++p_;
            ws();
            if (p_ < t_.size() && t_[p_] == '}') { ++p_; return v; }
            for (;;) {
                ws();
                if (p_ >= t_.size() || t_[p_] != '"') fail("expected key");
                std::string k = string();
                ws();
                if (p_ >= t_.size() || t_[p_] != ':') fail("expected ':'");
                ++p_;
                v.obj.emplace_back(std::move(k), value());
                ws();
                if (p_ < t_.size() && t_[p_] == ',') { ++p_; continue; }
                if (p_ < t_.size() && t_[p_] == '}') { ++p_; return v; }
                fail("expected ',' or '}'");
            }
        }
        if (c == '[') {
            v.kind = JValue::Kind::Array;
            ++p_;
            ws();
            if (p_ < t_.size() && t_[p_] == ']') { ++p_; return v; }
            for (;;) {
                v.arr.push_back(value());
                ws();
                if (p_ < t_.size() && t_[p_] == ',') { ++p_; continue; }
                if (p_ < t_.size() && t_[p_] == ']') { ++p_; return v; }
                fail("expected ',' or ']'");
            }
        }
        if (c == '"') { v.kind = JValue::Kind::String; v.str = string(); return v; }
        if (lit("true")) { v.kind = JValue::Kind::Bool; v.b = true; return v; }
        if (lit("false")) { v.kind = JValue::Kind::Bool; v.b = false; return v; }
        if (lit("null")) return v;
        if (c == '-' || (c >= '0' && c <= '9')) {
            std::size_t s = p_;
            if (t_[p_] == '-') ++p_;
            while (p_ < t_.size() && ((t_[p_] >= '0' && t_[p_] <= '9') || t_[p_] == '.' || t_[p_] == 'e' ||
                                      t_[p_] == 'E' || t_[p_] == '+' || t_[p_] == '-'))
                ++p_;
            std::string num = t_.substr(s, p_ - s);
            char* end = nullptr;
            v.kind = JValue::Kind::Number;
            v.num = std::strtod(num.c_str(), &end);
            if (end == num.c_str() || *end != '\0') fail("bad number");
            v.isInt = num.find_first_of(".eE") == std::string::npos;
            return v;
        }
        fail("unexpected character");
    }
    static void utf8(std::string& out, unsigned cp) {
        if (cp < 0x80) out += static_cast<char>(cp);
        else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }
    unsigned hex4() {
        if (p_ + 4 > t_.size()) fail("bad escape");
        unsigned v = 0;
        for (int k = 0; k < 4; ++k) {
            char h = t_[p_++];
            v <<= 4;
            if (h >= '0' && h <= '9') v |= static_cast<unsigned>(h - '0');
            else if (h >= 'a' && h <= 'f') v |= static_cast<unsigned>(h - 'a' + 10);
            else if (h >= 'A' && h <= 'F') v |= static_cast<unsigned>(h - 'A' + 10);
            else fail("bad escape");
        }
        return v;
    }
    std::string string() {
        ++p_;  // opening quote
        std::string out;
        while (p_ < t_.size() && t_[p_] != '"') {
            char c = t_[p_++];
            if (c != '\\') { out += c; continue; }
            if (p_ >= t_.size()) fail("bad escape");
            char e = t_[p_++];
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    unsigned cp = hex4();
                    if (cp >= 0xD800 && cp < 0xDC00 && p_ + 6 <= t_.size() && t_[p_] == '\\' && t_[p_ + 1] == 'u') {
                        p_ += 2;
                        unsigned lo = hex4();
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    }
                    utf8(out, cp);
                    break;
                }
                default: fail("bad escape");
            }
        }
        if (p_ >= t_.size()) fail("unterminated string");
        ++p_;
        return out;
    }
};

const JValue& nullValue() {
    static const JValue n;
    return n;
}

}  // namespace

bool JValue::has(const std::string& key) const {
    if (kind != Kind::Object) return false;
    for (const auto& [k, v] : obj)
        if (k == key) return true;
    return false;
}

const JValue& JValue::operator[](const std::string& key) const {
    if (kind == Kind::Object)
        for (const auto& [k, v] : obj)
            if (k == key) return v;
    throw std::runtime_error("JSON key '" + key + "' missing");
}

const JValue& JValue::operator[](std::size_t i) const {
    if (kind != Kind::Array || i >= arr.size()) throw std::runtime_error("JSON index out of range");
    return arr[i];
}

double JValue::d() const {
    if (kind == Kind::Number) return num;
    if (kind == Kind::Bool) return b ? 1.0 : 0.0;
    throw std::runtime_error("JSON value is not a number");
}

std::int64_t JValue::i() const { return static_cast<std::int64_t>(d()); }

bool JValue::truthy() const {
    if (kind == Kind::Bool) return b;
    if (kind == Kind::Number) return num != 0.0;
    return false;
}

const std::string& JValue::s() const {
    if (kind != Kind::String) throw std::runtime_error("JSON value is not a string");
    return str;
}

JValue parseJson(const std::string& text) { return Parser(text).document(); }

JValue readJsonFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + path);
    std::stringstream ss;
    ss << in.rdbuf();
    try {
        return parseJson(ss.str());
    } catch (const std::exception& e) {
        throw std::runtime_error(path + ": " + e.what());
    }
}

}  // namespace oracle
