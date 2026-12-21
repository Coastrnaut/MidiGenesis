// MG-698 (R6-114): the independent schema oracle of `toolsafety fuzz`.
//
// Independence: this file was written from the keyword definitions alone (JSON Schema 2020-12 validation vocabulary:
// type, enum, const, minimum, maximum, exclusiveMinimum, exclusiveMaximum, minLength, maxLength (Unicode code points),
// pattern (ECMA-262 without flags, unanchored search; ^ and $ at the whole string only), items, minItems, maxItems, properties, required, additionalProperties,
// minProperties, maxProperties, anyOf, allOf, oneOf) and from RFC 8259 with RFC 7493 (I-JSON: UTF-8 text, unique member
// names). It does not call or share code with the product validators (src/mcp/protocol/schema_validator.cpp, the tool loop's
// input check, the core JSON parser), and its author did not read them while writing it. Unknown keywords are
// annotations and are ignored. Qt-free.
#include "studio_toolsafety.h"

#include <cmath>
#include <cstdint>
#include <map>
#include <regex>
#include <set>
#include <string>

namespace mg::studio {

namespace {

// ---------------- values ----------------
std::size_t codePoints(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s) n += (c & 0xC0) != 0x80 ? 1 : 0;
    return n;
}

bool isInteger(const Json& v) {
    if (v.isInt()) return true;
    if (v.type() != Json::Type::Double) return false;
    const double d = v.asDouble();
    return std::isfinite(d) && std::floor(d) == d;
}

double number(const Json& v) { return v.isInt() ? static_cast<double>(v.asInt()) : v.asDouble(); }

bool sameValue(const Json& a, const Json& b) {
    if (a.isNumber() && b.isNumber()) return number(a) == number(b);
    if (a.type() != b.type()) return false;
    switch (a.type()) {
        case Json::Type::Null: return true;
        case Json::Type::Bool: return a.asBool() == b.asBool();
        case Json::Type::String: return a.asString() == b.asString();
        case Json::Type::Array: {
            if (a.size() != b.size()) return false;
            for (std::size_t i = 0; i < a.size(); ++i)
                if (!sameValue(a.asArray()[i], b.asArray()[i])) return false;
            return true;
        }
        case Json::Type::Object: {
            if (a.size() != b.size()) return false;
            for (const auto& [k, v] : a.asObject())
                if (!b.contains(k) || !sameValue(v, b[k])) return false;
            return true;
        }
        default: return false;
    }
}

bool hasType(const Json& v, const std::string& t) {
    if (t == "null") return v.isNull();
    if (t == "boolean") return v.isBool();
    if (t == "integer") return isInteger(v);
    if (t == "number") return v.isNumber();
    if (t == "string") return v.isString();
    if (t == "array") return v.isArray();
    if (t == "object") return v.isObject();
    return false;
}

// Chore C5: ECMA-262 without the m flag puts ^ at offset 0 and $ at the end of the input only. Some STL versions read
// them as line anchors under std::regex::ECMAScript, so the oracle never lets the STL decide an anchor next to a line
// terminator: an outer ^ and/or $ is removed and the position is imposed with regex_match / match_continuous / a suffix
// match; anchors anywhere else, on a string holding a line terminator, accept nothing. Written in this file from the
// ECMA-262 definition; it calls no product code.
struct OraclePattern {
    std::regex full;
    std::regex inner;
    bool anchorsOnlyOuter = true;
    bool startAnchor = false;
    bool endAnchor = false;
    bool anyAnchor = false;
};

bool lineBreakIn(const std::string& s) {
    if (s.find_first_of("\r\n") != std::string::npos) return true;
    return s.find("\xE2\x80\xA8") != std::string::npos || s.find("\xE2\x80\xA9") != std::string::npos;
}

const OraclePattern* oraclePattern(const std::string& pattern) {
    static std::map<std::string, OraclePattern> cache;
    static std::set<std::string> unusable;
    if (unusable.count(pattern)) return nullptr;
    if (auto it = cache.find(pattern); it != cache.end()) return &it->second;
    OraclePattern op;
    try {
        op.full = std::regex(pattern, std::regex::ECMAScript);
        std::size_t start = 0, end = pattern.size();
        int nesting = 0;
        bool klass = false;
        for (std::size_t i = 0; i < pattern.size(); ++i) {
            const char c = pattern[i];
            if (c == '\\') { ++i; continue; }
            if (klass) { klass = c != ']'; continue; }
            if (c == '[') { klass = true; continue; }
            if (c == '(') ++nesting;
            if (c == ')') --nesting;
            if (c == '|' && nesting == 0) op.anchorsOnlyOuter = false;
            if (c != '^' && c != '$') continue;
            op.anyAnchor = true;
            if (c == '^' && i == 0) { op.startAnchor = true; start = 1; }
            else if (c == '$' && i + 1 == pattern.size() && nesting == 0) { op.endAnchor = true; end = i; }
            else op.anchorsOnlyOuter = false;
        }
        if (op.anyAnchor && op.anchorsOnlyOuter)
            op.inner = std::regex("(?:" + pattern.substr(start, end - start) + ")", std::regex::ECMAScript);
    } catch (const std::regex_error&) {
        unusable.insert(pattern);
        return nullptr;  // an unusable pattern accepts nothing
    }
    return &cache.emplace(pattern, std::move(op)).first->second;
}

bool patternFinds(const std::string& pattern, const std::string& s) {
    const OraclePattern* op = oraclePattern(pattern);
    if (!op) return false;
    if (!op->anyAnchor || !lineBreakIn(s)) return std::regex_search(s, op->full);
    if (!op->anchorsOnlyOuter) return false;
    if (op->startAnchor && op->endAnchor) return std::regex_match(s, op->inner);
    if (op->startAnchor) return std::regex_search(s, op->inner, std::regex_constants::match_continuous);
    for (auto from = s.begin();; ++from) {
        if (std::regex_match(from, s.end(), op->inner,
                             from == s.begin() ? std::regex_constants::match_default : std::regex_constants::match_prev_avail))
            return true;
        if (from == s.end()) return false;
    }
}

bool valid(const Json& schema, const Json& v);

bool validAll(const Json& list, const Json& v) {
    for (const auto& s : list.asArray())
        if (!valid(s, v)) return false;
    return true;
}

bool valid(const Json& schema, const Json& v) {
    if (schema.isBool()) return schema.asBool();
    if (!schema.isObject()) return true;
    if (schema.contains("type")) {
        const Json& t = schema["type"];
        bool any = false;
        if (t.isString()) any = hasType(v, t.asString());
        else
            for (const auto& x : t.asArray()) any = any || (x.isString() && hasType(v, x.asString()));
        if (!any) return false;
    }
    if (schema.contains("enum")) {
        bool found = false;
        for (const auto& e : schema["enum"].asArray()) found = found || sameValue(e, v);
        if (!found) return false;
    }
    if (schema.contains("const") && !sameValue(schema["const"], v)) return false;
    if (v.isNumber()) {
        const double x = number(v);
        if (schema["minimum"].isNumber() && x < number(schema["minimum"])) return false;
        if (schema["maximum"].isNumber() && x > number(schema["maximum"])) return false;
        if (schema["exclusiveMinimum"].isNumber() && x <= number(schema["exclusiveMinimum"])) return false;
        if (schema["exclusiveMaximum"].isNumber() && x >= number(schema["exclusiveMaximum"])) return false;
    }
    if (v.isString()) {
        const std::size_t n = codePoints(v.asString());
        if (schema["minLength"].isNumber() && static_cast<double>(n) < number(schema["minLength"])) return false;
        if (schema["maxLength"].isNumber() && static_cast<double>(n) > number(schema["maxLength"])) return false;
        if (schema["pattern"].isString() && !patternFinds(schema["pattern"].asString(), v.asString())) return false;
    }
    if (v.isArray()) {
        const double n = static_cast<double>(v.size());
        if (schema["minItems"].isNumber() && n < number(schema["minItems"])) return false;
        if (schema["maxItems"].isNumber() && n > number(schema["maxItems"])) return false;
        if (schema.contains("items") && (schema["items"].isObject() || schema["items"].isBool()))
            for (const auto& item : v.asArray())
                if (!valid(schema["items"], item)) return false;
    }
    if (v.isObject()) {
        const double n = static_cast<double>(v.size());
        if (schema["minProperties"].isNumber() && n < number(schema["minProperties"])) return false;
        if (schema["maxProperties"].isNumber() && n > number(schema["maxProperties"])) return false;
        for (const auto& r : schema["required"].asArray())
            if (!r.isString() || !v.contains(r.asString())) return false;
        const Json& props = schema["properties"];
        for (const auto& [k, x] : v.asObject()) {
            if (props.isObject() && props.contains(k)) {
                if (!valid(props[k], x)) return false;
            } else if (schema.contains("additionalProperties")) {
                if (!valid(schema["additionalProperties"], x)) return false;
            }
        }
    }
    if (schema.contains("allOf") && !validAll(schema["allOf"], v)) return false;
    if (schema.contains("anyOf")) {
        bool any = false;
        for (const auto& s : schema["anyOf"].asArray()) any = any || valid(s, v);
        if (!any) return false;
    }
    if (schema.contains("oneOf")) {
        int count = 0;
        for (const auto& s : schema["oneOf"].asArray()) count += valid(s, v) ? 1 : 0;
        if (count != 1) return false;
    }
    return true;
}

// ---------------- the oracle's own text parser (RFC 8259 + RFC 7493) ----------------
bool utf8Valid(const std::string& s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        std::size_t len = 0;
        std::uint32_t cp = 0;
        if (c < 0x80) {
            ++i;
            continue;
        }
        if ((c & 0xE0) == 0xC0) len = 2, cp = c & 0x1F;
        else if ((c & 0xF0) == 0xE0) len = 3, cp = c & 0x0F;
        else if ((c & 0xF8) == 0xF0) len = 4, cp = c & 0x07;
        else return false;
        if (i + len > s.size()) return false;
        for (std::size_t k = 1; k < len; ++k) {
            const auto d = static_cast<unsigned char>(s[i + k]);
            if ((d & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (d & 0x3F);
        }
        if ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800) || (len == 4 && cp < 0x10000) || cp > 0x10FFFF ||
            (cp >= 0xD800 && cp <= 0xDFFF))
            return false;
        i += len;
    }
    return true;
}

