// Python-compatible JSON and text helpers of batch R6-268 (MG-844); see ux_json.h.
#include "ux_json.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <system_error>

namespace mg::repo_check::ux {

// ---------------------------------------------------------------- value

PJ PJ::string(std::string v) {
    PJ p;
    p.t = T::Str;
    p.s = std::move(v);
    return p;
}
PJ PJ::integer(std::int64_t v) {
    PJ p;
    p.t = T::Int;
    p.i = v;
    return p;
}
PJ PJ::boolean(bool v) {
    PJ p;
    p.t = T::Bool;
    p.b = v;
    return p;
}
PJ PJ::arr(std::vector<PJ> v) {
    PJ p;
    p.t = T::Arr;
    p.a = std::move(v);
    return p;
}
PJ PJ::obj() {
    PJ p;
    p.t = T::Obj;
    return p;
}
PJ PJ::strList(const std::vector<std::string>& v) {
    PJ p = arr();
    for (const auto& x : v) p.a.push_back(string(x));
    return p;
}

const PJ* PJ::get(std::string_view key) const {
    if (t != T::Obj) return nullptr;
    for (const auto& kv : o)
        if (kv.first == key) return &kv.second;
    return nullptr;
}
PJ* PJ::get(std::string_view key) {
    if (t != T::Obj) return nullptr;
    for (auto& kv : o)
        if (kv.first == key) return &kv.second;
    return nullptr;
}
PJ& PJ::set(const std::string& key, PJ v) {
    if (t != T::Obj) {
        *this = obj();
    }
    for (auto& kv : o)
        if (kv.first == key) {
            kv.second = std::move(v);
            return kv.second;
        }
    o.emplace_back(key, std::move(v));
    return o.back().second;
}
bool PJ::erase(std::string_view key) {
    if (t != T::Obj) return false;
    for (auto it = o.begin(); it != o.end(); ++it)
        if (it->first == key) {
            o.erase(it);
            return true;
        }
    return false;
}
std::string PJ::str(std::string_view key, const std::string& def) const {
    const PJ* v = get(key);
    return v && v->t == T::Str ? v->s : def;
}
bool PJ::truthy() const {
    switch (t) {
        case T::Null: return false;
        case T::Bool: return b;
        case T::Int: return i != 0;
        case T::Float: return d != 0.0;
        case T::Str: return !s.empty();
        case T::Arr: return !a.empty();
        case T::Obj: return !o.empty();
    }
    return false;
}
const std::vector<PJ>& PJ::list() const {
    static const std::vector<PJ> empty;
    return t == T::Arr ? a : empty;
}

namespace {
bool numeric(const PJ& v, double* out) {
    if (v.t == PJ::T::Int) *out = static_cast<double>(v.i);
    else if (v.t == PJ::T::Float) *out = v.d;
    else if (v.t == PJ::T::Bool) *out = v.b ? 1.0 : 0.0;
    else return false;
    return true;
}
}  // namespace

bool pyEqual(const PJ& x, const PJ& y) {
    double dx = 0, dy = 0;
    if (numeric(x, &dx) && numeric(y, &dy)) {
        if (x.t == PJ::T::Float || y.t == PJ::T::Float) return dx == dy;
        const std::int64_t ix = x.t == PJ::T::Bool ? (x.b ? 1 : 0) : x.i;
        const std::int64_t iy = y.t == PJ::T::Bool ? (y.b ? 1 : 0) : y.i;
        return ix == iy;
    }
    if (x.t != y.t) return false;
    switch (x.t) {
        case PJ::T::Null: return true;
        case PJ::T::Str: return x.s == y.s;
        case PJ::T::Arr:
            if (x.a.size() != y.a.size()) return false;
            for (std::size_t k = 0; k < x.a.size(); ++k)
                if (!pyEqual(x.a[k], y.a[k])) return false;
            return true;
        case PJ::T::Obj:
            if (x.o.size() != y.o.size()) return false;
            for (const auto& kv : x.o) {
                const PJ* other = y.get(kv.first);
                if (!other || !pyEqual(kv.second, *other)) return false;
            }
            return true;
        default: return false;
    }
}

// ---------------------------------------------------------------- writer

namespace {

void escapeTo(std::string& out, std::string_view s) {
    out += '"';
    for (const char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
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
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    out += buf;
                } else {
                    out += ch;
                }
        }
    }
    out += '"';
}

