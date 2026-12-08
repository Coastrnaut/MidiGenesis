// MG-966: see json_canon.h.
#include "json_canon.h"

#include <cstdint>

namespace mgh {

const JsonValue* JsonValue::find(const std::string& key) const {
    if (kind != Kind::Object) {
        return nullptr;
    }
    const auto it = members.find(key);
    return it == members.end() ? nullptr : &it->second;
}

namespace {

class Parser {
public:
    explicit Parser(const std::string& s) : s_(s) {}

    JsonValue document() {
        skipWs();
        JsonValue v = value(0);
        skipWs();
        if (pos_ != s_.size()) {
            throw JsonError("trailing characters", pos_);
        }
        return v;
    }

private:
    void skipWs() {
        while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == '\t' || s_[pos_] == '\n' || s_[pos_] == '\r')) {
            ++pos_;
        }
    }

    bool literal(const char* word) {
        std::size_t n = 0;
        while (word[n] != '\0') {
            ++n;
        }
        if (s_.compare(pos_, n, word) == 0) {
            pos_ += n;
            return true;
        }
        return false;
    }

    JsonValue value(int depth) {
        if (depth > 512) {
            throw JsonError("nesting too deep", pos_);
        }
        if (pos_ >= s_.size()) {
            throw JsonError("unexpected end", pos_);
        }
        JsonValue v;
        const char c = s_[pos_];
        if (c == '{') {
            v.kind = JsonValue::Kind::Object;
            ++pos_;
            skipWs();
            if (pos_ < s_.size() && s_[pos_] == '}') {
                ++pos_;
                return v;
            }
            for (;;) {
                skipWs();
                if (pos_ >= s_.size() || s_[pos_] != '"') {
                    throw JsonError("expected member name", pos_);
                }
                const std::size_t keyAt = pos_;
                std::string key = string();
                skipWs();
                if (pos_ >= s_.size() || s_[pos_] != ':') {
                    throw JsonError("expected ':'", pos_);
                }
                ++pos_;
                skipWs();
                if (v.members.count(key) != 0) {
                    throw JsonError("duplicate key \"" + key + "\"", keyAt);
                }
                v.members.emplace(std::move(key), value(depth + 1));
                skipWs();
                if (pos_ < s_.size() && s_[pos_] == ',') {
                    ++pos_;
                    continue;
                }
                if (pos_ < s_.size() && s_[pos_] == '}') {
                    ++pos_;
                    return v;
                }
                throw JsonError("expected ',' or '}'", pos_);
            }
        }
        if (c == '[') {
            v.kind = JsonValue::Kind::Array;
            ++pos_;
            skipWs();
            if (pos_ < s_.size() && s_[pos_] == ']') {
                ++pos_;
                return v;
            }
            for (;;) {
                skipWs();
                v.items.push_back(value(depth + 1));
                skipWs();
                if (pos_ < s_.size() && s_[pos_] == ',') {
                    ++pos_;
                    continue;
                }
                if (pos_ < s_.size() && s_[pos_] == ']') {
                    ++pos_;
                    return v;
                }
                throw JsonError("expected ',' or ']'", pos_);
            }
        }
        if (c == '"') {
            v.kind = JsonValue::Kind::String;
            v.text = string();
            return v;
        }
        if (literal("true")) {
            v.kind = JsonValue::Kind::Bool;
            v.boolean = true;
            return v;
        }
        if (literal("false")) {
            v.kind = JsonValue::Kind::Bool;
            return v;
        }
        if (literal("null")) {
            return v;
        }
        if (c == '-' || (c >= '0' && c <= '9')) {
            v.kind = JsonValue::Kind::Number;
            v.text = number();
            return v;
        }
        throw JsonError("unexpected character", pos_);
    }

    static bool isDigit(char c) { return c >= '0' && c <= '9'; }

