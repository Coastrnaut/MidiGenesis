#include "midigenesis/core/json.h"
#include "midigenesis/core/text.h"

#include <charconv>
#include <cmath>
#include <cstdio>

namespace mg {

namespace {
const Json& nullJson() {
    static const Json n;
    return n;
}
const JsonArray& emptyArray() {
    static const JsonArray a;
    return a;
}
const JsonObject& emptyObject() {
    static const JsonObject o;
    return o;
}
}  // namespace

Json::Type Json::type() const {
    switch (v_.index()) {
        case 0: return Type::Null;
        case 1: return Type::Bool;
        case 2: return Type::Int;
        case 3: return Type::Double;
        case 4: return Type::String;
        case 5: return Type::Array;
        default: return Type::Object;
    }
}

bool Json::asBool(bool def) const { return isBool() ? std::get<bool>(v_) : def; }
std::int64_t Json::asInt(std::int64_t def) const {
    if (isInt()) return std::get<std::int64_t>(v_);
    if (type() == Type::Double) {
        double d = std::get<double>(v_);
        if (std::isfinite(d) && d >= -9.2e18 && d <= 9.2e18) return static_cast<std::int64_t>(d);
    }
    return def;
}
double Json::asDouble(double def) const {
    if (type() == Type::Double) return std::get<double>(v_);
    if (isInt()) return static_cast<double>(std::get<std::int64_t>(v_));
    return def;
}
std::string Json::asString(const std::string& def) const { return isString() ? std::get<std::string>(v_) : def; }
const JsonArray& Json::asArray() const { return isArray() ? *std::get<5>(v_) : emptyArray(); }
const JsonObject& Json::asObject() const { return isObject() ? *std::get<6>(v_) : emptyObject(); }
JsonArray& Json::mutArray() {
    if (!isArray()) v_ = std::make_shared<JsonArray>();
    auto& p = std::get<5>(v_);
    if (p.use_count() > 1) p = std::make_shared<JsonArray>(*p);
    return *p;
}
JsonObject& Json::mutObject() {
    if (!isObject()) v_ = std::make_shared<JsonObject>();
    auto& p = std::get<6>(v_);
    if (p.use_count() > 1) p = std::make_shared<JsonObject>(*p);
    return *p;
}
bool Json::contains(std::string_view key) const {
    if (!isObject()) return false;
    return asObject().find(key) != asObject().end();
}
const Json& Json::operator[](std::string_view key) const {
    if (!isObject()) return nullJson();
    auto it = asObject().find(key);
    return it == asObject().end() ? nullJson() : it->second;
}
Json& Json::operator[](const std::string& key) { return mutObject()[key]; }
void Json::push(Json v) { mutArray().push_back(std::move(v)); }
std::size_t Json::size() const {
    if (isArray()) return asArray().size();
    if (isObject()) return asObject().size();
    return 0;
}

bool Json::operator==(const Json& o) const {
    if (type() != o.type()) {
        if (isNumber() && o.isNumber()) return asDouble() == o.asDouble();
        return false;
    }
    switch (type()) {
        case Type::Null: return true;
        case Type::Bool: return asBool() == o.asBool();
        case Type::Int: return asInt() == o.asInt();
        case Type::Double: return asDouble() == o.asDouble();
        case Type::String: return std::get<std::string>(v_) == std::get<std::string>(o.v_);
        case Type::Array: return asArray() == o.asArray();
        case Type::Object: return asObject() == o.asObject();
    }
    return false;
}

static void escapeString(std::string& out, const std::string& s) {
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
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out.push_back('"');
}

void Json::dumpTo(std::string& out, int indent, int level) const {
    auto newline = [&](int lvl) {
        if (indent >= 0) {
            out.push_back('\n');
            out.append(static_cast<std::size_t>(indent * lvl), ' ');
        }
    };
    switch (type()) {
        case Type::Null: out += "null"; break;
        case Type::Bool: out += asBool() ? "true" : "false"; break;
        case Type::Int: out += std::to_string(asInt()); break;
        case Type::Double: {
            double d = asDouble();
            if (!std::isfinite(d)) { out += "null"; break; }
            char buf[64];
            auto res = std::to_chars(buf, buf + sizeof buf, d);  // shortest round-trip, locale independent
            std::string s(buf, res.ptr);
            if (s.find_first_of(".eE") == std::string::npos) s += ".0";
            out += s;
            break;
        }
        case Type::String: escapeString(out, std::get<std::string>(v_)); break;
        case Type::Array: {
            const auto& a = asArray();
            out.push_back('[');
            for (std::size_t i = 0; i < a.size(); ++i) {
                if (i) out.push_back(',');
                newline(level + 1);
                a[i].dumpTo(out, indent, level + 1);
            }
            if (!a.empty()) newline(level);
            out.push_back(']');
            break;
        }
        case Type::Object: {
            const auto& o = asObject();
            out.push_back('{');
            bool first = true;
            for (const auto& [k, v] : o) {
                if (!first) out.push_back(',');
                first = false;
                newline(level + 1);
                escapeString(out, k);
                out += indent >= 0 ? ": " : ":";
                v.dumpTo(out, indent, level + 1);
            }
            if (!o.empty()) newline(level);
            out.push_back('}');
            break;
        }
    }
}

std::string Json::dump(int indent) const {
    std::string out;
    dumpTo(out, indent, 0);
    return out;
}

namespace {
class Parser {
public:
    Parser(std::string_view t, const Json::Limits& l) : s_(t), lim_(l) {}
    Result<Json> run() {
        if (s_.size() > lim_.maxBytes) return Result<Json>::fail("json.too_large", "JSON input exceeds byte limit");
        skipWs();
        Json v;
        if (!value(v, 0)) return Result<Json>::fail(code_, msg_ + " at offset " + std::to_string(p_));
        skipWs();
        if (p_ != s_.size()) return Result<Json>::fail("json.trailing", "unexpected trailing characters at offset " + std::to_string(p_));
        return v;
    }

private:
    std::string_view s_;
    Json::Limits lim_;
    std::size_t p_ = 0;
    std::size_t elements_ = 0;
    std::string code_ = "json.syntax", msg_;