std::string floatRepr(double d) {
    if (std::isnan(d)) return "NaN";
    if (std::isinf(d)) return d > 0 ? "Infinity" : "-Infinity";
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, d, std::chars_format::scientific);
    std::string sci(buf, r.ptr);
    const auto epos = sci.find('e');
    std::string mant = sci.substr(0, epos);
    const int exp = std::stoi(sci.substr(epos + 1));
    const bool neg = !mant.empty() && mant[0] == '-';
    if (neg) mant.erase(0, 1);
    std::string digits;
    for (const char c : mant)
        if (c != '.') digits += c;
    std::string out;
    if (exp >= -4 && exp < 16) {
        if (exp >= 0) {
            if (static_cast<int>(digits.size()) <= exp + 1) {
                out = digits + std::string(static_cast<std::size_t>(exp + 1) - digits.size(), '0') + ".0";
            } else {
                out = digits.substr(0, static_cast<std::size_t>(exp + 1)) + "." + digits.substr(static_cast<std::size_t>(exp + 1));
            }
        } else {
            out = "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
        }
    } else {
        out = digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        char e[16];
        std::snprintf(e, sizeof e, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
        out += e;
    }
    return neg ? "-" + out : out;
}

void dumpTo(std::string& out, const PJ& v, int indent, int level, bool sortKeys) {
    switch (v.t) {
        case PJ::T::Null: out += "null"; return;
        case PJ::T::Bool: out += v.b ? "true" : "false"; return;
        case PJ::T::Int: out += std::to_string(v.i); return;
        case PJ::T::Float: out += floatRepr(v.d); return;
        case PJ::T::Str: escapeTo(out, v.s); return;
        case PJ::T::Arr:
        case PJ::T::Obj: break;
    }
    const bool isArr = v.t == PJ::T::Arr;
    const std::size_t n = isArr ? v.a.size() : v.o.size();
    if (n == 0) {
        out += isArr ? "[]" : "{}";
        return;
    }
    out += isArr ? '[' : '{';
    const std::string inner = indent >= 0 ? "\n" + std::string(static_cast<std::size_t>(indent * (level + 1)), ' ') : "";
    const std::string sep = indent >= 0 ? "," + inner : ", ";
    std::vector<const std::pair<std::string, PJ>*> items;
    if (!isArr) {
        for (const auto& kv : v.o) items.push_back(&kv);
        if (sortKeys)
            std::stable_sort(items.begin(), items.end(), [](auto* x, auto* y) { return x->first < y->first; });
    }
    out += inner;
    for (std::size_t k = 0; k < n; ++k) {
        if (k) out += sep;
        if (isArr) {
            dumpTo(out, v.a[k], indent, level + 1, sortKeys);
        } else {
            escapeTo(out, items[k]->first);
            out += ": ";
            dumpTo(out, items[k]->second, indent, level + 1, sortKeys);
        }
    }
    if (indent >= 0) out += "\n" + std::string(static_cast<std::size_t>(indent * level), ' ');
    out += isArr ? ']' : '}';
}

}  // namespace

std::string dumps(const PJ& v, int indent) {
    std::string out;
    dumpTo(out, v, indent, 0, false);
    return out;
}

std::string canonical(const PJ& v) {
    std::string out;
    dumpTo(out, v, -1, 0, true);
    return out;
}

// ---------------------------------------------------------------- parser (Python json semantics and messages)

namespace {

struct Fail {
    std::string msg;
    std::size_t pos;
};

class Parser {
public:
    explicit Parser(std::string_view t) : t_(t) {}

    PJ document() {
        std::size_t p = ws(0);
        PJ v = value(p);
        p = ws(p);
        if (p != t_.size()) throw Fail{"Extra data", p};
        return v;
    }

private:
    std::string_view t_;

    std::size_t ws(std::size_t p) const {
        while (p < t_.size() && (t_[p] == ' ' || t_[p] == '\t' || t_[p] == '\n' || t_[p] == '\r')) ++p;
        return p;
    }