    std::string number() {
        const std::size_t start = pos_;
        if (s_[pos_] == '-') {
            ++pos_;
        }
        if (pos_ >= s_.size() || !isDigit(s_[pos_])) {
            throw JsonError("bad number", start);
        }
        if (s_[pos_] == '0') {
            ++pos_;
        } else {
            while (pos_ < s_.size() && isDigit(s_[pos_])) {
                ++pos_;
            }
        }
        if (pos_ < s_.size() && s_[pos_] == '.') {
            ++pos_;
            if (pos_ >= s_.size() || !isDigit(s_[pos_])) {
                throw JsonError("bad fraction", pos_);
            }
            while (pos_ < s_.size() && isDigit(s_[pos_])) {
                ++pos_;
            }
        }
        if (pos_ < s_.size() && (s_[pos_] == 'e' || s_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < s_.size() && (s_[pos_] == '+' || s_[pos_] == '-')) {
                ++pos_;
            }
            if (pos_ >= s_.size() || !isDigit(s_[pos_])) {
                throw JsonError("bad exponent", pos_);
            }
            while (pos_ < s_.size() && isDigit(s_[pos_])) {
                ++pos_;
            }
        }
        return s_.substr(start, pos_ - start);
    }

    unsigned hex4() {
        if (pos_ + 4 > s_.size()) {
            throw JsonError("short \\u escape", pos_);
        }
        unsigned v = 0;
        for (int i = 0; i < 4; ++i) {
            const char h = s_[pos_++];
            v <<= 4;
            if (h >= '0' && h <= '9') {
                v |= static_cast<unsigned>(h - '0');
            } else if (h >= 'a' && h <= 'f') {
                v |= static_cast<unsigned>(h - 'a' + 10);
            } else if (h >= 'A' && h <= 'F') {
                v |= static_cast<unsigned>(h - 'A' + 10);
            } else {
                throw JsonError("bad \\u escape", pos_ - 1);
            }
        }
        return v;
    }

    static void putUtf8(std::string& out, std::uint32_t cp) {
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xc0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xe0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else {
            out.push_back(static_cast<char>(0xf0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        }
    }

    std::string string() {
        ++pos_;  // opening quote
        std::string out;
        for (;;) {
            if (pos_ >= s_.size()) {
                throw JsonError("unterminated string", pos_);
            }
            const char c = s_[pos_++];
            if (c == '"') {
                return out;
            }
            if (static_cast<unsigned char>(c) < 0x20) {
                throw JsonError("control character in string", pos_ - 1);
            }
            if (c != '\\') {
                out.push_back(c);
                continue;
            }
            if (pos_ >= s_.size()) {
                throw JsonError("unterminated escape", pos_);
            }
            const char e = s_[pos_++];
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
                    std::uint32_t cp = hex4();
                    if (cp >= 0xd800 && cp <= 0xdbff) {
                        if (pos_ + 2 > s_.size() || s_[pos_] != '\\' || s_[pos_ + 1] != 'u') {
                            throw JsonError("unpaired surrogate", pos_);
                        }
                        pos_ += 2;
                        const std::uint32_t lo = hex4();
                        if (lo < 0xdc00 || lo > 0xdfff) {
                            throw JsonError("bad low surrogate", pos_);
                        }
                        cp = 0x10000 + ((cp - 0xd800) << 10) + (lo - 0xdc00);
                    } else if (cp >= 0xdc00 && cp <= 0xdfff) {
                        throw JsonError("unpaired surrogate", pos_);
                    }
                    putUtf8(out, cp);
                    break;
                }
                default: throw JsonError("bad escape", pos_ - 1);
            }
        }
    }

    const std::string& s_;
    std::size_t pos_ = 0;
};

