// MG-3570: Python-equal text and number helpers of the MG Chart reader (include/midigenesis/mgl/chart_text.h).
#include "midigenesis/mgl/chart_text.h"

#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace mg::chart::py {

void raise(const char* kind, std::string message) { throw PyError{kind, std::move(message)}; }

namespace {

void putUtf8(std::string& out, char32_t cp) {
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

// One code point of valid UTF-8 (decodeText's output) at i; n receives its byte length.
char32_t cpAt(std::string_view s, std::size_t i, std::size_t& n) {
    const auto b = static_cast<unsigned char>(s[i]);
    if (b < 0x80 || i + 1 >= s.size()) {
        n = 1;
        return b;
    }
    if (b < 0xE0) {
        n = 2;
        return (static_cast<char32_t>(b & 0x1F) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3F);
    }
    if (b < 0xF0 && i + 2 < s.size()) {
        n = 3;
        return (static_cast<char32_t>(b & 0x0F) << 12) | (static_cast<char32_t>(static_cast<unsigned char>(s[i + 1]) & 0x3F) << 6) |
               (static_cast<unsigned char>(s[i + 2]) & 0x3F);
    }
    if (i + 3 < s.size()) {
        n = 4;
        return (static_cast<char32_t>(b & 0x07) << 18) | (static_cast<char32_t>(static_cast<unsigned char>(s[i + 1]) & 0x3F) << 12) |
               (static_cast<char32_t>(static_cast<unsigned char>(s[i + 2]) & 0x3F) << 6) | (static_cast<unsigned char>(s[i + 3]) & 0x3F);
    }
    n = 1;
    return b;
}

bool isAsciiDigit(char c) { return c >= '0' && c <= '9'; }

}  // namespace

std::string decodeText(std::string_view in) {
    std::string out;
    out.reserve(in.size());
    std::size_t i = 0;
    const auto at = [&](std::size_t k) { return static_cast<unsigned char>(in[k]); };
    while (i < in.size()) {
        const unsigned char b = at(i);
        if (b < 0x80) {
            if (b == '\r') {  // universal newlines
                out += '\n';
                i += (i + 1 < in.size() && in[i + 1] == '\n') ? 2 : 1;
                continue;
            }
            out += static_cast<char>(b);
            ++i;
            continue;
        }
        int need = 0;
        unsigned char lo = 0x80, hi = 0xBF;
        if (b >= 0xC2 && b <= 0xDF) need = 1;
        else if (b >= 0xE0 && b <= 0xEF) {
            need = 2;
            if (b == 0xE0) lo = 0xA0;
            if (b == 0xED) hi = 0x9F;
        } else if (b >= 0xF0 && b <= 0xF4) {
            need = 3;
            if (b == 0xF0) lo = 0x90;
            if (b == 0xF4) hi = 0x8F;
        }
        if (need == 0) {  // invalid start byte
            putUtf8(out, 0xFFFD);
            ++i;
            continue;
        }
        std::size_t k = 1;
        bool okSeq = true;
        for (; k <= static_cast<std::size_t>(need); ++k) {
            if (i + k >= in.size()) {
                okSeq = false;
                break;
            }
            const unsigned char c = at(i + k);
            const unsigned char l = k == 1 ? lo : 0x80, h = k == 1 ? hi : 0xBF;
            if (c < l || c > h) {
                okSeq = false;
                break;
            }
        }
        if (!okSeq) {  // the maximal valid prefix becomes one replacement character
            putUtf8(out, 0xFFFD);
            i += k;
            continue;
        }
        out.append(in.substr(i, static_cast<std::size_t>(need) + 1));
        i += static_cast<std::size_t>(need) + 1;
    }
    return out;
}

std::vector<std::string> splitlines(std::string_view s) {
    std::vector<std::string> out;
    std::size_t start = 0, i = 0;
    while (i < s.size()) {
        std::size_t n = 1;
        const char32_t cp = cpAt(s, i, n);
        bool brk = cp == '\n' || cp == '\r' || cp == 0x0B || cp == 0x0C || cp == 0x1C || cp == 0x1D || cp == 0x1E || cp == 0x85 ||
                   cp == 0x2028 || cp == 0x2029;
        if (brk) {
            out.emplace_back(s.substr(start, i - start));
            if (cp == '\r' && i + 1 < s.size() && s[i + 1] == '\n') n = 2;
            i += n;
            start = i;
        } else {
            i += n;
        }
    }
    if (start < s.size()) out.emplace_back(s.substr(start));
    return out;
}

bool isSpace(char32_t c) {
    return (c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x20) || c == 0x85 || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) ||
           c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000;
}