    PJ value(std::size_t& p) {
        if (p >= t_.size()) throw Fail{"Expecting value", p};
        const char c = t_[p];
        if (c == '"') return PJ::string(string(p));
        if (c == '{') return object(p);
        if (c == '[') return array(p);
        if (t_.substr(p, 4) == "null") {
            p += 4;
            return PJ();
        }
        if (t_.substr(p, 4) == "true") {
            p += 4;
            return PJ::boolean(true);
        }
        if (t_.substr(p, 5) == "false") {
            p += 5;
            return PJ::boolean(false);
        }
        if (t_.substr(p, 3) == "NaN") {
            p += 3;
            PJ v;
            v.t = PJ::T::Float;
            v.d = std::nan("");
            return v;
        }
        if (t_.substr(p, 8) == "Infinity" || t_.substr(p, 9) == "-Infinity") {
            const bool neg = c == '-';
            p += neg ? 9 : 8;
            PJ v;
            v.t = PJ::T::Float;
            v.d = neg ? -HUGE_VAL : HUGE_VAL;
            return v;
        }
        return number(p);
    }

    PJ number(std::size_t& p) {
        // Python NUMBER_RE: (-?(?:0|[1-9]\d*))(\.\d+)?([eE][-+]?\d+)?
        std::size_t q = p;
        if (q < t_.size() && t_[q] == '-') ++q;
        if (q < t_.size() && t_[q] == '0') {
            ++q;
        } else if (q < t_.size() && t_[q] >= '1' && t_[q] <= '9') {
            while (q < t_.size() && isDigit(t_[q])) ++q;
        } else {
            throw Fail{"Expecting value", p};
        }
        bool isFloat = false;
        if (q + 1 < t_.size() && t_[q] == '.' && isDigit(t_[q + 1])) {
            q += 2;
            while (q < t_.size() && isDigit(t_[q])) ++q;
            isFloat = true;
        }
        if (q < t_.size() && (t_[q] == 'e' || t_[q] == 'E')) {
            std::size_t r = q + 1;
            if (r < t_.size() && (t_[r] == '+' || t_[r] == '-')) ++r;
            if (r < t_.size() && isDigit(t_[r])) {
                while (r < t_.size() && isDigit(t_[r])) ++r;
                q = r;
                isFloat = true;
            }
        }
        const std::string text(t_.substr(p, q - p));
        p = q;
        PJ v;
        if (isFloat) {
            v.t = PJ::T::Float;
            v.d = std::strtod(text.c_str(), nullptr);
        } else {
            v.t = PJ::T::Int;
            std::from_chars(text.data(), text.data() + text.size(), v.i);
        }
        return v;
    }

    static void appendUtf8(std::string& out, std::uint32_t cp) {
        if (cp < 0x80) {
            out += static_cast<char>(cp);
        } else if (cp < 0x800) {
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

    int hex4(std::size_t p) const {
        if (p + 4 > t_.size()) return -1;
        int v = 0;
        for (std::size_t k = p; k < p + 4; ++k) {
            const char c = t_[k];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= c - '0';
            else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
            else return -1;
        }
        return v;
    }

    std::string string(std::size_t& p) {
        const std::size_t begin = p;  // the opening quote
        std::size_t q = p + 1;
        std::string out;
        for (;;) {
            if (q >= t_.size()) throw Fail{"Unterminated string starting at", begin};
            const char c = t_[q];
            if (c == '"') {
                p = q + 1;
                return out;
            }
            if (static_cast<unsigned char>(c) < 0x20) throw Fail{"Invalid control character at", q};
            if (c != '\\') {
                out += c;
                ++q;
                continue;
            }
            if (q + 1 >= t_.size()) throw Fail{"Unterminated string starting at", begin};
            const char e = t_[q + 1];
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
                    int cp = hex4(q + 2);
                    if (cp < 0) throw Fail{"Invalid \\uXXXX escape", q};
                    std::size_t next = q + 6;
                    if (cp >= 0xD800 && cp <= 0xDBFF && next + 1 < t_.size() && t_[next] == '\\' && t_[next + 1] == 'u') {
                        const int lo = hex4(next + 2);
                        if (lo < 0) throw Fail{"Invalid \\uXXXX escape", next};
                        if (lo >= 0xDC00 && lo <= 0xDFFF) {
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            next += 6;
                        }
                    }
                    appendUtf8(out, static_cast<std::uint32_t>(cp));
                    q = next;
                    continue;
                }
                default: throw Fail{"Invalid \\escape", q};
            }
            q += 2;
        }
    }