void writeString(std::string& out, const std::string& s) {
    static const char* hex = "0123456789abcdef";
    out.push_back('"');
    for (const char ch : s) {
        const auto c = static_cast<unsigned char>(ch);
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (c < 0x20) {
                    out += "\\u00";
                    out.push_back(hex[c >> 4]);
                    out.push_back(hex[c & 0xf]);
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out.push_back('"');
}

void write(std::string& out, const JsonValue& v) {
    switch (v.kind) {
        case JsonValue::Kind::Null: out += "null"; break;
        case JsonValue::Kind::Bool: out += v.boolean ? "true" : "false"; break;
        case JsonValue::Kind::Number: out += v.text; break;
        case JsonValue::Kind::String: writeString(out, v.text); break;
        case JsonValue::Kind::Array: {
            out.push_back('[');
            bool first = true;
            for (const auto& item : v.items) {
                if (!first) {
                    out.push_back(',');
                }
                first = false;
                write(out, item);
            }
            out.push_back(']');
            break;
        }
        case JsonValue::Kind::Object: {
            out.push_back('{');
            bool first = true;
            for (const auto& [key, member] : v.members) {
                if (!first) {
                    out.push_back(',');
                }
                first = false;
                writeString(out, key);
                out.push_back(':');
                write(out, member);
            }
            out.push_back('}');
            break;
        }
    }
}

std::string escapePointer(const std::string& key) {
    std::string out;
    for (const char c : key) {
        if (c == '~') {
            out += "~0";
        } else if (c == '/') {
            out += "~1";
        } else {
            out.push_back(c);
        }
    }
    return out;
}

std::optional<std::string> diff(const JsonValue& a, const JsonValue& b, const std::string& ptr) {
    const std::string where = ptr.empty() ? std::string("/") : ptr;
    if (a.kind != b.kind) {
        return where + ": " + canonical(a) + " != " + canonical(b);
    }
    switch (a.kind) {
        case JsonValue::Kind::Null: return std::nullopt;
        case JsonValue::Kind::Bool:
            if (a.boolean != b.boolean) {
                return where + ": " + canonical(a) + " != " + canonical(b);
            }
            return std::nullopt;
        case JsonValue::Kind::Number:
        case JsonValue::Kind::String:
            if (a.text != b.text) {
                return where + ": " + canonical(a) + " != " + canonical(b);
            }
            return std::nullopt;
        case JsonValue::Kind::Array: {
            const std::size_t n = a.items.size() < b.items.size() ? a.items.size() : b.items.size();
            for (std::size_t i = 0; i < n; ++i) {
                if (auto d = diff(a.items[i], b.items[i], ptr + "/" + std::to_string(i))) {
                    return d;
                }
            }
            if (a.items.size() > n) {
                return ptr + "/" + std::to_string(n) + ": " + canonical(a.items[n]) + " != (missing)";
            }
            if (b.items.size() > n) {
                return ptr + "/" + std::to_string(n) + ": (missing) != " + canonical(b.items[n]);
            }
            return std::nullopt;
        }
        case JsonValue::Kind::Object: {
            auto ia = a.members.begin();
            auto ib = b.members.begin();
            while (ia != a.members.end() || ib != b.members.end()) {
                if (ib == b.members.end() || (ia != a.members.end() && ia->first < ib->first)) {
                    return ptr + "/" + escapePointer(ia->first) + ": " + canonical(ia->second) + " != (missing)";
                }
                if (ia == a.members.end() || ib->first < ia->first) {
                    return ptr + "/" + escapePointer(ib->first) + ": (missing) != " + canonical(ib->second);
                }
                if (auto d = diff(ia->second, ib->second, ptr + "/" + escapePointer(ia->first))) {
                    return d;
                }
                ++ia;
                ++ib;
            }
            return std::nullopt;
        }
    }
    return std::nullopt;
}

}  // namespace

JsonValue parseJson(const std::string& text) { return Parser(text).document(); }

std::string canonical(const JsonValue& v) {
    std::string out;
    write(out, v);
    return out;
}

std::optional<std::string> firstDifference(const JsonValue& a, const JsonValue& b) { return diff(a, b, std::string()); }

}  // namespace mgh