std::size_t spaceAt(std::string_view s, std::size_t i) {
    if (i >= s.size()) return 0;
    std::size_t n = 1;
    return isSpace(cpAt(s, i, n)) ? n : 0;
}

std::vector<std::string> split(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    std::string cur;
    bool in = false;
    while (i < s.size()) {
        std::size_t n = 1;
        const char32_t cp = cpAt(s, i, n);
        if (isSpace(cp)) {
            if (in) out.push_back(cur), cur.clear(), in = false;
        } else {
            cur.append(s.substr(i, n));
            in = true;
        }
        i += n;
    }
    if (in) out.push_back(cur);
    return out;
}

std::vector<std::string> splitOn(std::string_view s, std::string_view sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (true) {
        const auto p = s.find(sep, start);
        if (p == std::string_view::npos) {
            out.emplace_back(s.substr(start));
            return out;
        }
        out.emplace_back(s.substr(start, p - start));
        start = p + sep.size();
    }
}

std::string strip(std::string_view s) {
    std::size_t a = 0;
    while (a < s.size()) {
        std::size_t n = 1;
        if (!isSpace(cpAt(s, a, n))) break;
        a += n;
    }
    std::size_t b = s.size();
    while (b > a) {  // step back one code point
        std::size_t k = b - 1;
        while (k > a && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80) --k;
        std::size_t n = 1;
        if (!isSpace(cpAt(s, k, n))) break;
        b = k;
    }
    return std::string(s.substr(a, b - a));
}

std::string stripChars(std::string_view s, std::string_view chars) {
    std::size_t a = 0, b = s.size();
    while (a < b && chars.find(s[a]) != std::string_view::npos) ++a;
    while (b > a && chars.find(s[b - 1]) != std::string_view::npos) --b;
    return std::string(s.substr(a, b - a));
}

std::string replaceAll(std::string_view s, std::string_view from, std::string_view to) {
    std::string out;
    std::size_t start = 0;
    while (true) {
        const auto p = s.find(from, start);
        if (p == std::string_view::npos) break;
        out.append(s.substr(start, p - start));
        out.append(to);
        start = p + from.size();
    }
    out.append(s.substr(start));
    return out;
}

std::string firstChars(std::string_view s, std::size_t n) {
    std::size_t i = 0, count = 0;
    while (i < s.size() && count < n) {
        std::size_t k = 1;
        cpAt(s, i, k);
        i += k;
        ++count;
    }
    return std::string(s.substr(0, i));
}

Partition partition(std::string_view s, std::string_view sep) {
    const auto p = s.find(sep);
    if (p == std::string_view::npos) return {std::string(s), "", ""};
    return {std::string(s.substr(0, p)), std::string(sep), std::string(s.substr(p + sep.size()))};
}

std::string repr(std::string_view s) {
    const bool useDouble = s.find('\'') != std::string_view::npos && s.find('"') == std::string_view::npos;
    const char q = useDouble ? '"' : '\'';
    std::string out(1, q);
    std::size_t i = 0;
    while (i < s.size()) {
        std::size_t n = 1;
        const char32_t cp = cpAt(s, i, n);
        if (cp == static_cast<char32_t>(q) || cp == '\\') out += '\\', out += static_cast<char>(cp);
        else if (cp == '\n') out += "\\n";
        else if (cp == '\r') out += "\\r";
        else if (cp == '\t') out += "\\t";
        else if (cp < 0x20 || cp == 0x7F || (cp >= 0x80 && cp < 0xA0)) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", static_cast<unsigned>(cp));
            out += buf;
        } else {
            out.append(s.substr(i, n));
        }
        i += n;
    }
    out += q;
    return out;
}

std::int64_t toInt(std::string_view raw) {
    const std::string s = strip(raw);
    const auto fail = [&]() { raise("ValueError", "invalid literal for int() with base 10: " + repr(raw)); };
    std::size_t i = 0;
    bool neg = false;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) neg = s[i++] == '-';
    if (i >= s.size() || !isAsciiDigit(s[i])) fail();
    std::int64_t v = 0;
    bool lastUnderscore = false;
    for (; i < s.size(); ++i) {
        if (s[i] == '_') {
            if (lastUnderscore) fail();
            lastUnderscore = true;
            continue;
        }
        if (!isAsciiDigit(s[i])) fail();
        lastUnderscore = false;
        if (v > (INT64_MAX - 9) / 10) raise("Fatal", "integer too large for this reader: " + s);
        v = v * 10 + (s[i] - '0');
    }
    if (lastUnderscore) fail();
    return neg ? -v : v;
}

double toFloat(std::string_view s) {
    double v = 0;
    const char* b = s.data();
    const char* e = s.data() + s.size();
    if (b != e && *b == '+') ++b;
    auto r = std::from_chars(b, e, v);
    if (r.ec != std::errc() || r.ptr != e) raise("ValueError", "could not convert string to float: " + repr(s));
    return v;
}