    PJ object(std::size_t& p) {
        PJ v = PJ::obj();
        std::size_t q = ws(p + 1);
        if (q < t_.size() && t_[q] == '}') {
            p = q + 1;
            return v;
        }
        for (;;) {
            if (q >= t_.size() || t_[q] != '"') throw Fail{"Expecting property name enclosed in double quotes", q};
            std::string key = string(q);
            q = ws(q);
            if (q >= t_.size() || t_[q] != ':') throw Fail{"Expecting ':' delimiter", q};
            q = ws(q + 1);
            PJ val = value(q);
            v.set(key, std::move(val));
            q = ws(q);
            if (q < t_.size() && t_[q] == '}') {
                p = q + 1;
                return v;
            }
            if (q >= t_.size() || t_[q] != ',') throw Fail{"Expecting ',' delimiter", q};
            q = ws(q + 1);
        }
    }

    PJ array(std::size_t& p) {
        PJ v = PJ::arr();
        std::size_t q = ws(p + 1);
        if (q < t_.size() && t_[q] == ']') {
            p = q + 1;
            return v;
        }
        for (;;) {
            v.a.push_back(value(q));
            q = ws(q);
            if (q < t_.size() && t_[q] == ']') {
                p = q + 1;
                return v;
            }
            if (q >= t_.size() || t_[q] != ',') throw Fail{"Expecting ',' delimiter", q};
            q = ws(q + 1);
        }
    }
};

}  // namespace

Parsed parse(std::string_view text) {
    Parsed r;
    try {
        r.value = Parser(text).document();
    } catch (const Fail& f) {
        // Python counts characters (code points); line and column follow JSONDecodeError.
        const std::string_view before = text.substr(0, f.pos);
        const std::size_t pos = codePoints(before);
        std::size_t line = 1;
        for (const char c : before)
            if (c == '\n') ++line;
        const auto nl = before.rfind('\n');
        const std::size_t col = nl == std::string_view::npos ? pos + 1 : codePoints(before.substr(nl));
        r.error = f.msg + ": line " + std::to_string(line) + " column " + std::to_string(col) + " (char " +
                  std::to_string(pos) + ")";
    }
    return r;
}

// ---------------------------------------------------------------- Python helpers

std::string pyRepr(std::string_view s) {
    const bool hasSingle = s.find('\'') != std::string_view::npos;
    const bool hasDouble = s.find('"') != std::string_view::npos;
    const char q = hasSingle && !hasDouble ? '"' : '\'';
    std::string out(1, q);
    for (const char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (ch == '\\') out += "\\\\";
        else if (ch == q) out += std::string("\\") + q;
        else if (ch == '\n') out += "\\n";
        else if (ch == '\r') out += "\\r";
        else if (ch == '\t') out += "\\t";
        else if (c < 0x20 || c == 0x7F) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", c);
            out += buf;
        } else {
            out += ch;
        }
    }
    out += q;
    return out;
}

std::string pyReprList(const std::vector<std::string>& v) {
    std::string out = "[";
    for (std::size_t k = 0; k < v.size(); ++k) {
        if (k) out += ", ";
        out += pyRepr(v[k]);
    }
    return out + "]";
}