void appendUtf8(std::string& out, std::uint32_t cp) {
    if (cp < 0x80) out += static_cast<char>(cp);
    else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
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

class TextParser {
public:
    explicit TextParser(const std::string& t) : t_(t) {}

    bool document(Json& out) {
        ws();
        if (!value(out, 0)) return false;
        ws();
        return p_ == t_.size();
    }

private:
    const std::string& t_;
    std::size_t p_ = 0;

    void ws() {
        while (p_ < t_.size() && (t_[p_] == ' ' || t_[p_] == '\t' || t_[p_] == '\n' || t_[p_] == '\r')) ++p_;
    }
    bool lit(const char* w) {
        const std::string s(w);
        if (t_.compare(p_, s.size(), s) != 0) return false;
        p_ += s.size();
        return true;
    }
    bool value(Json& out, int depth) {
        if (p_ >= t_.size()) return false;
        const char c = t_[p_];
        if ((c == '{' || c == '[') && depth >= kOracleMaxDepth) return false;  // MG-2141: bounded recursion
        if (c == '{') return object(out, depth);
        if (c == '[') return array(out, depth);
        if (c == '"') {
            std::string s;
            if (!string(s)) return false;
            out = Json(std::move(s));
            return true;
        }
        if (c == 't') return lit("true") && (out = Json(true), true);
        if (c == 'f') return lit("false") && (out = Json(false), true);
        if (c == 'n') return lit("null") && (out = Json(), true);
        return numberText(out);
    }
    bool digits() {
        const std::size_t s = p_;
        while (p_ < t_.size() && t_[p_] >= '0' && t_[p_] <= '9') ++p_;
        return p_ > s;
    }
    bool numberText(Json& out) {
        const std::size_t start = p_;
        if (p_ < t_.size() && t_[p_] == '-') ++p_;
        if (p_ < t_.size() && t_[p_] == '0') ++p_;
        else if (!digits()) return false;
        bool integral = true;
        if (p_ < t_.size() && t_[p_] == '.') {
            ++p_;
            integral = false;
            if (!digits()) return false;
        }
        if (p_ < t_.size() && (t_[p_] == 'e' || t_[p_] == 'E')) {
            ++p_;
            integral = false;
            if (p_ < t_.size() && (t_[p_] == '+' || t_[p_] == '-')) ++p_;
            if (!digits()) return false;
        }
        const std::string text = t_.substr(start, p_ - start);
        if (integral) {
            try {
                out = Json(static_cast<std::int64_t>(std::stoll(text)));
                return true;
            } catch (...) {
            }
        }
        try {
            out = Json(std::stod(text));
        } catch (...) {
            return false;
        }
        return true;
    }
    bool hex4(std::uint32_t& v) {
        if (p_ + 4 > t_.size()) return false;
        v = 0;
        for (int k = 0; k < 4; ++k) {
            const char h = t_[p_++];
            v <<= 4;
            if (h >= '0' && h <= '9') v |= static_cast<std::uint32_t>(h - '0');
            else if (h >= 'a' && h <= 'f') v |= static_cast<std::uint32_t>(h - 'a' + 10);
            else if (h >= 'A' && h <= 'F') v |= static_cast<std::uint32_t>(h - 'A' + 10);
            else return false;
        }
        return true;
    }
    bool string(std::string& out) {
        ++p_;  // opening quote
        while (p_ < t_.size()) {
            const auto c = static_cast<unsigned char>(t_[p_]);
            if (c == '"') {
                ++p_;
                return true;
            }
            if (c < 0x20) return false;  // RFC 8259: control characters must be escaped
            if (c != '\\') {
                out += static_cast<char>(c);
                ++p_;
                continue;
            }
            if (++p_ >= t_.size()) return false;
            const char e = t_[p_++];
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
                    std::uint32_t cp = 0;
                    if (!hex4(cp)) return false;
                    if (cp >= 0xD800 && cp <= 0xDBFF) {  // I-JSON: a high surrogate must pair with a low one
                        std::uint32_t lo = 0;
                        if (!lit("\\u") || !hex4(lo) || lo < 0xDC00 || lo > 0xDFFF) return false;
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                        return false;
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default: return false;
            }
        }
        return false;
    }
    bool array(Json& out, int depth) {
        ++p_;
        out = Json::array();
        ws();
        if (p_ < t_.size() && t_[p_] == ']') {
            ++p_;
            return true;
        }
        for (;;) {
            ws();
            Json v;
            if (!value(v, depth + 1)) return false;
            out.push(std::move(v));
            ws();
            if (p_ >= t_.size()) return false;
            if (t_[p_] == ',') {
                ++p_;
                continue;
            }
            if (t_[p_] == ']') {
                ++p_;
                return true;
            }
            return false;
        }
    }
    bool object(Json& out, int depth) {
        ++p_;
        out = Json::object();
        std::set<std::string> names;
        ws();
        if (p_ < t_.size() && t_[p_] == '}') {
            ++p_;
            return true;
        }
        for (;;) {
            ws();
            if (p_ >= t_.size() || t_[p_] != '"') return false;
            std::string key;
            if (!string(key)) return false;
            if (!names.insert(key).second) return false;  // I-JSON: member names are unique
            ws();
            if (p_ >= t_.size() || t_[p_] != ':') return false;
            ++p_;
            ws();
            Json v;
            if (!value(v, depth + 1)) return false;
            out[key] = std::move(v);
            ws();
            if (p_ >= t_.size()) return false;
            if (t_[p_] == ',') {
                ++p_;
                continue;
            }
            if (t_[p_] == '}') {
                ++p_;
                return true;
            }
            return false;
        }
    }
};

std::string fromHex(const std::string& h) {
    std::string out;
    for (std::size_t i = 0; i + 1 < h.size(); i += 2) out += static_cast<char>(std::stoi(h.substr(i, 2), nullptr, 16));
    return out;
}

}  // namespace