std::string formatG(double v) {
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    if (std::isnan(v)) return "nan";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

std::string formatInt(std::int64_t v) { return std::to_string(v); }

double floorDiv(double vx, double wx) {
    if (wx == 0) raise("ZeroDivisionError", "float floor division by zero");
    double mod = std::fmod(vx, wx);
    double div = (vx - mod) / wx;
    if (mod != 0) {
        if ((wx < 0) != (mod < 0)) div -= 1.0;
    }
    double floordiv;
    if (div != 0) {
        floordiv = std::floor(div);
        if (div - floordiv > 0.5) floordiv += 1.0;
    } else {
        floordiv = std::copysign(0.0, vx / wx);
    }
    return floordiv;
}

double mod(double vx, double wx) {
    if (wx == 0) raise("ZeroDivisionError", "float modulo by zero");
    double m = std::fmod(vx, wx);
    if (m != 0) {
        if ((wx < 0) != (m < 0)) m += wx;
    } else {
        m = std::copysign(0.0, wx);
    }
    return m;
}

std::int64_t floorDivInt(std::int64_t a, std::int64_t b) {
    if (b == 0) raise("ZeroDivisionError", "integer division or modulo by zero");
    std::int64_t q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}

namespace {

// One re.sub pass of \(([^()]*)\)(?:\s*x(\d+))? ; joinSpace: " ".join([m1]*n) or m1*n.
std::string repeatPass(std::string_view s, bool joinSpace) {
    std::string out;
    std::size_t i = 0;
    while (i < s.size()) {
        if (s[i] != '(') {
            out += s[i++];
            continue;
        }
        std::size_t j = i + 1;
        while (j < s.size() && s[j] != '(' && s[j] != ')') ++j;
        if (j >= s.size() || s[j] != ')') {  // no innermost group starts here
            out += s[i++];
            continue;
        }
        const std::string body(s.substr(i + 1, j - i - 1));
        std::size_t end = j + 1;
        std::int64_t count = 1;
        std::size_t k = end;
        while (k < s.size()) {
            std::size_t n = 1;
            if (!isSpace(cpAt(s, k, n))) break;
            k += n;
        }
        if (k < s.size() && s[k] == 'x' && k + 1 < s.size() && isAsciiDigit(s[k + 1])) {
            std::size_t d = k + 1;
            while (d < s.size() && isAsciiDigit(s[d])) ++d;
            const std::string digits(s.substr(k + 1, d - k - 1));
            count = digits.size() > 6 ? 64 : std::atoll(digits.c_str());
            end = d;
        }
        const std::int64_t times = count < 64 ? count : 64;
        for (std::int64_t t = 0; t < times; ++t) {
            if (joinSpace && t > 0) out += ' ';
            out += body;
        }
        i = end;
    }
    return out;
}

}  // namespace

std::string expandRepeats(std::string_view text) {
    std::string cur(text);
    while (true) {
        std::string next = repeatPass(cur, true);
        if (next == cur) return cur;
        cur = std::move(next);
    }
}

std::string expandGridOnce(std::string_view text) { return repeatPass(text, false); }

std::vector<std::string> tokens(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        std::size_t n = 1;
        const char32_t cp = cpAt(s, i, n);
        if (isSpace(cp)) {
            i += n;
            continue;
        }
        std::size_t end = i;
        bool done = false;
        if (s[i] == '[') {
            const auto close = s.find(']', i + 1);
            if (close != std::string_view::npos) {
                end = close + 1;
                while (end < s.size()) {
                    std::size_t m = 1;
                    if (isSpace(cpAt(s, end, m))) break;
                    end += m;
                }
                done = true;
            }
        }
        if (!done) {
            end = i;
            while (end < s.size()) {
                std::size_t m = 1;
                if (isSpace(cpAt(s, end, m))) break;
                end += m;
            }
        }
        out.emplace_back(s.substr(i, end - i));
        i = end;
    }
    return out;
}

std::string cutComment(std::string_view s) {
    const auto opensAt = [&](std::size_t p) {
        if (p >= s.size()) return false;
        if (s.substr(p, 2) == "//" || s[p] == ';') return true;
        if (s[p] == '#' && p + 1 < s.size()) {
            std::size_t n = 1;
            return isSpace(cpAt(s, p + 1, n));
        }
        return false;
    };
    if (opensAt(0)) return std::string();
    std::size_t i = 0;
    while (i < s.size()) {
        std::size_t n = 1;
        if (isSpace(cpAt(s, i, n)) && opensAt(i + n)) return std::string(s.substr(0, i));
        i += n;
    }
    return std::string(s);
}

}  // namespace mg::chart::py
