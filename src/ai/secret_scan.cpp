// MG-1031 boundary secret scanner: linear left-to-right scans with the exact leftmost-greedy results of the retired
// regular expressions of redactText, redactKey and redactSecrets, plus the Unicode and escaped forms of FR-006..FR-008.
// Every pass reads the previous pass's output and writes a new string; no recursion, no regex, no I/O.
#include "midigenesis/ai/secret_scan.h"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "midigenesis/ai/privacy.h"

namespace mg::ai::secretscan {

namespace {

const std::string kSecret = "[secret]";
const std::string kMarker = "[REDACTED]";

bool asciiSpace(unsigned char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r'; }
bool alpha(unsigned char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool digit(unsigned char c) { return c >= '0' && c <= '9'; }
bool alnum(unsigned char c) { return alpha(c) || digit(c); }
char lowerAscii(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }
unsigned char at(std::string_view s, std::size_t i) { return i < s.size() ? static_cast<unsigned char>(s[i]) : 0; }

// `word` (lower case ASCII) at i, ASCII case-insensitive.
bool icaseAt(std::string_view s, std::size_t i, std::string_view word) {
    if (i + word.size() > s.size()) return false;
    for (std::size_t k = 0; k < word.size(); ++k)
        if (lowerAscii(s[i + k]) != word[k]) return false;
    return true;
}
bool exactAt(std::string_view s, std::size_t i, std::string_view word) { return s.substr(i, word.size()) == word; }

// Length of the well-formed UTF-8 sequence at i (1 for ASCII), 0 when the bytes there are not one.
std::size_t utf8At(std::string_view s, std::size_t i, std::uint32_t* cp) {
    const unsigned char c = at(s, i);
    if (i >= s.size()) return 0;
    if (c < 0x80) {
        *cp = c;
        return 1;
    }
    std::size_t n = 0;
    std::uint32_t v = 0, min = 0;
    if (c >= 0xC2 && c <= 0xDF) n = 2, v = c & 0x1F, min = 0x80;
    else if (c >= 0xE0 && c <= 0xEF) n = 3, v = c & 0x0F, min = 0x800;
    else if (c >= 0xF0 && c <= 0xF4) n = 4, v = c & 0x07, min = 0x10000;
    else return 0;
    if (i + n > s.size()) return 0;
    for (std::size_t k = 1; k < n; ++k) {
        const unsigned char d = at(s, i + k);
        if ((d & 0xC0) != 0x80) return 0;
        v = (v << 6) | (d & 0x3F);
    }
    if (v < min || v > 0x10FFFF || (v >= 0xD800 && v <= 0xDFFF)) return 0;
    *cp = v;
    return n;
}

// A unit that continues a token (rule I): an invisible format character or one byte that is not well-formed UTF-8.
std::size_t continuationAt(std::string_view s, std::size_t i) {
    if (i >= s.size() || at(s, i) < 0x80) return 0;
    if (const std::size_t n = invisibleAt(s, i)) return n;
    std::uint32_t cp = 0;
    return utf8At(s, i, &cp) == 0 ? 1 : 0;
}

// Whitespace at i: ASCII, plus the Unicode spaces when `unicode` (rule U); the byte length, 0 when none.
std::size_t spaceAt(std::string_view s, std::size_t i, bool unicode) {
    if (i >= s.size()) return 0;
    if (asciiSpace(at(s, i))) return 1;
    return unicode ? unicodeSpaceAt(s, i) : 0;
}
std::size_t skipSpaces(std::string_view s, std::size_t i, bool unicode) {
    while (const std::size_t n = spaceAt(s, i, unicode)) i += n;
    return i;
}

// A token of class `cls` from i (rule I): class bytes, continued through continuation units that a class byte
// follows. Returns the end; *count is the number of class bytes.
template <class Cls>
std::size_t scanToken(std::string_view s, std::size_t i, Cls cls, std::size_t* count, bool continuation = true) {
    std::size_t e = i, n = 0;
    while (e < s.size()) {
        if (cls(at(s, e))) {
            ++e;
            ++n;
            continue;
        }
        if (!continuation) break;
        std::size_t j = e;
        while (const std::size_t u = continuationAt(s, j)) j += u;
        if (j > e && j < s.size() && cls(at(s, j))) {
            e = j;
            continue;
        }
        break;
    }
    *count = n;
    return e;
}

bool keyClass(unsigned char c) { return alnum(c) || c == '_' || c == '-'; }       // [A-Za-z0-9_-]
bool slackClass(unsigned char c) { return alnum(c) || c == '-'; }                  // [A-Za-z0-9-]
bool bearerClass(unsigned char c) {                                                 // [A-Za-z0-9._~+/=-]
    return alnum(c) || c == '.' || c == '_' || c == '~' || c == '+' || c == '/' || c == '=' || c == '-';
}
bool pathEnd(unsigned char c) { return asciiSpace(c) || c == '"' || c == '\'' || c == '<' || c == '>' || c == '|'; }

// ---- MG-5320: escapes of JSON text ------------------------------------------------------------------------------

int hexValue(unsigned char c) {
    if (digit(c)) return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
bool fourHex(std::string_view s, std::size_t i) {
    return i + 4 <= s.size() && std::all_of(s.begin() + static_cast<std::ptrdiff_t>(i), s.begin() + static_cast<std::ptrdiff_t>(i + 4),
                                            [](char c) { return hexValue(static_cast<unsigned char>(c)) >= 0; });
}
bool escapeLetter(unsigned char c) { return c == 'n' || c == 't' || c == 'r' || c == 'b' || c == 'f' || c == 'u'; }

// The first byte at or after i that is no backslash.
std::size_t skipBackslashes(std::string_view s, std::size_t i) {
    while (i < s.size() && s[i] == '\\') ++i;
    return i;
}

// A value that began at `from` and was read up to `end`. When a quote mark written \" stands there, the value ends before its
// backslashes: one for a quote mark in JSON, three in JSON inside JSON, seven one level deeper; those before them are the value's.
std::size_t beforeEscapedQuote(std::string_view s, std::size_t from, std::size_t end) {
    if (at(s, end) != '"') return end;
    std::size_t start = end;
    while (start > from && s[start - 1] == '\\') --start;
    const std::size_t run = end - start;
    if (run % 2 == 0) return end;
    std::size_t kept = 1;
    while (kept < 127 && (run + 1) % (2 * (kept + 1)) == 0) kept = 2 * kept + 1;
    return end - kept;
}

// The length of a line break, tab, carriage return or form feed written as an escape at i, with one or more backslashes; 0 when none.
std::size_t escapedSpaceAt(std::string_view s, std::size_t i) {
    const std::size_t e = skipBackslashes(s, i);
    if (e == i) return 0;
    const unsigned char c = at(s, e);
    if (c == 'n' || c == 't' || c == 'r' || c == 'f') return e + 1 - i;
    if (c != 'u' || !fourHex(s, e + 1) || s.substr(e + 1, 3) != "000") return 0;
    const int v = hexValue(at(s, e + 4));
    return v >= 9 && v <= 13 ? e + 5 - i : 0;
}
// The blanks inside a form (`api_key =`, `"password" :`), escaped ones included.
std::size_t skipBlanks(std::string_view s, std::size_t i, bool unicode) {
    for (;;) {
        const std::size_t j = skipSpaces(s, i, unicode);
        const std::size_t n = escapedSpaceAt(s, j);
        if (n == 0) return j;
        i = j + n;
    }
}

// The end of a value inside quote marks that have `depth` backslashes each. `after` is the end of the closing quote mark; it equals
// `value` when the text around it ends first.
struct QuotedEnd {
    std::size_t value, after;
};
QuotedEnd quotedEnd(std::string_view s, std::size_t i, std::size_t depth) {
    std::size_t run = 0;
    for (std::size_t k = i; k < s.size(); ++k) {
        if (s[k] == '\\') {
            ++run;
            continue;
        }
        if (s[k] == '"') {
            if ((run + 1) % (depth + 1) != 0) return {k - run, k - run};      // a quote mark of the text around it
            if ((run + 1) / (depth + 1) % 2 == 1) return {k - depth, k + 1};  // else a quote mark inside the value
        }
        run = 0;
    }
    return {s.size(), s.size()};
}

// The end of a path read from i; `from` is where the path's part begins that a quote mark's backslashes may belong to.
std::size_t pathTail(std::string_view s, std::size_t i, std::size_t from) {
    while (i < s.size() && !pathEnd(at(s, i))) ++i;
    return beforeEscapedQuote(s, from, i);
}
std::size_t pathTail(std::string_view s, std::size_t i) { return pathTail(s, i, i); }

// Builds the output of one pass: the text between replacements is copied, each replacement written once. A replacement never leaves
// half of an escape before it (MG-5320); replaceExactly is for the one pass that writes the escape itself.
struct Out {
    std::string_view in;
    std::string out;
    std::size_t last = 0;
    explicit Out(std::string_view s) : in(s) { out.reserve(s.size()); }
    void replace(std::size_t from, std::size_t to, std::string_view with) { replaceExactly(replacementStart(in, from, last), to, with); }
    void replaceExactly(std::size_t from, std::size_t to, std::string_view with) {
        out.append(in.substr(last, from - last));
        out.append(with);
        last = to;
    }
    std::string finish() {
        out.append(in.substr(last));
        return std::move(out);
    }
};

// ---- pass 1: JSON credential fields ----------------------------------------------------------------------------

// The JSON string body from i (after the opening quote) decoded to lower-case ASCII; false when it is not a short
// ASCII name. *close is the index of the closing quote.
bool decodeName(std::string_view s, std::size_t i, std::string* name, std::size_t* close, bool escapes) {
    constexpr std::size_t kMaxEncoded = 128, kMaxDecoded = 24;
    name->clear();
    for (std::size_t k = i; k < s.size() && k - i <= kMaxEncoded;) {
        const unsigned char c = at(s, k);
        if (c == '"') {
            *close = k;
            return true;
        }
        if (name->size() >= kMaxDecoded) return false;
        if (c == '\\') {
            if (!escapes) return false;  // the retired grammar names the fields literally
            const unsigned char e = at(s, k + 1);
            char d = 0;
            if (e == 'u') {
                int v = 0;
                for (std::size_t h = 2; h < 6; ++h) {
                    const int x = hexValue(at(s, k + h));
                    if (x < 0 || k + h >= s.size()) return false;
                    v = v * 16 + x;
                }
                if (v == 0 || v >= 0x80) return false;
                d = static_cast<char>(v);
                k += 6;
            } else {
                switch (e) {
                    case '"': d = '"'; break;
                    case '\\': d = '\\'; break;
                    case '/': d = '/'; break;
                    default: return false;  // \b \f \n \r \t and anything else never occur in a credential name
                }
                k += 2;
            }
            name->push_back(lowerAscii(d));
            continue;
        }
        if (c >= 0x80) return false;
        name->push_back(lowerAscii(static_cast<char>(c)));
        ++k;
    }
    return false;
}

bool credentialName(std::string_view n) {
    // api[_-]?key, then the fixed names (MG-660 list).
    if (n.size() >= 6 && n.substr(0, 3) == "api" && n.substr(n.size() - 3) == "key") {
        if (n.size() == 6) return true;
        if (n.size() == 7 && (n[3] == '_' || n[3] == '-')) return true;
    }
    static constexpr std::string_view kNames[] = {"x-api-key",     "access_token",  "refresh_token", "auth_token", "api_token",
                                                  "id_token",      "bearer_token",  "session_token", "password",   "passwd",
                                                  "secret",        "client_secret", "authorization"};
    for (const auto name : kNames)
        if (n == name) return true;
    return false;
}

// ext false: the retired grammar (literal names, a backslash before a line break or the end fails the match, no
// unterminated value, skipped when the value starts with "[secret]" in any case). ext true: the MG-1031 forms
// (FR-008: escaped names, any byte after a backslash, an unterminated value to the end, only the exact placeholder
// skipped).
std::string jsonCredentials(std::string_view s, int* count, bool ext) {
    Out o(s);
    std::string name;
    std::size_t p = s.find('"');
    while (p != std::string_view::npos) {
        std::size_t close = 0;
        if (decodeName(s, p + 1, &name, &close, ext) && credentialName(name)) {
            std::size_t j = skipBlanks(s, close + 1, false);
            if (at(s, j) == ':' && j < s.size()) {
                const std::size_t v = skipBlanks(s, j + 1, false);
                if (v < s.size() && at(s, v) == '"' && (ext || !icaseAt(s, v, "\"[secret]\""))) {
                    std::size_t k = v + 1, end = s.size();
                    bool closed = false, broken = false;
                    while (k < s.size()) {
                        if (at(s, k) == '\\') {
                            if (!ext && (k + 1 >= s.size() || at(s, k + 1) == '\n' || at(s, k + 1) == '\r')) {
                                broken = true;  // ECMAScript '.' matches no line terminator
                                break;
                            }
                            k += 2;
                            continue;
                        }
                        if (at(s, k) == '"') {
                            closed = true;
                            end = k + 1;
                            break;
                        }
                        ++k;
                    }
                    const bool placeholder = closed && s.substr(v + 1, end - 1 - (v + 1)) == kSecret;
                    if (!broken && (closed || ext) && !placeholder) {
                        o.replace(v, end, "\"[secret]\"");
                        ++*count;
                        p = end >= s.size() ? std::string_view::npos : s.find('"', end);
                        continue;
                    }
                }
            }
        }
        p = s.find('"', p + 1);
    }
    return o.finish();
}

// MG-5320 FR-011: a credential field of JSON inside a JSON text, `\"password\": \"...\"`, at every depth: the quote mark after
// the name and both of the value have the same number of backslashes; the one before the name can have more (a backslash of the text).
// The name may be escaped (\\u0070assword).
std::string escapedCredentials(std::string_view s, int* count) {
    constexpr std::size_t kMaxEncoded = 128, kMaxDecoded = 24;
    Out o(s);
    std::string name;
    for (std::size_t p = s.find('"'); p != std::string_view::npos; p = s.find('"', p + 1)) {
        if (p < o.last) continue;
        name.clear();
        std::size_t k = p + 1, after = 0, depth = 0;
        while (after == 0 && k < s.size() && k - p <= kMaxEncoded && name.size() <= kMaxDecoded) {
            const std::size_t e = skipBackslashes(s, k);
            const unsigned char c = at(s, e);
            if (e > k && c == '"') {
                depth = e - k;
                after = e + 1;
            } else if (e > k && c == 'u' && fourHex(s, e + 1) && s.substr(e + 1, 2) == "00") {
                name.push_back(lowerAscii(static_cast<char>(hexValue(at(s, e + 3)) * 16 + hexValue(at(s, e + 4)))));
                k = e + 5;
            } else if (e == k && c != '"' && c < 0x80) {
                name.push_back(lowerAscii(static_cast<char>(c)));
                ++k;
            } else break;
        }
        if (after == 0 || !credentialName(name)) continue;
        const std::size_t colon = skipBlanks(s, after, false);
        if (at(s, colon) != ':') continue;
        const std::size_t v = skipBlanks(s, colon + 1, false), open = skipBackslashes(s, v);
        if (open - v != depth || at(s, open) != '"') continue;
        const QuotedEnd end = quotedEnd(s, open + 1, depth);
        if (end.after > end.value && s.substr(open + 1, end.value - open - 1) == kSecret) continue;
        const std::string mark = std::string(depth, '\\') + '"';
        o.replace(v, end.after, mark + kSecret + mark);
        ++*count;
    }
    return o.finish();
}

// ---- passes 2-5: key formats and auth forms -------------------------------------------------------------------

std::string skAnt(std::string_view s, int* count, bool ext) {
    Out o(s);
    std::size_t p = s.find("sk-ant-");
    while (p != std::string_view::npos) {
        std::size_t n = 0;
        const std::size_t e = scanToken(s, p + 7, keyClass, &n, ext);
        if (n >= 8) {
            o.replace(p, e, kSecret);
            ++*count;
            p = s.find("sk-ant-", e);
        } else {
            p = s.find("sk-ant-", p + 1);
        }
    }
    return o.finish();
}

// The end of a third-party key starting at k, 0 when none starts there.
std::size_t thirdPartyKeyAt(std::string_view s, std::size_t k, bool ext) {
    std::size_t n = 0;
    if (exactAt(s, k, "sk-")) {
        const std::size_t e = scanToken(s, k + 3, keyClass, &n, ext);
        return n >= 20 ? e : 0;
    }
    if (exactAt(s, k, "gh")) {
        const unsigned char t = at(s, k + 2);
        if ((t == 'p' || t == 'o' || t == 'u' || t == 's' || t == 'r') && at(s, k + 3) == '_' && k + 3 < s.size()) {
            const std::size_t e = scanToken(s, k + 4, alnum, &n, ext);
            return n >= 20 ? e : 0;
        }
        return 0;
    }
    if (exactAt(s, k, "AKIA")) {
        if (k + 20 > s.size()) return 0;
        for (std::size_t i = k + 4; i < k + 20; ++i)
            if (!(digit(at(s, i)) || (at(s, i) >= 'A' && at(s, i) <= 'Z'))) return 0;
        return k + 20;
    }
    if (exactAt(s, k, "xox")) {
        const unsigned char t = at(s, k + 3);
        if ((t == 'a' || t == 'b' || t == 'p' || t == 'r' || t == 's') && at(s, k + 4) == '-' && k + 4 < s.size()) {
            const std::size_t e = scanToken(s, k + 5, slackClass, &n, ext);
            return n >= 10 ? e : 0;
        }
    }
    return 0;
}

// MG-1031b: keys glued to a prefix (`req-ghp_...`, `token_AKIA...`, `id-xoxb-...`, `x_sk-...`). Second stage only, after
// the boundary pass, so it sees only starts whose previous byte is a key character ([A-Za-z0-9_-]). GitHub, AWS and Slack
// keys start after any such byte; a generic `sk-` key only after '-' or '_' (after a letter or digit it is a word such as
// `task-...`: 28 repository lines, specs/1112-mg-1031b-glued-key-boundary/evidence/false-positives.md). A failed scan
// remembers where its body ended per family, so a later start inside the same body (which would end there too and be
// shorter) is not scanned again: linear on `xoxa-` or `_sk-` repeated.
std::string gluedKeys(std::string_view s, int* count) {
    Out o(s);
    std::size_t slackSkip = 0, skSkip = 0, ghSkip = 0;
    std::size_t p = 1;
    while (p < s.size()) {
        const unsigned char prev = at(s, p - 1);
        std::size_t e = 0;
        if (keyClass(prev)) {
            std::size_t n = 0;
            const unsigned char c = at(s, p);
            if (c == 'g' && p >= ghSkip && exactAt(s, p, "gh")) {
                const unsigned char t = at(s, p + 2);
                if ((t == 'p' || t == 'o' || t == 'u' || t == 's' || t == 'r') && at(s, p + 3) == '_' && p + 3 < s.size()) {
                    const std::size_t end = scanToken(s, p + 4, alnum, &n, true);
                    if (n >= 20) e = end;
                    else ghSkip = end;
                }
            } else if (c == 'A' && exactAt(s, p, "AKIA") && p + 20 <= s.size()) {
                bool ok = true;
                for (std::size_t i = p + 4; i < p + 20 && ok; ++i) ok = digit(at(s, i)) || (at(s, i) >= 'A' && at(s, i) <= 'Z');
                if (ok) e = p + 20;
            } else if (c == 'x' && p >= slackSkip && exactAt(s, p, "xox")) {
                const unsigned char t = at(s, p + 3);
                if ((t == 'a' || t == 'b' || t == 'p' || t == 'r' || t == 's') && at(s, p + 4) == '-' && p + 4 < s.size()) {
                    const std::size_t end = scanToken(s, p + 5, slackClass, &n, true);
                    if (n >= 10) e = end;
                    else slackSkip = end;
                }
            } else if (c == 's' && (prev == '-' || prev == '_') && p >= skSkip && exactAt(s, p, "sk-")) {
                const std::size_t end = scanToken(s, p + 3, keyClass, &n, true);
                if (n >= 20) e = end;
                else skSkip = end;
            }
        }
        if (e) {
            o.replace(p, e, kSecret);
            ++*count;
            p = e;
            continue;
        }
        ++p;
    }
    return o.finish();
}

// Passes with a kept boundary character, `(^|[boundary])FORM`: at each position the text start (position 0 only)
// is tried first, then a boundary byte followed by the form. The end of an escape is a boundary too (MG-5320). `formAt(k)` returns
// the form's end or 0.
template <class Boundary, class Form>
std::string boundaryPass(std::string_view s, Boundary boundary, Form formAt, std::string_view placeholder, int* count) {
    Out o(s);
    std::size_t p = 0;
    while (p < s.size()) {
        if (p == 0) {
            if (const std::size_t e = formAt(std::size_t{0})) {
                o.replace(0, e, placeholder);
                ++*count;
                p = e;
                continue;
            }
        }
        if (p + 1 < s.size() && (boundary(at(s, p)) || escapeEndsAt(s, p + 1))) {
            if (const std::size_t e = formAt(p + 1)) {
                o.replace(p + 1, e, placeholder);
                ++*count;
                p = e;
                continue;
            }
        }
        ++p;
    }
    return o.finish();
}

// The second stage takes an escape for a blank as one (MG-5320 FR-002); in the first it would cut a network path that follows.
std::string bearer(std::string_view s, int* count, bool ext) {
    Out o(s);
    std::size_t p = 0;
    while (p < s.size()) {
        const unsigned char c = at(s, p);
        if ((c == 'b' || c == 'B') && icaseAt(s, p, "bearer")) {
            const std::size_t j = ext ? skipBlanks(s, p + 6, true) : skipSpaces(s, p + 6, false);
            if (j > p + 6) {
                std::size_t n = 0;
                const std::size_t e = scanToken(s, j, bearerClass, &n, ext);
                if (n >= 8) {
                    o.replace(p, e, kSecret);
                    ++*count;
                    p = e;
                    continue;
                }
            }
        }
        ++p;
    }
    return o.finish();
}

// U+FF1A (fullwidth colon) and U+FF1D (fullwidth equals sign): EF BC 9A, EF BC 9D.
std::size_t keySeparatorAt(std::string_view s, std::size_t i, bool ext) {
    const unsigned char c = at(s, i);
    if (i < s.size() && (c == '=' || c == ':')) return 1;
    if (!ext) return 0;
    if (c == 0xEF && at(s, i + 1) == 0xBC && (at(s, i + 2) == 0x9A || at(s, i + 2) == 0x9D) && i + 2 < s.size()) return 3;
    return 0;
}

// The end of `api[_-]?key ws* sep ws* VALUE` at a, 0 when none.
std::size_t apiKeyFormAt(std::string_view s, std::size_t a, bool ext) {
    if (!icaseAt(s, a, "api")) return 0;
    std::size_t b = a + 3;
    if (at(s, b) == '_' || at(s, b) == '-') ++b;
    if (!icaseAt(s, b, "key")) return 0;
    std::size_t j = skipBlanks(s, b + 3, ext);
    const std::size_t sep = keySeparatorAt(s, j, ext);
    if (!sep) return 0;
    const std::size_t blanks = skipSpaces(s, j + sep, ext);
    j = skipBlanks(s, blanks, ext);
    const std::size_t none = j > blanks ? j : 0;  // nothing after an escaped blank: the escape is the value, as before MG-5320
    if (j >= s.size()) return none;
    const std::size_t open = skipBackslashes(s, j);
    if ((open - j) % 2 == 1 && at(s, open) == '"')  // MG-5320 FR-011: the same inside JSON text, api_key=\"...\"
        return quotedEnd(s, open + 1, open - j).after;
    const unsigned char q = at(s, j);
    if (ext && (q == '"' || q == '\'')) {  // MG-1031 FR-003: a quoted value, to its closing quote or the end of the text
        const std::size_t close = s.find(static_cast<char>(q), j + 1);
        return close == std::string_view::npos ? s.size() : close + 1;
    }
    std::size_t e = j;
    while (e < s.size() && !asciiSpace(at(s, e)) && at(s, e) != ',' && at(s, e) != ';' && at(s, e) != '"' && at(s, e) != '\'') ++e;
    e = beforeEscapedQuote(s, j, e);
    return e > j ? e : none;
}

std::string apiKeyForms(std::string_view s, int* count, bool ext) {
    Out o(s);
    std::size_t p = 0;
    while (p < s.size()) {
        const unsigned char c = at(s, p);
        std::size_t e = 0;
        if ((c == 'x' || c == 'X') && at(s, p + 1) == '-') e = apiKeyFormAt(s, p + 2, ext);
        if (!e && (c == 'a' || c == 'A')) e = apiKeyFormAt(s, p, ext);
        if (e) {
            o.replace(p, e, kSecret);
            ++*count;
            p = e;
            continue;
        }
        ++p;
    }
    return o.finish();
}

// Stage 2 tail rule (FR-006): a placeholder written by stage 1 followed directly by continuation units and more key
// bytes is the rest of a split key ("[secret]" U+200B "tail"): the tail joins the placeholder. Stage 1 already replaced
// every form it knows, so a tail can only hold the remainder of that key. Not counted again.
bool tailClass(unsigned char c) { return bearerClass(c); }  // [A-Za-z0-9._~+/=-], a superset of the key classes
std::string splitTails(std::string_view s, std::string_view placeholder) {
    Out o(s);
    for (std::size_t p = s.find(placeholder); p != std::string_view::npos; p = s.find(placeholder, p + 1)) {
        if (p < o.last) continue;
        const std::size_t after = p + placeholder.size();
        if (!continuationAt(s, after)) continue;
        std::size_t n = 0;
        const std::size_t e = scanToken(s, after, tailClass, &n);
        if (n == 0) continue;
        o.replace(p, e, placeholder);
        p = e - 1;
    }
    return o.finish();
}

// ---- pass 6: e-mail addresses ------------------------------------------------------------------------------------

bool localClass(unsigned char c) { return alnum(c) || c == '.' || c == '_' || c == '%' || c == '+' || c == '-'; }
bool domainClass(unsigned char c) { return alnum(c) || c == '.' || c == '-'; }

// The end of `[A-Za-z0-9.-]+\.[A-Za-z]{2,}` from d0 with regex backtracking: the last dot of the domain run that has
// at least one byte before it and two letters after it, then the letters greedily. 0 when none.
std::size_t emailDomainAt(std::string_view s, std::size_t d0) {
    std::size_t runEnd = d0;
    while (runEnd < s.size() && domainClass(at(s, runEnd))) ++runEnd;
    for (std::size_t d = runEnd; d-- > d0 + 1;) {
        if (at(s, d) != '.') continue;
        if (alpha(at(s, d + 1)) && alpha(at(s, d + 2))) {  // letters are domain bytes: both lie inside the run
            std::size_t e = d + 1;
            while (e < s.size() && alpha(at(s, e))) ++e;
            return e;
        }
    }
    return 0;
}

std::string emails(std::string_view s, int* count) {
    Out o(s);
    std::size_t runStart = 0, i = 0;
    while (i < s.size()) {
        const unsigned char c = at(s, i);
        if (c == '@') {
            if (i > runStart) {
                if (const std::size_t e = emailDomainAt(s, i + 1)) {
                    // MG-5320: in "\nquint@..." the n is the escape's or the address's: both are gone, and a line break stands there.
                    const bool escape = runStart > 0 && s[runStart - 1] == '\\' && escapeLetter(at(s, runStart));
                    o.replaceExactly(runStart, e, escape ? "n[email]" : "[email]");
                    ++*count;
                    i = runStart = e;
                    continue;
                }
            }
            runStart = ++i;
            continue;
        }
        ++i;
        if (!localClass(c)) runStart = i;
    }
    return o.finish();
}

// ---- passes 7-10: paths --------------------------------------------------------------------------------------------

std::string fileUrls(std::string_view s, int* count) {
    Out o(s);
    std::size_t p = 0;
    while (p < s.size()) {
        const unsigned char c = at(s, p);
        if ((c == 'f' || c == 'F') && icaseAt(s, p, "file:")) {
            std::size_t k = p + 5;
            while (at(s, k) == '/' && k < s.size()) ++k;
            if (k - (p + 5) >= 2) {
                const std::size_t e = pathTail(s, k);
                o.replace(p, e, "[path]");
                ++*count;
                p = e;
                continue;
            }
        }
        ++p;
    }
    return o.finish();
}

bool uncHostClass(unsigned char c) { return alnum(c) || c == '.' || c == '_' || c == '$' || c == '-'; }

bool driveBoundary(unsigned char c) { return !(alnum(c) || c == '_'); }

// Two or more backslashes, a server name and a backslash; the backslashes go as a whole (four in JSON text). When only backslashes
// stand between the server's name and a quote mark there is no share, and they stay with the quote mark (MG-5320).
std::string uncPaths(std::string_view s, int* count, const std::vector<std::string>* ownTexts) {
    std::vector<std::pair<std::size_t, std::size_t>> own;
    if (ownTexts)
        for (const auto& text : *ownTexts)
            for (std::size_t a = s.find(text); a != std::string_view::npos; a = s.find(text, a + text.size())) own.emplace_back(a, a + text.size());
    std::sort(own.begin(), own.end());
    std::size_t nextOwn = 0;
    Out o(s);
    std::size_t p = 0;
    while (p < s.size()) {
        const std::size_t host = skipBackslashes(s, p);
        if (host < p + 2) {
            ++p;
            continue;
        }
        while (nextOwn < own.size() && own[nextOwn].second <= p) ++nextOwn;
        const bool ownText = nextOwn < own.size() && own[nextOwn].first <= p;
        // C:\\Users in JSON text: the drive pass takes it, letter and all.
        const bool drive = p >= 2 && at(s, p - 1) == ':' && alpha(at(s, p - 2)) && (p == 2 || driveBoundary(at(s, p - 3)) || escapeEndsAt(s, p - 2));
        std::size_t h = host;
        while (h < s.size() && uncHostClass(at(s, h))) ++h;
        if (ownText || drive || h == host || at(s, h) != '\\') {
            p = host;
            continue;
        }
        const std::size_t t = skipBackslashes(s, h);
        std::size_t e = h;
        if (at(s, t) != '"') e = pathTail(s, h + 1, h);
        else if ((t - h) % 2 == 1) e = beforeEscapedQuote(s, h, t);
        o.replace(p, e, "[path]");
        ++*count;
        p = e;
    }
    return o.finish();
}

// A backslash and every control character are boundaries too (MG-5320 FR-002).
bool homeBoundary(unsigned char c) {
    return c <= ' ' || c == 0x7F || c == '\\' || c == '(' || c == '[' || c == '{' || c == '"' || c == '\'' || c == '=' || c == ',' || c == ':' || c == ';';
}
bool segmentClass(unsigned char c) { return alnum(c) || c == '.' || c == '_' || c == '-'; }

std::size_t homeAt(std::string_view s, std::size_t k) {
    if (at(s, k) == '~' && at(s, k + 1) == '/' && k + 1 < s.size()) return pathTail(s, k + 2);
    if (at(s, k) != '/' || k >= s.size()) return 0;
    static constexpr std::string_view kDirs[] = {"home", "Users", "root", "tmp", "var", "mnt", "opt", "etc", "srv", "media"};
    for (const auto dir : kDirs) {
        if (!exactAt(s, k + 1, dir)) continue;
        const std::size_t e = k + 1 + dir.size();
        return (e < s.size() && at(s, e) == '/') ? pathTail(s, e + 1) : e;
    }
    return 0;
}

std::size_t absoluteUnixAt(std::string_view s, std::size_t k) {
    if (k >= s.size() || at(s, k) != '/') return 0;
    std::size_t j = k + 1;
    while (j < s.size() && segmentClass(at(s, j))) ++j;
    if (j == k + 1 || j + 1 >= s.size() || at(s, j) != '/' || !segmentClass(at(s, j + 1))) return 0;
    return pathTail(s, j + 1);
}

}  // namespace

bool escapeEndsAt(std::string_view s, std::size_t i) {
    if (i > s.size()) return false;
    if (i >= 2 && s[i - 2] == '\\' && s[i - 1] != 'u' && escapeLetter(at(s, i - 1))) return true;
    return i >= 6 && s[i - 6] == '\\' && s[i - 5] == 'u' && fourHex(s, i - 4);
}

std::size_t replacementStart(std::string_view s, std::size_t from, std::size_t low) {
    std::size_t start = from;
    // A listed value can begin among the hex digits of \u0001: the whole escape goes.
    for (std::size_t k = 1; k <= 4 && start == from; ++k)
        if (from >= low + k + 1 && s[from - k] == 'u' && s[from - k - 1] == '\\' && fourHex(s, from - k + 1)) start = from - k;
    if (start == from && !(escapeLetter(at(s, from)) || at(s, from) == '/')) return from;
    while (start > low && s[start - 1] == '\\') --start;
    return start;
}

std::size_t serverNameStart(std::string_view s, std::size_t end, std::size_t low) {
    std::size_t h = end;
    while (h > low && uncHostClass(at(s, h - 1))) --h;
    std::size_t start = h;
    while (start > low && s[start - 1] == '\\') --start;
    return h < end && h - start >= 2 ? start : end;
}

std::size_t invisibleAt(std::string_view s, std::size_t i) {
    std::uint32_t cp = 0;
    const std::size_t n = utf8At(s, i, &cp);
    if (n < 2) return 0;
    const bool invisible = cp == 0x00AD || (cp >= 0x200B && cp <= 0x200D) || cp == 0x2060 || cp == 0xFEFF;
    return invisible ? n : 0;
}

std::size_t unicodeSpaceAt(std::string_view s, std::size_t i) {
    std::uint32_t cp = 0;
    const std::size_t n = utf8At(s, i, &cp);
    if (n < 2) return 0;
    const bool space = cp == 0x00A0 || cp == 0x1680 || (cp >= 0x2000 && cp <= 0x200A) || cp == 0x202F || cp == 0x205F || cp == 0x3000;
    return space ? n : 0;
}

std::string replaceListed(std::string_view text, const std::vector<std::string>& values, std::size_t minLen,
                          std::string_view placeholder, int* count) {
    std::string s(text);
    for (const auto& value : values) {
        if (value.empty() || value.size() < minLen) continue;
        std::size_t p = s.find(value);
        if (p == std::string::npos) continue;
        Out o(s);
        while (p != std::string::npos) {
            std::size_t from = replacementStart(s, p, o.last), to = p + value.size();
            if (from < p) {  // MG-5320: in \\server\value\x the backslash goes with the value; the rest of the path goes too
                const std::size_t server = serverNameStart(s, from, o.last);
                if (server < from) from = server, to = pathTail(s, to);
            }
            o.replaceExactly(from, to, placeholder);
            if (count) ++*count;
            p = s.find(value, to);
        }
        s = o.finish();
    }
    return s;
}

std::string replaceLongRuns(std::string_view text, int* count) {
    auto separator = [](unsigned char c) {
        return asciiSpace(c) || c == '"' || c == '\'' || c == '<' || c == '>' || c == '|' || c == ',' || c == ';';
    };
    Out o(text);
    std::size_t runStart = 0;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        if (i < text.size() && !separator(at(text, i))) continue;
        if (i - runStart > kMaxRun) {
            o.replace(runStart, beforeEscapedQuote(text, runStart, i), "[long token]");
            if (count) ++*count;
        }
        runStart = i + 1;
    }
    return o.finish();
}

std::string redactPatterns(std::string_view text, RedactionReport& r, const std::vector<std::string>* ownTexts) {
    // Stage 1: the retired passes, in their order, with their exact grammar (outputs equal the old ones). Stage 2: the
    // MG-1031 forms over the result (escaped and unterminated JSON, quoted api-key values, invisible characters,
    // invalid UTF-8, Unicode spaces, full-width separators). Stage 2 sees only what stage 1 left, so an added form can
    // never swallow the start of a form the retired passes caught (found by core.redaction_parity, research R10).
    auto keyBoundary = [](unsigned char c) { return !keyClass(c); };
    auto secretPasses = [&](std::string t, bool ext) {
        t = jsonCredentials(t, &r.secrets, ext);
        if (!ext) t = escapedCredentials(t, &r.secrets);  // MG-5320: before the path passes, which could take the blanks inside a field
        t = skAnt(t, &r.secrets, ext);
        {
            const std::string_view v = t;
            t = boundaryPass(v, keyBoundary, [v, ext](std::size_t k) { return thirdPartyKeyAt(v, k, ext); }, kSecret, &r.secrets);
        }
        if (ext) t = gluedKeys(t, &r.secrets);  // MG-1031b: second stage only
        t = bearer(t, &r.secrets, ext);
        return apiKeyForms(t, &r.secrets, ext);
    };
    std::string t = secretPasses(std::string(text), false);
    t = emails(t, &r.emails);
    t = uncPaths(t, &r.paths, ownTexts);  // before the file addresses: \\server\file://x is one path (MG-5320)
    t = fileUrls(t, &r.paths);
    {
        const std::string_view v = t;
        t = boundaryPass(
            v, driveBoundary,
            [v](std::size_t k) -> std::size_t {
                if (k + 2 >= v.size()) return 0;
                if (!alpha(at(v, k)) || at(v, k + 1) != ':' || (at(v, k + 2) != '\\' && at(v, k + 2) != '/')) return 0;
                return pathTail(v, k + 3, k + 2);
            },
            "[path]", &r.paths);
    }
    {
        const std::string_view v = t;
        t = boundaryPass(v, homeBoundary, [v](std::size_t k) { return homeAt(v, k); }, "[path]", &r.paths);
    }
    {
        const std::string_view v = t;
        t = boundaryPass(v, homeBoundary, [v](std::size_t k) { return absoluteUnixAt(v, k); }, "[path]", &r.paths);
    }
    return splitTails(secretPasses(std::move(t), true), kSecret);
}

namespace {

std::string trimAscii(std::string_view s) {
    while (!s.empty() && asciiSpace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && asciiSpace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return std::string(s);
}

// Connect profile: a token runs to the first whitespace, '"', '\'', ',' or '}'.
std::size_t connectEnd(std::string_view s, std::size_t i) {
    while (i < s.size()) {
        const unsigned char c = at(s, i);
        if (asciiSpace(c) || c == '"' || c == '\'' || c == ',' || c == '}') break;
        ++i;
    }
    return i;
}

std::string connectSkAnt(std::string_view s) {
    Out o(s);
    for (std::size_t p = s.find("sk-ant-"); p != std::string_view::npos; p = s.find("sk-ant-", o.last)) o.replace(p, connectEnd(s, p), kMarker);
    return o.finish();
}

std::string connectBearer(std::string_view s, bool ext) {
    Out o(s);
    std::size_t p = 0;
    while (p < s.size()) {
        const unsigned char c = at(s, p);
        if ((c == 'b' || c == 'B') && icaseAt(s, p, "bearer")) {
            const std::size_t space = at(s, p + 6) == ' ' && p + 6 < s.size() ? 1 : (ext ? unicodeSpaceAt(s, p + 6) : 0);
            if (space) {
                const std::size_t start = p + 6 + space, end = connectEnd(s, start);
                if (end > start && s.substr(start, end - start) != kMarker) {
                    o.replace(start, end, kMarker);
                    p = end;
                    continue;
                }
                p = start;
                continue;
            }
        }
        ++p;
    }
    return o.finish();
}

// Credential profile: a value runs to the first ASCII whitespace, '"', '\'', ',' or ';'.
std::size_t credentialValueEnd(std::string_view s, std::size_t i) {
    while (i < s.size()) {
        const unsigned char c = at(s, i);
        if (asciiSpace(c) || c == '"' || c == '\'' || c == ',' || c == ';') break;
        ++i;
    }
    return i;
}

std::string credentialSkAnt(std::string_view s, bool ext) {
    Out o(s);
    std::size_t p = s.find("sk-ant-");
    while (p != std::string_view::npos) {
        std::size_t n = 0;
        const std::size_t e = scanToken(s, p + 7, keyClass, &n, ext);
        if (n >= 4) {
            o.replace(p, e, kMarker);
            p = s.find("sk-ant-", e);
        } else {
            p = s.find("sk-ant-", p + 1);
        }
    }
    return o.finish();
}

std::string credentialBearer(std::string_view s, bool ext) {
    Out o(s);
    std::size_t p = 0;
    while (p < s.size()) {
        const unsigned char c = at(s, p);
        if ((c == 'b' || c == 'B') && icaseAt(s, p, "bearer")) {
            const std::size_t j = skipSpaces(s, p + 6, ext);
            const std::size_t e = j > p + 6 ? credentialValueEnd(s, j) : j;  // no space: no scan (linear)
            if (e > j) {
                o.replace(j, e, kMarker);
                p = e;
                continue;
            }
        }
        ++p;
    }
    return o.finish();
}

std::string credentialApiKeyHeader(std::string_view s) {
    Out o(s);
    std::size_t p = 0;
    while (p < s.size()) {
        const unsigned char c = at(s, p);
        if ((c == 'x' || c == 'X') && icaseAt(s, p, "x-api-key")) {
            std::size_t j = skipSpaces(s, p + 9, false);
            if (j < s.size() && (at(s, j) == ':' || at(s, j) == '=')) {
                j = skipSpaces(s, j + 1, false);
                const std::size_t e = credentialValueEnd(s, j);
                if (e > j) {
                    o.replace(j, e, kMarker);
                    p = e;
                    continue;
                }
            }
        }
        ++p;
    }
    return o.finish();
}

}  // namespace

std::string maskKeys(std::string_view text, MaskProfile profile, const std::vector<std::string>& values) {
    if (text.size() > kMaxRedactBytes) return kMarker;
    std::vector<std::string> listed;
    for (const auto& v : values) {
        std::string t = trimAscii(v);
        if (t.empty() || (profile == MaskProfile::Credential && t.size() < 4)) continue;
        listed.push_back(std::move(t));
    }
    for (auto& v : sessionSecrets()) listed.push_back(std::move(v));
    std::string s = replaceListed(text, listed, 1, kMarker, nullptr);
    // Retired rules first, then the MG-1031 forms over the result (as in redactPatterns).
    if (profile == MaskProfile::Connect) return connectBearer(connectBearer(connectSkAnt(s), false), true);
    s = credentialApiKeyHeader(credentialBearer(credentialSkAnt(s, false), false));
    return splitTails(credentialBearer(credentialSkAnt(s, true), true), kMarker);
}

}  // namespace mg::ai::secretscan