    bool fail(const char* code, const char* m) { code_ = code; msg_ = m; return false; }
    void skipWs() { while (p_ < s_.size() && (s_[p_] == ' ' || s_[p_] == '\n' || s_[p_] == '\r' || s_[p_] == '\t')) ++p_; }
    bool lit(std::string_view w) {
        if (s_.substr(p_, w.size()) == w) { p_ += w.size(); return true; }
        return false;
    }
    bool value(Json& out, int depth) {
        if (depth > lim_.maxDepth) return fail("json.too_deep", "nesting depth limit exceeded");
        if (++elements_ > lim_.maxElements) return fail("json.too_many", "element count limit exceeded");
        skipWs();
        if (p_ >= s_.size()) return fail("json.truncated", "unexpected end of input");
        char c = s_[p_];
        if (c == '{') return object(out, depth);
        if (c == '[') return array(out, depth);
        if (c == '"') { std::string str; if (!string(str)) return false; out = Json(std::move(str)); return true; }
        if (lit("true")) { out = Json(true); return true; }
        if (lit("false")) { out = Json(false); return true; }
        if (lit("null")) { out = Json(); return true; }
        return number(out);
    }
    bool number(Json& out) {
        std::size_t start = p_;
        bool isFloat = false;
        if (p_ < s_.size() && s_[p_] == '-') ++p_;
        if (p_ >= s_.size() || !(s_[p_] >= '0' && s_[p_] <= '9')) return fail("json.syntax", "invalid value");
        if (s_[p_] == '0') { ++p_; } else { while (p_ < s_.size() && s_[p_] >= '0' && s_[p_] <= '9') ++p_; }
        if (p_ < s_.size() && s_[p_] == '.') {
            isFloat = true; ++p_;
            if (p_ >= s_.size() || !(s_[p_] >= '0' && s_[p_] <= '9')) return fail("json.syntax", "invalid fraction");
            while (p_ < s_.size() && s_[p_] >= '0' && s_[p_] <= '9') ++p_;
        }
        if (p_ < s_.size() && (s_[p_] == 'e' || s_[p_] == 'E')) {
            isFloat = true; ++p_;
            if (p_ < s_.size() && (s_[p_] == '+' || s_[p_] == '-')) ++p_;
            if (p_ >= s_.size() || !(s_[p_] >= '0' && s_[p_] <= '9')) return fail("json.syntax", "invalid exponent");
            while (p_ < s_.size() && s_[p_] >= '0' && s_[p_] <= '9') ++p_;
        }
        const char* b = s_.data() + start;
        const char* e = s_.data() + p_;
        if (!isFloat) {
            std::int64_t i = 0;
            auto r = std::from_chars(b, e, i);
            if (r.ec == std::errc() && r.ptr == e) { out = Json(i); return true; }
            if (r.ec == std::errc::result_out_of_range && lim_.strictIntegers) {  // MG-1024
                p_ = start;
                return fail("json.int_range", "integer out of 64-bit range");
            }
        }
        double d = 0;
        auto r = std::from_chars(b, e, d);
        if (r.ec != std::errc() || r.ptr != e) return fail("json.syntax", "number out of range");
        out = Json(d);
        return true;
    }
    static void appendUtf8(std::string& o, std::uint32_t cp) {
        if (cp < 0x80) o.push_back(static_cast<char>(cp));
        else if (cp < 0x800) { o.push_back(static_cast<char>(0xC0 | (cp >> 6))); o.push_back(static_cast<char>(0x80 | (cp & 0x3F))); }
        else if (cp < 0x10000) { o.push_back(static_cast<char>(0xE0 | (cp >> 12))); o.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F))); o.push_back(static_cast<char>(0x80 | (cp & 0x3F))); }
        else { o.push_back(static_cast<char>(0xF0 | (cp >> 18))); o.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F))); o.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F))); o.push_back(static_cast<char>(0x80 | (cp & 0x3F))); }
    }
    bool hex4(std::uint32_t& v) {
        if (p_ + 4 > s_.size()) return fail("json.truncated", "truncated unicode escape");
        v = 0;
        for (int i = 0; i < 4; ++i) {
            char c = s_[p_++];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= static_cast<std::uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f') v |= static_cast<std::uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= static_cast<std::uint32_t>(c - 'A' + 10);
            else return fail("json.syntax", "invalid unicode escape");
        }
        return true;
    }
    bool string(std::string& out) {
        ++p_;  // opening quote
        while (true) {
            if (p_ >= s_.size()) return fail("json.truncated", "unterminated string");
            if (lim_.strictUtf8 && static_cast<unsigned char>(s_[p_]) >= 0x80) {  // MG-1024: raw bytes must be UTF-8
                std::size_t end = p_;
                while (end < s_.size() && static_cast<unsigned char>(s_[end]) >= 0x80) ++end;
                const std::string_view run = s_.substr(p_, end - p_);
                const auto bad = text::firstInvalidUtf8(run);
                if (bad != std::string_view::npos) {
                    p_ += bad;
                    return fail("json.utf8", "invalid UTF-8 in string");
                }
                out.append(run);  // validated once, copied whole, skipped past
                p_ = end;
                continue;
            }
            char c = s_[p_++];
            if (c == '"') return true;
            if (static_cast<unsigned char>(c) < 0x20) return fail("json.syntax", "control character in string");
            if (c != '\\') { out.push_back(c); continue; }
            if (p_ >= s_.size()) return fail("json.truncated", "unterminated escape");
            char e = s_[p_++];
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
                    std::uint32_t cp = 0;
                    if (!hex4(cp)) return false;
                    if (cp >= 0xD800 && cp <= 0xDBFF) {
                        if (p_ + 2 > s_.size() || s_[p_] != '\\' || s_[p_ + 1] != 'u') return fail("json.syntax", "unpaired surrogate");
                        p_ += 2;
                        std::uint32_t lo = 0;
                        if (!hex4(lo)) return false;
                        if (lo < 0xDC00 || lo > 0xDFFF) return fail("json.syntax", "invalid surrogate pair");
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                        return fail("json.syntax", "unpaired surrogate");
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default: return fail("json.syntax", "invalid escape");
            }
        }
    }
    bool array(Json& out, int depth) {
        ++p_;
        JsonArray a;
        skipWs();
        if (p_ < s_.size() && s_[p_] == ']') { ++p_; out = Json(std::move(a)); return true; }
        while (true) {
            Json v;
            if (!value(v, depth + 1)) return false;
            a.push_back(std::move(v));
            skipWs();
            if (p_ >= s_.size()) return fail("json.truncated", "unterminated array");
            if (s_[p_] == ',') { ++p_; continue; }
            if (s_[p_] == ']') { ++p_; break; }
            return fail("json.syntax", "expected ',' or ']'");
        }
        out = Json(std::move(a));
        return true;
    }
    bool object(Json& out, int depth) {
        ++p_;
        JsonObject o;
        skipWs();
        if (p_ < s_.size() && s_[p_] == '}') { ++p_; out = Json(std::move(o)); return true; }
        while (true) {
            skipWs();
            if (p_ >= s_.size()) return fail("json.truncated", "unterminated object");
            if (s_[p_] != '"') return fail("json.syntax", "expected string key");
            std::string key;
            if (!string(key)) return false;
            skipWs();
            if (p_ >= s_.size() || s_[p_] != ':') return fail("json.syntax", "expected ':'");
            ++p_;
            Json v;
            if (!value(v, depth + 1)) return false;
            if (o.count(key)) return fail("json.duplicate_key", "duplicate object key");
            o.emplace(std::move(key), std::move(v));
            skipWs();
            if (p_ >= s_.size()) return fail("json.truncated", "unterminated object");
            if (s_[p_] == ',') { ++p_; continue; }
            if (s_[p_] == '}') { ++p_; break; }
            return fail("json.syntax", "expected ',' or '}'");
        }
        out = Json(std::move(o));
        return true;
    }
};
}  // namespace

Result<Json> Json::parse(std::string_view text, const Limits& limits) { return Parser(text, limits).run(); }

Result<Json> Json::parseStrict(std::string_view text) {
    Limits l;
    l.strictIntegers = true;
    l.strictUtf8 = true;
    return parse(text, l);
}

Result<std::int64_t> Json::asIntExact() const {
    if (type() == Type::Int) return std::get<std::int64_t>(v_);
    static const char* const names[] = {"null", "bool", "int", "double", "string", "array", "object"};
    return Result<std::int64_t>::fail("json.not_int",
                                      std::string("not an integer value (") + names[static_cast<int>(type())] + ")");
}

Result<Json> Json::fromUint64(std::uint64_t v) {
    if (v > static_cast<std::uint64_t>(INT64_MAX))
        return Result<Json>::fail("json.int_range", "unsigned value above the signed 64-bit maximum");
    return Json(static_cast<std::int64_t>(v));
}

}  // namespace mg
