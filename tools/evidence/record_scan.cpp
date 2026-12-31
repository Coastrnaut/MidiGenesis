// MG-1324 (CAP-0038): `mg_evidence record-scan`
// (specs/1324-mg-1324-privacy-provider-experiment-runner-mg-evidence-operator-meas/contracts/record-scan.md).
// Before a record leaves the private repositories, every line of every file in it (and of every entry of a stored zip) and
// every file and folder name is checked for four kinds of leak: a key (the secret-like rule of secret.h), a provider
// request id, an absolute path, and a personal string (this computer's account and computer names, e-mail addresses, a
// personal list). Only the file, line and kind of a hit are reported, never the matched text, a name or a list entry; a
// file or folder name that holds a leak is shown as [hidden name N].
// What the scan could not read completely is never reported as clean: only the formats of readText() and entry() count as
// read, every other part is named as "not checked" with a reason and the exit code is 7.
// Read-only: nothing written, no program started, no connection opened.
#include "cli.h"
#include "commands.h"
#include "files.h"
#include "refusals.h"
#include "secret.h"
#include "zipstore.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/text.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <exception>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <vector>

namespace mgevidence {

namespace {

constexpr const char* kSchema = "mg.evidence.record_scan/1";
constexpr std::size_t kMinName = 3;
constexpr int kMaxZipDepth = 8;
constexpr int kMaxUnescape = 32;
const std::array<const char*, 4> kKinds = {"key", "request_id", "absolute_path", "personal"};

bool alnum(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }
bool alpha(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }
char low(char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
bool pathChar(char c) { return alnum(c) || c == '.' || c == '_' || c == '-' || c == '~'; }

[[noreturn]] void refuse(const std::string& rule, const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.record_scan." + rule, message);
}

bool startsWith(std::string_view s, std::string_view head) { return s.substr(0, head.size()) == head; }

// --- text encodings ----------------------------------------------------------------------------------------------------

void appendUtf8(std::string& out, std::uint32_t cp) {
    const auto put = [&](std::uint32_t b) { out.push_back(static_cast<char>(static_cast<unsigned char>(b))); };
    if (cp < 0x80) {
        put(cp);
    } else if (cp < 0x800) {
        put(0xC0 | (cp >> 6));
        put(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        put(0xE0 | (cp >> 12));
        put(0x80 | ((cp >> 6) & 0x3F));
        put(0x80 | (cp & 0x3F));
    } else {
        put(0xF0 | (cp >> 18));
        put(0x80 | ((cp >> 12) & 0x3F));
        put(0x80 | ((cp >> 6) & 0x3F));
        put(0x80 | (cp & 0x3F));
    }
}

// UTF-16 bytes as UTF-8; nullopt for an odd length or half a surrogate pair.
std::optional<std::string> fromUtf16(std::string_view b, bool bigEndian) {
    if (b.size() % 2 != 0) return std::nullopt;
    const auto unit = [&](std::size_t i) {
        const auto x = static_cast<std::uint32_t>(static_cast<unsigned char>(b[i]));
        const auto y = static_cast<std::uint32_t>(static_cast<unsigned char>(b[i + 1]));
        return bigEndian ? (x << 8) | y : (y << 8) | x;
    };
    std::string out;
    out.reserve(b.size() / 2);
    for (std::size_t i = 0; i < b.size(); i += 2) {
        std::uint32_t cp = unit(i);
        if (cp >= 0xD800 && cp < 0xE000) {
            if (cp >= 0xDC00 || i + 3 >= b.size()) return std::nullopt;
            const std::uint32_t lowHalf = unit(i + 2);
            if (lowHalf < 0xDC00 || lowHalf >= 0xE000) return std::nullopt;
            cp = 0x10000 + ((cp - 0xD800) << 10) + (lowHalf - 0xDC00);
            i += 2;
        }
        appendUtf8(out, cp);
    }
    return out;
}

// No control character but bell, backspace, tab, line ends, form feed and escape. Compressed bytes always hold others.
bool noOddControls(std::string_view s) {
    return std::none_of(s.begin(), s.end(), [](char c) {
        const auto u = static_cast<unsigned char>(c);
        return u < 0x20 && !(u >= 0x07 && u <= 0x0D) && u != 0x1B;
    });
}

// The file as UTF-8 text when it is UTF-8 or UTF-16 text (byte order mark removed), else nullopt. UTF-16 without a mark
// is taken only when its zero bytes show the byte order: a wrong guess gives valid but meaningless text.
std::optional<std::string> readText(std::string_view b) {
    std::optional<std::string> t;
    if (startsWith(b, "\xEF\xBB\xBF")) {
        t = std::string(b.substr(3));
    } else if (startsWith(b, "\xFF\xFE") || startsWith(b, "\xFE\xFF")) {
        t = fromUtf16(b.substr(2), b[0] == '\xFE');
    } else if (b.find('\0') != std::string_view::npos) {
        std::size_t zeros[2] = {0, 0};  // at even and at odd positions
        for (std::size_t i = 0; i < b.size(); ++i)
            if (b[i] == '\0') ++zeros[i % 2];
        const bool bigEndian = zeros[0] > 0;
        if ((zeros[0] > 0 && zeros[1] > 0) || (zeros[0] + zeros[1]) * 4 < b.size()) return std::nullopt;
        t = fromUtf16(b, bigEndian);
    } else {
        t = std::string(b);
    }
    if (!t || !noOddControls(*t) || !mg::text::isValidUtf8(*t)) return std::nullopt;
    return t;
}

std::string withoutZeros(std::string_view b) {
    std::string out(b);
    out.erase(std::remove(out.begin(), out.end(), '\0'), out.end());
    return out;
}

// The word in Latin-1, for the 8-bit text of MIDI and WAV files; empty when it is plain ASCII or has other letters.
std::string latin1(std::string_view word) {
    std::string out;
    bool ascii = true;
    for (std::size_t i = 0; i < word.size(); ++i) {
        const auto c = static_cast<unsigned char>(word[i]);
        if (c < 0x80) {
            out.push_back(word[i]);
        } else if ((c == 0xC2 || c == 0xC3) && i + 1 < word.size()) {
            const auto d = static_cast<unsigned char>(word[++i]);
            out.push_back(static_cast<char>(static_cast<unsigned char>(((c & 0x03) << 6) | (d & 0x3F))));
            ascii = false;
        } else {
            return "";
        }
    }
    return ascii ? "" : out;
}

// --- escapes -----------------------------------------------------------------------------------------------------------

int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// The number of `digits` hex digits at `at`, or nullopt.
std::optional<std::uint32_t> hexAt(std::string_view t, std::size_t at, std::size_t digits) {
    if (at + digits > t.size()) return std::nullopt;
    std::uint32_t v = 0;
    for (std::size_t k = 0; k < digits; ++k) {
        const int d = hexDigit(t[at + k]);
        if (d < 0) return std::nullopt;
        v = v * 16 + static_cast<std::uint32_t>(d);
    }
    return v;
}

// An HTML character reference at t[i] == '&': its character (0: none) and length.
std::pair<std::uint32_t, std::size_t> entityAt(std::string_view t, std::size_t i) {
    static const std::array<std::pair<std::string_view, char>, 5> kNamed = {
        {{"&quot;", '"'}, {"&apos;", '\''}, {"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'}}};
    const std::string_view rest = t.substr(i);
    for (const auto& [name, c] : kNamed)
        if (startsWith(rest, name)) return {static_cast<std::uint32_t>(c), name.size()};
    if (!startsWith(rest, "&#")) return {0, 0};
    const bool hex = rest.size() > 2 && low(rest[2]) == 'x';
    std::size_t k = hex ? 3 : 2;
    const std::size_t first = k;
    std::uint32_t v = 0;
    while (k < rest.size() && k < first + 6) {
        const int d = hexDigit(rest[k]);
        if (d < 0 || (!hex && d > 9)) break;
        v = v * (hex ? 16u : 10u) + static_cast<std::uint32_t>(d);
        ++k;
    }
    if (k == first || k >= rest.size() || rest[k] != ';' || v == 0 || v > 0x10FFFF || (v >= 0xD800 && v < 0xE000)) return {0, 0};
    return {v, k + 1};
}

// One round of undoing backslash escapes, %XX and HTML character references; what is no escape stays. The result is
// shorter than `t` exactly when something was undone.
std::string unescapeOnce(std::string_view t) {
    std::string out;
    out.reserve(t.size());
    for (std::size_t i = 0; i < t.size();) {
        const char c = t[i];
        if (c == '\\' && i + 1 < t.size()) {
            const char n = t[i + 1];
            if (n == '\\' || n == '"' || n == '\'' || n == '/') {
                out.push_back(n);
                i += 2;
                continue;
            }
            if (n == 'n' || n == 'r' || n == 't' || n == 'b' || n == 'f') {
                out.push_back(n == 'n' || n == 'r' ? '\n' : ' ');
                i += 2;
                continue;
            }
            if (t.substr(i + 1, 2) == "e[" || t.substr(i + 1, 2) == "E[" || t.substr(i + 1, 4) == "033[") {  // a colour code
                out.push_back('\x1B');
                i += n == '0' ? 4 : 2;
                continue;
            }
            if (const auto x = n == 'x' ? hexAt(t, i + 2, 2) : std::nullopt) {
                out.push_back(static_cast<char>(static_cast<unsigned char>(*x)));
                i += 4;
                continue;
            }
            if (const auto u = n == 'u' ? hexAt(t, i + 2, 4) : std::nullopt) {
                std::uint32_t cp = *u;
                i += 6;
                if (cp >= 0xD800 && cp < 0xDC00 && t.substr(i, 2) == "\\u") {
                    const auto lowHalf = hexAt(t, i + 2, 4);
                    if (lowHalf && *lowHalf >= 0xDC00 && *lowHalf < 0xE000) {
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (*lowHalf - 0xDC00);
                        i += 6;
                    }
                }
                if (cp >= 0xD800 && cp < 0xE000) cp = '?';
                appendUtf8(out, cp);
                continue;
            }
        }
        if (c == '%') {
            if (const auto x = hexAt(t, i + 1, 2)) {
                out.push_back(static_cast<char>(static_cast<unsigned char>(*x)));
                i += 3;
                continue;
            }
        }
        if (c == '&') {
            if (const auto [cp, n] = entityAt(t, i); n > 0) {
                appendUtf8(out, cp);
                i += n;
                continue;
            }
        }
        out.push_back(c);
        ++i;
    }
    return out;
}

// --- terminal codes ----------------------------------------------------------------------------------------------------

bool hasTerminalCodes(std::string_view t) {
    return t.find_first_of("\x1B\b") != std::string_view::npos || t.find("^[[") != std::string_view::npos ||
           t.find("\xC2\x9B") != std::string_view::npos;
}

// The line as a terminal shows it: each colour or cursor code is left out, or replaced by a space with `gap`, and a
// backspace takes back the character before it. Of a window title or link (ESC ]) only the start goes; its text stays.
std::string terminalText(std::string_view t, bool gap) {
    const auto in = [&](std::size_t k, int from, int to) {
        return k < t.size() && static_cast<unsigned char>(t[k]) >= from && static_cast<unsigned char>(t[k]) <= to;
    };
    std::string out;
    for (std::size_t i = 0; i < t.size();) {
        if (t[i] == '\b') {
            if (!out.empty()) out.pop_back();
            ++i;
            continue;
        }
        std::size_t k = i;
        bool parameters = true;  // ESC [ and its two other forms: digits and signs, then one letter
        if (t.substr(i, 3) == "^[[") {
            k += 3;
        } else if (t.substr(i, 2) == "\x1B[" || t.substr(i, 2) == "\xC2\x9B") {
            k += 2;
        } else if (t[i] == '\x1B') {
            ++k;
            parameters = false;
        } else {
            out.push_back(t[i++]);
            continue;
        }
        while (in(k, 0x20, parameters ? 0x3F : 0x2F)) ++k;
        if (in(k, parameters ? 0x40 : 0x30, 0x7E)) ++k;
        if (gap) out.push_back(' ');
        i = k;
    }
    return out;
}

// --- request ids -------------------------------------------------------------------------------------------------------

bool requestId(std::string_view t) {
    for (std::size_t i = 0; i + 4 <= t.size(); ++i) {
        if ((t.compare(i, 4, "req_") == 0 || t.compare(i, 4, "msg_") == 0) && (i == 0 || !alnum(t[i - 1]))) {
            std::size_t n = 0;
            while (i + 4 + n < t.size() && alnum(t[i + 4 + n])) ++n;
            if (n >= 16) return true;
        }
    }
    // The value of a request-id, x-request-id or request_id field or header (any case).
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i] != ':' && t[i] != '=') continue;
        std::size_t e = i;
        while (e > 0 && (t[e - 1] == ' ' || t[e - 1] == '\t')) --e;
        if (e > 0 && (t[e - 1] == '"' || t[e - 1] == '\'')) --e;
        std::size_t b = e;
        while (b > 0 && (alnum(t[b - 1]) || t[b - 1] == '-' || t[b - 1] == '_')) --b;
        std::string name;
        for (std::size_t k = b; k < e; ++k) name.push_back(low(t[k]));
        if (name != "request-id" && name != "x-request-id" && name != "request_id") continue;
        std::size_t v = i + 1;
        while (v < t.size() && (t[v] == ' ' || t[v] == '\t')) ++v;
        if (v < t.size() && (t[v] == '"' || t[v] == '\'')) ++v;
        std::size_t n = 0;
        while (v + n < t.size() && t[v + n] != '"' && t[v + n] != '\'' && t[v + n] != ',' && t[v + n] != ' ' && t[v + n] != '}' &&
               t[v + n] != '\r' && t[v + n] != '\n')
            ++n;
        const std::string_view value = t.substr(v, n);
        if (!value.empty() && value != "null") return true;
    }
    return false;
}

// --- absolute paths ----------------------------------------------------------------------------------------------------

struct Urls {
    std::vector<char> web;   // 1 on the characters of a web URL, whose path belongs to the web site
    std::vector<char> root;  // 1 on the first '/' after the host of any other URL: a path starts there
    bool file = false;       // a file:// URL that names something
};

Urls findUrls(std::string_view t) {
    Urls u{std::vector<char>(t.size(), 0), std::vector<char>(t.size(), 0), false};
    for (std::size_t i = 0; i + 3 <= t.size(); ++i) {
        if (t.compare(i, 3, "://") != 0) continue;
        std::size_t b = i;
        while (b > 0 && (alnum(t[b - 1]) || t[b - 1] == '+' || t[b - 1] == '.' || t[b - 1] == '-')) --b;
        std::string scheme;
        for (std::size_t k = b; k < i; ++k) scheme = t[k] == '+' || t[k] == '-' ? "" : scheme + low(t[k]);  // git+https
        if (scheme.empty()) continue;
        std::size_t e = i + 3;
        while (e < t.size() && std::string_view(" \t\r\n\"'`<>(){}[]|,;\\").find(t[e]) == std::string_view::npos) ++e;
        if (scheme == "http" || scheme == "https" || scheme == "ws" || scheme == "wss") {
            for (std::size_t k = b; k < e; ++k) u.web[k] = 1;
        } else {
            if (scheme == "file" && e > i + 3) u.file = true;
            const std::size_t slash = t.find('/', i + 3);
            if (slash < e) u.root[slash] = 1;
        }
        i = e - 1;
    }
    return u;
}

// True when the word that ends before t[i] is a command option: `-I/home/x`, `-IC:/x` (not `docs/home/x`).
bool afterOption(std::string_view t, std::size_t i) {
    std::size_t b = i;
    while (b > 0 && (alnum(t[b - 1]) || t[b - 1] == '_' || t[b - 1] == '-' || t[b - 1] == '.')) --b;
    return b < i && t[b] == '-' && (b == 0 || (t[b - 1] != '/' && t[b - 1] != '\\'));
}

bool absolutePath(std::string_view t) {
    const Urls url = findUrls(t);
    if (url.file) return true;
    const auto posixStart = [&](std::size_t i) {
        if (i == 0) return true;
        const char p = t[i - 1];
        if (url.web[i]) return p == '=' || p == ':';
        return url.root[i] || (alnum(p) ? afterOption(t, i) : p != '.');
    };
    for (std::size_t i = 0; i < t.size(); ++i) {
        // X:\ or X:/ not after a letter or digit, unless that is an option (-IC:/x). Also inside a URL.
        if (i + 2 < t.size() && alpha(t[i]) && t[i + 1] == ':' && (t[i + 2] == '\\' || t[i + 2] == '/') &&
            (i == 0 || !alnum(t[i - 1]) || (!url.web[i] && afterOption(t, i))))
            return true;
        // \\host\ (also inside JSON escaping, where it reads \\\\host\\).
        if (i + 3 < t.size() && t[i] == '\\' && t[i + 1] == '\\' && (i == 0 || t[i - 1] != '\\')) {
            std::size_t k = i + 2;
            while (k < t.size() && t[k] == '\\') ++k;
            std::size_t n = 0;
            while (k + n < t.size() && (alnum(t[k + n]) || t[k + n] == '.' || t[k + n] == '-' || t[k + n] == '_' ||
                                        (n > 0 && t[k + n] == '$')))  // \\wsl$\ too
                ++n;
            if (n > 0 && k + n < t.size() && t[k + n] == '\\') return true;
        }
        if (t[i] != '/' || !posixStart(i)) continue;
        for (const char* home : {"/home/", "/Users/", "/root/"})
            if (t.compare(i, std::string_view(home).size(), home) == 0) return true;
        // /mnt/<letter>/ and /<letter>/ followed by a path character (MSYS and WSL drive folders).
        if (t.compare(i, 5, "/mnt/") == 0 && i + 6 < t.size() && alpha(t[i + 5]) && t[i + 6] == '/') return true;
        if (i + 3 < t.size() && alpha(t[i + 1]) && t[i + 2] == '/' && pathChar(t[i + 3])) return true;
    }
    return false;
}

// --- personal strings --------------------------------------------------------------------------------------------------

// The word with no letter or digit next to it; '_' separates words, as in notes_<name>.txt.
bool wholeWord(std::string_view t, std::string_view word) {
    if (word.empty() || t.size() < word.size()) return false;
    for (std::size_t i = 0; i + word.size() <= t.size(); ++i) {
        bool same = true;
        for (std::size_t k = 0; k < word.size() && same; ++k) same = low(t[i + k]) == low(word[k]);
        if (!same) continue;
        const bool before = i == 0 || !alnum(t[i - 1]);
        const bool after = i + word.size() == t.size() || !alnum(t[i + word.size()]);
        if (before && after) return true;
    }
    return false;
}

bool email(std::string_view t) {
    auto localChar = [](char c) { return alnum(c) || c == '.' || c == '_' || c == '%' || c == '+' || c == '-'; };
    for (std::size_t at = 1; at + 1 < t.size(); ++at) {
        if (t[at] != '@' || !localChar(t[at - 1])) continue;
        std::size_t e = at + 1;
        while (e < t.size() && (alnum(t[e]) || t[e] == '.' || t[e] == '-')) ++e;
        while (e > at + 1 && !alnum(t[e - 1])) --e;  // the full stop of a sentence is no part of the address
        const std::string_view domain = t.substr(at + 1, e - at - 1);
        const std::size_t dot = domain.rfind('.');
        if (dot == std::string_view::npos || dot == 0) continue;
        const std::size_t lastDot = at + 1 + dot;
        std::size_t tld = 0;
        for (std::size_t k = lastDot + 1; k < e && alpha(t[k]); ++k) ++tld;
        if (tld >= 2 && lastDot + 1 + tld == e) return true;
    }
    return false;
}

struct Personal {
    std::vector<std::string> words;  // account, computer and list entries in use (never printed)
    std::string account = "unavailable", computer = "unavailable";
    std::int64_t listEntries = 0;
    void add(const std::string& word) {
        words.push_back(word);
        if (const std::string l = latin1(word); !l.empty()) words.push_back(l);
    }
};

// A name that is not valid UTF-8, or holds U+FFFD (what the system hands over for a letter it could not read), is never
// found in a record: it is refused, so the summary cannot say "checked" for it.
std::string nameState(const std::string& what, const std::optional<std::string>& name, Personal& p) {
    if (!name || name->empty()) return "unavailable";
    if (!mg::text::isValidUtf8(*name) || name->find("\xEF\xBF\xBD") != std::string::npos)
        refuse("name", "the " + what + " name cannot be read as text, so nothing was scanned; give it with --" + what);
    if (name->size() < kMinName) return "short";
    p.add(*name);
    return "checked";
}

Personal readPersonal(const Args& a, const fs::path& base) {
    Personal p;
    for (const char* opt : {"account", "computer"})
        if (const auto v = a.value(opt); v && v->empty())
            throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("--") + opt + " cannot be empty");
    auto account = a.value("account");
    if (!account) account = mg::platform::getEnv("USERNAME");
    if (!account || account->empty()) account = mg::platform::getEnv("USER");
    auto computer = a.value("computer");
    if (!computer) computer = mg::platform::getEnv("COMPUTERNAME");
    if (!computer || computer->empty()) computer = mg::platform::getEnv("HOSTNAME");
    p.account = nameState("account", account, p);
    p.computer = nameState("computer", computer, p);
    if (const auto list = a.value("personal")) {
        const fs::path lp = fs::absolute(pathFromUtf8(*list)).lexically_normal();
        if (auto r = refusedPath(lp, base, "--personal")) throw EvidenceError(kExitRefused, r->code, r->message);
        const auto bytes = readBytes(lp);
        if (!bytes) refuse("input", "the personal list cannot be read");
        const auto listText = readText(*bytes);
        if (!listText) refuse("input", "the personal list is not UTF-8 or UTF-16 text");
        std::size_t start = 0, lineNo = 0;
        while (start <= listText->size()) {
            std::size_t end = listText->find('\n', start);
            if (end == std::string::npos) end = listText->size();
            ++lineNo;
            std::string entry = listText->substr(start, end - start);
            while (!entry.empty() && (entry.back() == '\r' || entry.back() == ' ' || entry.back() == '\t')) entry.pop_back();
            std::size_t lead = 0;
            while (lead < entry.size() && (entry[lead] == ' ' || entry[lead] == '\t')) ++lead;
            entry.erase(0, lead);
            if (!entry.empty() && entry[0] != '#') {
                if (entry.size() < kMinName)
                    throw EvidenceError(kExitUsage, "evidence.usage.argument",
                                        "personal list line " + std::to_string(lineNo) + ": an entry needs at least 3 characters");
                p.add(entry);
                ++p.listEntries;
            }
            if (end == listText->size()) break;
            start = end + 1;
        }
    }
    return p;
}

// --- the walk ----------------------------------------------------------------------------------------------------------

struct Hit {
    std::string file;
    std::int64_t line = 0;
    std::string kind;
    bool operator<(const Hit& o) const { return std::tie(file, line, kind) < std::tie(o.file, o.line, o.kind); }
};

struct NotChecked {
    std::string file;
    std::string reason;  // unreadable, link, compressed, encoding, format
    bool operator<(const NotChecked& o) const { return std::tie(file, reason) < std::tie(o.file, o.reason); }
};

// A format that hides its text: by its first bytes, or by the ending of its name when those say nothing.
bool compressed(const std::string& name, std::string_view b) {
    static const std::array<std::string_view, 13> kStarts = {
        std::string_view("\x1f\x8b", 2), std::string_view("\x1f\x9d", 2), std::string_view("\x1f\xa0", 2),  // gzip, compress
        std::string_view("7z\xbc\xaf\x27\x1c", 6), std::string_view("Rar!\x1a\x07", 6), std::string_view("MSCF\0", 5),
        std::string_view("\x28\xb5\x2f\xfd", 4), std::string_view("\xfd" "7zXZ", 5), std::string_view("LZIP\x01", 5),
        std::string_view("\x04\x22\x4d\x18", 4), std::string_view("\x02\x21\x4c\x18", 4), std::string_view("\x89LZO", 4),
        std::string_view("\x5d\0\0", 3)};
    static const std::set<std::string> kEndings = {"7z",  "arj", "br",  "bz2", "cab",  "gz",  "lha", "lz",  "lz4",  "lzh",  "lzma", "lzo",
                                                   "rar", "sz",  "tar", "tbz", "tbz2", "tgz", "txz", "tzst", "xz",  "z",    "zst",  "zstd"};
    for (const auto s : kStarts)
        if (startsWith(b, s)) return true;
    // bzip2: BZh, the block size, then the mark of a block or of the end
    if (b.size() >= 10 && startsWith(b, "BZh") && (b.substr(4, 6) == "1AY&SY" || b.substr(4, 6) == "\x17\x72\x45\x38\x50\x90")) return true;
    if (b.size() > 262 && b.substr(257, 5) == "ustar") return true;
    std::string ending;
    if (const auto dot = name.rfind('.'); dot != std::string::npos)
        for (std::size_t k = dot + 1; k < name.size(); ++k) ending.push_back(low(name[k]));
    return kEndings.count(ending) > 0;
}

struct Scan {
    const Personal* personal = nullptr;
    std::set<Hit> hits;
    std::set<NotChecked> notChecked;
    std::int64_t files = 0;
    std::int64_t hidden = 0;

    // The kinds of leak in one line, as a bit per kKinds entry: as written, and with its escapes undone round by round.
    // `settled` becomes false when the line still changes after the last round.
    unsigned kindsOf(std::string_view line, bool& settled) const {
        unsigned found = matches(line);
        if (line.find_first_of("\\%&") == std::string_view::npos) return found;
        std::string now(line);
        for (int round = 0; round < kMaxUnescape; ++round) {
            std::string next = unescapeOnce(now);
            if (next.size() == now.size()) return found;
            now = std::move(next);
            found |= matches(now);
        }
        settled = false;
        return found;
    }

    unsigned matches(std::string_view t) const {
        unsigned found = matchText(t);
        // a colour code ends in a letter, which would stand directly in front of a leak or in the middle of one
        if (hasTerminalCodes(t)) found |= matchText(terminalText(t, true)) | matchText(terminalText(t, false));
        return found;
    }

    unsigned matchText(std::string_view t) const {
        unsigned found = 0;
        if (secretLikeText(t)) found |= 1u;
        if (requestId(t)) found |= 2u;
        if (absolutePath(t)) found |= 4u;
        if (email(t) || std::any_of(personal->words.begin(), personal->words.end(), [&](const auto& w) { return wholeWord(t, w); }))
            found |= 8u;
        return found;
    }

    void add(const std::string& shown, std::int64_t line, unsigned kinds) {
        for (std::size_t k = 0; k < kKinds.size(); ++k)
            if (kinds & (1u << k)) hits.insert({shown, line, kKinds[k]});
    }

    // `lineNo` lines of the file come before `text`.
    void lines(const std::string& shown, std::string_view text, std::int64_t lineNo = 0) {
        bool settled = true;
        for (std::size_t start = 0; start < text.size();) {
            std::size_t end = text.find('\n', start);
            if (end == std::string_view::npos) end = text.size();
            add(shown, ++lineNo, kindsOf(text.substr(start, end - start), settled));
            start = end + 1;
        }
        if (!settled) notChecked.insert({shown, "encoding"});
    }

    // The kinds of leak in a file or folder name.
    unsigned nameKinds(const std::string& name) const {
        bool settled = true;
        const unsigned found = kindsOf(name, settled);
        return found | (settled ? 0u : 8u);
    }

    // `prefix` + the name as the report may show it; a name that holds a leak is a hit on line 0 and is replaced.
    std::string shownName(const std::string& prefix, const std::string& name) {
        const bool readable = mg::text::isValidUtf8(name);
        const unsigned kinds = nameKinds(name);
        const std::string shown = prefix + (kinds || !readable ? "[hidden name " + std::to_string(++hidden) + "]" : name);
        if (!readable) notChecked.insert({shown, "encoding"});
        add(shown, 0, kinds);
        return shown;
    }

    void zip(const std::string& shown, const std::string& bytes, int depth) {
        const auto read = zipRead(bytes);
        if (!read.first || depth >= kMaxZipDepth) {  // compressed, encrypted, zip64, damaged or nested too deep
            notChecked.insert({shown, "compressed"});
            return;
        }
        for (const auto& [name, data] : read.first->entries) entry(shownName(shown + "!", name), name, data, depth + 1);
        // comments, extra fields and anything left between the entries
        std::string rest;
        std::size_t at = 0;
        auto spans = read.first->spans;
        std::sort(spans.begin(), spans.end());
        for (const auto& [from, size] : spans) {
            if (from > at) rest += bytes.substr(at, from - at) + "\n";
            at = std::max(at, from + size);
        }
        rest += bytes.substr(at);
        std::size_t headers = 0;  // one per entry; one more belongs to data the zip's own list doesn't name
        for (std::size_t p = rest.find("PK\x03\x04"); p != std::string::npos; p = rest.find("PK\x03\x04", p + 4)) ++headers;
        if (headers != read.first->entries.size()) notChecked.insert({shown, "compressed"});
        // every record starts with the letters PK, which stand directly behind the comment of the entry before it
        for (std::size_t p = rest.find("PK"); p != std::string::npos; p = rest.find("PK", p + 2))
            if (p + 2 < rest.size() && static_cast<unsigned char>(rest[p + 2]) < 9) rest.replace(p, 2, "  ");
        lines(shown, rest);
        lines(shown, withoutZeros(rest));
        // the comment by itself: its length bytes, which may be letters or digits, stand directly in front of it
        const std::size_t end = bytes.rfind("PK\x05\x06", bytes.size() - 22);
        const std::string comment = bytes.substr(end + 22);
        lines(shown, comment, std::count(rest.begin(), rest.end(), '\n') - std::count(comment.begin(), comment.end(), '\n'));
    }

    // The text of every MIDI event by itself: in the file its length byte stands directly in front of it and the time of
    // the next event directly behind it, and both may be letters or digits.
    void midiTexts(const std::string& shown, std::string_view b) {
        std::int64_t before = 0;  // line ends before b[i]
        for (std::size_t i = 0; i + 2 < b.size(); ++i) {
            const auto status = static_cast<unsigned char>(b[i]);
            if (b[i] == '\n') ++before;
            if (status != 0xFF && status != 0xF0 && status != 0xF7) continue;
            std::size_t k = status == 0xFF ? i + 2 : i + 1;  // FF <type> <length>, or F0/F7 <length>
            std::int64_t ends = before + (k == i + 2 && b[i + 1] == '\n' ? 1 : 0);
            std::size_t n = 0;
            for (bool more = true; more && k < b.size() && k < i + 6; ++k) {
                const auto c = static_cast<unsigned char>(b[k]);
                n = n * 128 + (c & 0x7Fu);
                more = c >= 0x80;
                if (c == '\n') ++ends;
            }
            lines(shown, b.substr(k, n), ends);
        }
    }

    // The text fields of a WAV file by themselves: the name of the next field, four letters, stands directly behind each.
    void wavTexts(const std::string& shown, std::string_view b) {
        for (std::size_t at = 12; at + 8 <= b.size();) {
            const std::string_view id = b.substr(at, 4);
            std::size_t n = 0;
            for (std::size_t k = 8; k-- > 4;) n = n * 256 + static_cast<unsigned char>(b[at + k]);
            at += 8;
            if (id == "LIST") {  // its fields follow the four letters of its type
                at += 4;
                continue;
            }
            if (id != "data") lines(shown, b.substr(at, n), std::count(b.begin(), b.begin() + static_cast<std::ptrdiff_t>(at), '\n'));
            if (n > b.size() - at) break;
            at += n + n % 2;
        }
    }

    // One file or zip entry. Only what is listed here counts as read.
    void entry(const std::string& shown, const std::string& name, const std::string& bytes, int depth) {
        if (startsWith(bytes, "PK\x03\x04") || startsWith(bytes, "PK\x05\x06")) {
            zip(shown, bytes, depth);
            return;
        }
        if (compressed(name, bytes)) {
            notChecked.insert({shown, "compressed"});
            return;
        }
        const bool zeros = bytes.find('\0') != std::string::npos;
        const auto text = readText(bytes);
        const bool media = startsWith(bytes, "MThd") || (startsWith(bytes, "RIFF") && bytes.size() >= 12 && bytes.compare(8, 4, "WAVE") == 0);
        if (text) lines(shown, *text);
        else lines(shown, bytes);
        if (zeros) lines(shown, withoutZeros(bytes));
        if (startsWith(bytes, "MThd")) midiTexts(shown, bytes);
        else if (media) wavTexts(shown, bytes);
        if (text || media) ++files;
        else notChecked.insert({shown, !zeros && noOddControls(bytes) ? "encoding" : "format"});
    }

    void file(const std::string& shown, const fs::path& p) {
        std::error_code ec;
        const auto size = fs::file_size(p, ec);
        const auto bytes = readBytes(p);
        if (ec || !bytes || bytes->size() != size) {
            notChecked.insert({shown, "unreadable"});
            return;
        }
        entry(shown, pathToUtf8(p.filename()), *bytes, 0);
    }

    // Every entry of one folder in name order. A part that cannot be read is named, and the walk goes on with the rest.
    void folder(const std::string& prefix, const fs::path& dir) {
        const std::string self = prefix.empty() ? "." : prefix.substr(0, prefix.size() - 1);
        std::error_code ec;
        fs::directory_iterator it(dir, ec);
        std::vector<std::pair<std::string, fs::directory_entry>> found;
        while (!ec && it != fs::directory_iterator()) {
            try {
                found.emplace_back(pathToUtf8(it->path().filename()), *it);
            } catch (const std::exception&) {  // a name that is not valid Unicode
                notChecked.insert({prefix + "[hidden name " + std::to_string(++hidden) + "]", "encoding"});
            }
            it.increment(ec);
        }
        if (ec) notChecked.insert({self, "unreadable"});  // after the loop: an error also ends the iteration
        std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (const auto& [leaf, e] : found) {
            const std::string shown = shownName(prefix, leaf);
            if (refusedComponent(leaf)) refuse("input", shown + " is a sealed location and is never read");
            std::error_code se;
            const fs::file_status st = e.symlink_status(se);
            if (se) {
                notChecked.insert({shown, "unreadable"});
            } else if (fs::is_directory(st)) {
                if (leaf == ".git") refuse("repository", shown + " is a repository folder; scan an exported record instead");
                folder(shown + "/", e.path());
            } else if (fs::is_regular_file(st)) {
                file(shown, e.path());
            } else {
                notChecked.insert({shown, "link"});  // a link, a junction or a special file
            }
        }
    }
};

void walk(const fs::path& root, Scan& scan) {
    std::error_code ec;
    const fs::path named = root.has_filename() ? root.filename() : root.parent_path().filename();
    if (fs::is_regular_file(root, ec)) {
        scan.file(scan.shownName("", pathToUtf8(named)), root);
        return;
    }
    if (!fs::is_directory(root, ec)) refuse("input", "the record is missing");
    const fs::directory_iterator probe(root, ec);
    if (ec) refuse("input", "the record folder cannot be read");
    scan.add(".", 0, scan.nameKinds(pathToUtf8(named)));  // the folder's own name leaves with it
    scan.folder("", root);
    if (scan.files == 0 && scan.notChecked.empty()) refuse("input", "the record folder holds no file");
}

Outcome runScan(const Args& a) {
    const fs::path base = fs::absolute(pathFromUtf8(".")).lexically_normal();
    const fs::path record = fs::absolute(pathFromUtf8(a.positional.at(0))).lexically_normal();
    if (auto r = refusedPath(record, base, "record")) throw EvidenceError(kExitRefused, r->code, r->message);
    const Personal personal = readPersonal(a, base);
    Scan scan;
    scan.personal = &personal;
    walk(record, scan);

    std::map<std::string, std::int64_t> byKind;
    for (const char* k : kKinds) byKind[k] = 0;
    mg::JsonArray findings;
    std::string text;
    for (const auto& h : scan.hits) {
        ++byKind[h.kind];
        mg::Json row = mg::Json::object();
        row["file"] = h.file;
        row["line"] = h.line;
        row["kind"] = h.kind;
        findings.push_back(row);
        text += h.file + ":" + std::to_string(h.line) + ": " + h.kind + "\n";
    }
    mg::JsonArray notChecked;
    for (const auto& n : scan.notChecked) {
        mg::Json row = mg::Json::object();
        row["file"] = n.file;
        row["reason"] = n.reason;
        notChecked.push_back(row);
        text += n.file + ": not checked (" + n.reason + ")\n";
    }
    const auto hits = static_cast<std::int64_t>(scan.hits.size());
    const std::size_t open = scan.notChecked.size();
    mg::Json r = mg::Json::object();
    r["schema"] = kSchema;
    r["verdict"] = open ? "not_complete" : hits ? "hits" : "clean";
    r["files"] = scan.files;
    r["hits"] = hits;
    mg::Json kinds = mg::Json::object();
    for (const auto& [k, n] : byKind) kinds[k] = n;
    r["by_kind"] = kinds;
    r["account_name"] = personal.account;
    r["computer_name"] = personal.computer;
    r["personal_list"] = personal.listEntries;
    r["findings"] = mg::Json(std::move(findings));
    r["not_checked"] = mg::Json(std::move(notChecked));

    std::string counts = " (";
    for (std::size_t i = 0; i < kKinds.size(); ++i)
        counts += std::string(i ? ", " : "") + kKinds[i] + " " + std::to_string(byKind[kKinds[i]]);
    counts += ")\n";
    text += "record scan: ";
    if (open) {
        text += "NOT COMPLETE, " + std::to_string(open) + (open == 1 ? " part" : " parts") + " not checked; " +
                std::to_string(scan.files) + " files read, " +
                (hits ? std::to_string(hits) + (hits == 1 ? " hit" : " hits") + counts : std::string("no hit so far: the record is not clean\n"));
    } else if (hits) {
        text += std::to_string(scan.files) + " files, " + std::to_string(hits) + " hits" + counts;
    } else {
        text += std::to_string(scan.files) + " files, 0 hits (account name " + personal.account + ", computer name " +
                personal.computer + ", personal list " + std::to_string(personal.listEntries) + ")\n";
    }
    Outcome o = Outcome::ok(r);
    o.text = text;
    if (open) o.exit = kExitRefused;
    else if (hits) o.exit = kExitValidation;
    return o;
}

}  // namespace

Command recordScanCommand() {
    Command c;
    c.name = "record-scan";
    c.summary = "check a record for keys, request ids, absolute paths and personal strings before it leaves (MG-1324)";
    c.schema = kSchema;
    c.usage = "<record file or folder> [--personal FILE] [--account NAME] [--computer NAME] [--json]";
    c.valueOptions = {"personal", "account", "computer"};
    c.minPositional = 1;
    c.maxPositional = 1;
    c.run = runScan;
    return c;
}

}  // namespace mgevidence