std::string pyStr(const PJ& v) {
    switch (v.t) {
        case PJ::T::Null: return "None";
        case PJ::T::Bool: return v.b ? "True" : "False";
        case PJ::T::Int: return std::to_string(v.i);
        case PJ::T::Float: return floatRepr(v.d);
        case PJ::T::Str: return v.s;
        case PJ::T::Arr: {
            std::string out = "[";
            for (std::size_t k = 0; k < v.a.size(); ++k) {
                if (k) out += ", ";
                out += v.a[k].t == PJ::T::Str ? pyRepr(v.a[k].s) : pyStr(v.a[k]);
            }
            return out + "]";
        }
        case PJ::T::Obj: {
            std::string out = "{";
            for (std::size_t k = 0; k < v.o.size(); ++k) {
                if (k) out += ", ";
                out += pyRepr(v.o[k].first) + ": " +
                       (v.o[k].second.t == PJ::T::Str ? pyRepr(v.o[k].second.s) : pyStr(v.o[k].second));
            }
            return out + "}";
        }
    }
    return {};
}

std::string nativePath(const fs::path& p) {
    fs::path q = p;
    q.make_preferred();
    const auto u8 = q.u8string();
    return std::string(u8.begin(), u8.end());
}

std::string notFoundError(const fs::path& p) { return "[Errno 2] No such file or directory: " + pyRepr(nativePath(p)); }

std::optional<std::string> readUniversal(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string raw = ss.str();
    std::string out;
    out.reserve(raw.size());
    for (std::size_t k = 0; k < raw.size(); ++k) {
        if (raw[k] == '\r') {
            out += '\n';
            if (k + 1 < raw.size() && raw[k + 1] == '\n') ++k;
        } else {
            out += raw[k];
        }
    }
    return out;
}

bool writeLf(const fs::path& p, std::string_view text) {
    std::error_code ec;
    if (p.has_parent_path()) fs::create_directories(p.parent_path(), ec);
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(out);
}

std::vector<fs::path> listDir(const fs::path& dir, bool (*match)(const std::string& name)) {
    std::vector<std::pair<std::string, fs::path>> found;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code ec2;
        if (!it->is_regular_file(ec2)) continue;
        const auto u8 = it->path().filename().u8string();
        const std::string name(u8.begin(), u8.end());
        if (!match(name)) continue;
        found.emplace_back(mg::platform::kCaseInsensitiveFileNames ? pyLower(name) : name, it->path());
    }
    std::sort(found.begin(), found.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    std::vector<fs::path> out;
    for (auto& f : found) out.push_back(f.second);
    return out;
}

bool isWord(char c) {
    const unsigned char u = static_cast<unsigned char>(c);
    return u >= 0x80 || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}
bool isSpace(char c) {
    const unsigned char u = static_cast<unsigned char>(c);
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f' || (u >= 0x1C && u <= 0x1F);
}
bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isUpper(char c) { return c >= 'A' && c <= 'Z'; }
bool isLower(char c) { return c >= 'a' && c <= 'z'; }
bool isAlpha(char c) { return isUpper(c) || isLower(c); }
bool isAlnum(char c) { return isAlpha(c) || isDigit(c); }

std::string pyStrip(std::string_view s) {
    std::size_t b = 0, e = s.size();
    while (b < e && isSpace(s[b])) ++b;
    while (e > b && isSpace(s[e - 1])) --e;
    return std::string(s.substr(b, e - b));
}
std::string pyLower(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (isUpper(c)) c = static_cast<char>(c - 'A' + 'a');
    return out;
}
std::size_t codePoints(std::string_view s) {
    std::size_t n = 0;
    for (const char c : s)
        if ((static_cast<unsigned char>(c) & 0xC0) != 0x80) ++n;
    return n;
}
std::size_t skipSpace(std::string_view s, std::size_t pos) {
    while (pos < s.size() && isSpace(s[pos])) ++pos;
    return pos;
}
std::size_t wordEnd(std::string_view s, std::size_t pos) {
    while (pos < s.size() && isWord(s[pos])) ++pos;
    return pos;
}
std::string replaceAll(std::string s, std::string_view from, std::string_view to) {
    if (from.empty()) return s;
    std::size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}
std::string join(const std::vector<std::string>& v, std::string_view sep) {
    std::string out;
    for (std::size_t k = 0; k < v.size(); ++k) {
        if (k) out += sep;
        out += v[k];
    }
    return out;
}
bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
bool endsWith(std::string_view s, std::string_view p) { return s.size() >= p.size() && s.substr(s.size() - p.size()) == p; }

}  // namespace mg::repo_check::ux