bool oracleValid(const Json& schema, const Json& value) { return valid(schema, value); }

bool oracleTextValid(const Json& schema, const std::string& text) {
    if (!utf8Valid(text)) return false;
    Json v;
    if (!TextParser(text).document(v)) return false;
    return valid(schema, v);
}

Json oracleSelfTest(const Json& document) {
    Json failures = Json::array();
    int total = 0, passed = 0;
    auto failure = [&](const std::string& id, const Json& expected, const Json& got) {
        Json f = Json::object();
        f["id"] = Json(id);
        f["expected"] = expected;
        f["got"] = got;
        failures.push(std::move(f));
    };
    if (document["format"].asString() != kOracleSelfTestFormat || document["version"].asInt() != 1 || !document["cases"].isArray()) {
        failure("document", Json("mg.toolsafety.oracle_selftest v1"), Json(document["format"].asString()));
    } else {
        for (const auto& c : document["cases"].asArray()) {
            ++total;
            const std::string id = c["id"].asString();
            if (!c["valid"].isBool() || !(c.contains("value") || c["text"].isString() || c["text_hex"].isString())) {
                failure(id, Json("a labelled case"), Json());
                continue;
            }
            bool got = false;
            if (c["text"].isString()) got = oracleTextValid(c["schema"], c["text"].asString());
            else if (c["text_hex"].isString()) got = oracleTextValid(c["schema"], fromHex(c["text_hex"].asString()));
            else got = oracleValid(c["schema"], c["value"]);
            if (got == c["valid"].asBool()) ++passed;
            else failure(id, c["valid"], Json(got));
        }
    }
    Json r = Json::object();
    r["total"] = Json(total);
    r["passed"] = Json(passed);
    r["failures"] = failures;
    return r;
}

}  // namespace mg::studio
