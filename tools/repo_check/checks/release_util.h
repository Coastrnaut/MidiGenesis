#pragma once
// Shared helpers of the release-tool checks (MG-856, R6-281): qt-attribution, check-package, sbom and distribution.
// Header-only, portable standard C++20; no process start, no network. Each helper reproduces the Python behaviour the
// former scripts relied on (fnmatch.fnmatchcase, Windows Path ordering, html.escape/unescape, hashlib, json.dumps
// with sort_keys, Path.write_text newline translation, str(Path)).
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "checks/gov_text.h"
#include "helpers/py_json.h"
#include "repo_check.h"
#include "midigenesis/core/project.h"  // MG-1026: product SHA-256 (was the oracle copy)

namespace mg::repo_check::rel {

namespace fs = std::filesystem;

// True on a host whose native separator is a backslash (Python on Windows: CRLF text files, backslash paths).
inline bool windowsHost() { return fs::path::preferred_separator == '\\'; }

// ---------------------------------------------------------------------------------------------- bytes and text
inline std::optional<std::string> readBytes(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// Path.write_text(text, encoding="utf-8") without newline=: "\n" becomes the platform line separator.
inline bool writeTextPlatform(const fs::path& p, std::string_view text) {
    if (!windowsHost()) return py::writeText(p, text);
    std::string out;
    out.reserve(text.size() + text.size() / 16);
    for (char c : text) {
        if (c == '\n') out += '\r';
        out += c;
    }
    return py::writeText(p, out);
}

// Universal newlines (CRLF and CR become LF), as Path.read_text.
inline std::string universalNewlines(std::string_view raw) {
    std::string out;
    out.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\r') {
            out += '\n';
            if (i + 1 < raw.size() && raw[i + 1] == '\n') ++i;
        } else {
            out += raw[i];
        }
    }
    return out;
}

// bytes.decode("utf-8", errors="replace"): each maximal ill-formed subsequence becomes U+FFFD.
inline std::string decodeReplace(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    const auto cont = [&](std::size_t i, unsigned char lo = 0x80, unsigned char hi = 0xBF) {
        if (i >= s.size()) return false;
        const auto c = static_cast<unsigned char>(s[i]);
        return c >= lo && c <= hi;
    };
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out += static_cast<char>(c);
            ++i;
            continue;
        }
        int need = 0;
        unsigned char lo = 0x80, hi = 0xBF;
        if (c >= 0xC2 && c <= 0xDF) need = 1;
        else if (c >= 0xE0 && c <= 0xEF) {
            need = 2;
            if (c == 0xE0) lo = 0xA0;
            if (c == 0xED) hi = 0x9F;
        } else if (c >= 0xF0 && c <= 0xF4) {
            need = 3;
            if (c == 0xF0) lo = 0x90;
            if (c == 0xF4) hi = 0x8F;
        }
        if (need == 0) {
            out += "\xEF\xBF\xBD";
            ++i;
            continue;
        }
        std::size_t j = i + 1;
        bool ok = cont(j, lo, hi);
        if (ok) {
            ++j;
            for (int k = 1; k < need; ++k, ++j)
                if (!cont(j)) {
                    ok = false;
                    break;
                }
        }
        if (ok) {
            out.append(s.substr(i, j - i));
            i = j;
        } else {
            out += "\xEF\xBF\xBD";
            i = std::max(j, i + 1);
        }
    }
    return out;
}

// str(Path(text)) on this host: separators normalised (backslashes on Windows), doubled separators and "."
// components dropped, no trailing separator.
inline std::string pyPathStr(std::string_view text) {
    if (text.empty()) return ".";
    const char sep = windowsHost() ? '\\' : '/';
    std::string drive;
    std::size_t i = 0;
    if (windowsHost() && text.size() >= 2 && text[1] == ':') {
        drive = std::string(text.substr(0, 2));
        i = 2;
    }
    const bool absolute = i < text.size() && (text[i] == '/' || (windowsHost() && text[i] == '\\'));
    std::vector<std::string> parts;
    std::string cur;
    for (; i <= text.size(); ++i) {
        const bool end = i == text.size();
        const char c = end ? '/' : text[i];
        if (c == '/' || (windowsHost() && c == '\\')) {
            if (!cur.empty() && cur != ".") parts.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    std::string out = drive;
    if (absolute) out += sep;
    for (std::size_t k = 0; k < parts.size(); ++k) {
        if (k) out += sep;
        out += parts[k];
    }
    if (out.empty()) return ".";
    return out;
}

// Path(text).name
inline std::string pyName(std::string_view text) {
    const std::string s = pyPathStr(text);
    const auto pos = s.find_last_of(windowsHost() ? "\\/" : "/");
    std::string name = pos == std::string::npos ? s : s.substr(pos + 1);
    if (windowsHost() && name.size() == 2 && name[1] == ':') return "";
    return name == "." ? std::string() : name;
}

// A user path argument resolved like Python (relative to the current folder).
inline fs::path argPath(std::string_view text) {
    std::error_code ec;
    return fs::absolute(pathFromUtf8(text), ec).lexically_normal();
}

// ---------------------------------------------------------------------------------------------- matching
// fnmatch.fnmatchcase(name, pat) on code points: * any run (including '/'), ? one character, [seq] / [!seq] sets with
// ranges; an unclosed '[' is a literal.
inline bool fnmatchcase(std::string_view name, std::string_view pattern) {
    const auto n = py::codepoints(name);
    const auto p = py::codepoints(pattern);
    // Compile the pattern into tokens.
    struct Tok {
        int kind;  // 0 literal, 1 any one, 2 star, 3 set
        char32_t ch = 0;
        bool negate = false;
        std::vector<std::pair<char32_t, char32_t>> ranges;
    };
    std::vector<Tok> toks;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const char32_t c = p[i];
        if (c == '*') {
            if (toks.empty() || toks.back().kind != 2) toks.push_back({2});
        } else if (c == '?') {
            toks.push_back({1});
        } else if (c == '[') {
            std::size_t j = i + 1;
            if (j < p.size() && p[j] == '!') ++j;
            if (j < p.size() && p[j] == ']') ++j;
            while (j < p.size() && p[j] != ']') ++j;
            if (j >= p.size()) {
                toks.push_back({0, '['});
                continue;
            }
            Tok t{3};
            std::size_t k = i + 1;
            if (p[k] == '!') {
                t.negate = true;
                ++k;
            }
            bool first = true;
            while (k < j) {
                char32_t a = p[k];
                if (first && a == ']') {
                    // a leading ']' is literal
                }
                first = false;
                if (k + 2 < j && p[k + 1] == '-') {
                    if (a <= p[k + 2]) t.ranges.emplace_back(a, p[k + 2]);
                    k += 3;
                } else {
                    t.ranges.emplace_back(a, a);
                    ++k;
                }
            }
            toks.push_back(std::move(t));
            i = j;
        } else {
            toks.push_back({0, c});
        }
    }
    // Backtracking match with a single star memory per position (classic glob).
    std::size_t ni = 0, ti = 0, starTok = std::string::npos, starN = 0;
    const auto one = [&](const Tok& t, char32_t c) {
        if (t.kind == 0) return t.ch == c;
        if (t.kind == 1) return true;
        bool in = false;
        for (const auto& r : t.ranges)
            if (c >= r.first && c <= r.second) in = true;
        return in != t.negate;
    };
    while (ni < n.size()) {
        if (ti < toks.size() && toks[ti].kind == 2) {
            starTok = ti++;
            starN = ni;
        } else if (ti < toks.size() && one(toks[ti], n[ni])) {
            ++ti;
            ++ni;
        } else if (starTok != std::string::npos) {
            ti = starTok + 1;
            ni = ++starN;
        } else {
            return false;
        }
    }
    while (ti < toks.size() && toks[ti].kind == 2) ++ti;
    return ti == toks.size();
}

// Case-insensitive (ASCII) find of needle in hay from pos.
inline std::size_t findIcase(std::string_view hay, std::string_view needle, std::size_t pos = 0) {
    if (needle.empty()) return pos <= hay.size() ? pos : std::string_view::npos;
    const std::string h = py::lowerAscii(hay), nd = py::lowerAscii(needle);
    return h.find(nd, pos);
}

// ---------------------------------------------------------------------------------------------- file walks
// Regular files below root as posix paths relative to root, unsorted.
inline std::vector<std::string> walkRel(const fs::path& root) {
    std::vector<std::string> out;
    std::error_code ec;
    if (!fs::is_directory(root, ec)) return out;
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (it->is_regular_file(e2)) out.push_back(relPosix(root, it->path()));
    }
    return out;
}

// sorted(Path) order on this host (Windows: lower-cased components; elsewhere plain component order).
inline void sortPathOrder(std::vector<std::string>& v) {
    if (windowsHost()) {
        std::sort(v.begin(), v.end(), [](const std::string& a, const std::string& b) { return gov::pyPathLess(a, b); });
    } else {
        std::sort(v.begin(), v.end(), [](const std::string& a, const std::string& b) {
            std::size_t i = 0, j = 0;
            while (true) {
                const std::size_t ea = a.find('/', i), eb = b.find('/', j);
                const std::string_view pa = std::string_view(a).substr(i, ea == std::string::npos ? std::string::npos : ea - i);
                const std::string_view pb = std::string_view(b).substr(j, eb == std::string::npos ? std::string::npos : eb - j);
                if (pa != pb) return pa < pb;
                if (ea == std::string::npos || eb == std::string::npos) return ea == std::string::npos && eb != std::string::npos;
                i = ea + 1;
                j = eb + 1;
            }
        });
    }
}

// ---------------------------------------------------------------------------------------------- hashes
inline std::string sha256Hex(std::string_view bytes) { return mg::sha256Hex(std::string(bytes)); }

inline std::optional<std::string> sha256File(const fs::path& p) {
    const auto b = readBytes(p);
    if (!b) return std::nullopt;
    return sha256Hex(*b);
}

// SHA-1 (FIPS 180-4), lower-case hex; used for SPDX checksums and verification codes.
inline std::string sha1Hex(std::string_view data) {
    std::uint32_t h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
    const auto rol = [](std::uint32_t x, int n) { return (x << n) | (x >> (32 - n)); };
    std::string msg(data);
    const std::uint64_t bits = static_cast<std::uint64_t>(data.size()) * 8u;
    msg += static_cast<char>(0x80);
    while (msg.size() % 64 != 56) msg += '\0';
    for (int i = 7; i >= 0; --i) msg += static_cast<char>((bits >> (i * 8)) & 0xFF);
    std::uint32_t w[80];
    for (std::size_t off = 0; off < msg.size(); off += 64) {
        for (int i = 0; i < 16; ++i) {
            const auto b = [&](int k) { return static_cast<std::uint32_t>(static_cast<unsigned char>(msg[off + 4 * i + k])); };
            w[i] = (b(0) << 24) | (b(1) << 16) | (b(2) << 8) | b(3);
        }
        for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            std::uint32_t f, k;
            if (i < 20) {
                f = (b & c) | (~b & d);
                k = 0x5A827999u;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1u;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDCu;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6u;
            }
            const std::uint32_t t = rol(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rol(b, 30);
            b = a;
            a = t;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
    }
    static const char* hex = "0123456789abcdef";
    std::string out;
    for (std::uint32_t v : h)
        for (int i = 7; i >= 0; --i) out += hex[(v >> (i * 4)) & 0xF];
    return out;
}

// ---------------------------------------------------------------------------------------------- HTML
// html.escape(s, quote=True)
inline std::string htmlEscape(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#x27;"; break;
            default: out += c;
        }
    }
    return out;
}

// html.unescape: numeric character references with Python's replacement rules, and the named references of a fixed
// table (every entity of the Qt 6.11.1 attribution pages plus common ones). Unknown names stay unchanged.
inline std::string htmlUnescape(std::string_view s) {
    static const std::pair<const char*, char32_t> kNamed[] = {
        {"amp", 0x26}, {"lt", 0x3C}, {"gt", 0x3E}, {"quot", 0x22}, {"apos", 0x27}, {"nbsp", 0xA0}, {"copy", 0xA9},
        {"reg", 0xAE}, {"trade", 0x2122}, {"ndash", 0x2013}, {"mdash", 0x2014}, {"lsquo", 0x2018},
        {"rsquo", 0x2019}, {"ldquo", 0x201C}, {"rdquo", 0x201D}, {"hellip", 0x2026}, {"bull", 0x2022},
        {"middot", 0xB7}, {"sect", 0xA7}, {"para", 0xB6}, {"deg", 0xB0}, {"plusmn", 0xB1}, {"times", 0xD7},
        {"divide", 0xF7}, {"laquo", 0xAB}, {"raquo", 0xBB}, {"auml", 0xE4}, {"ouml", 0xF6}, {"uuml", 0xFC},
        {"Auml", 0xC4}, {"Ouml", 0xD6}, {"Uuml", 0xDC}, {"szlig", 0xDF}, {"eacute", 0xE9}, {"Eacute", 0xC9},
        {"egrave", 0xE8}, {"aacute", 0xE1}, {"oacute", 0xF3}, {"iacute", 0xED}, {"uacute", 0xFA}, {"ntilde", 0xF1},
        {"ccedil", 0xE7}, {"oslash", 0xF8}, {"aring", 0xE5}, {"Aring", 0xC5}, {"aelig", 0xE6}, {"euro", 0x20AC},
        {"pound", 0xA3}, {"yen", 0xA5}, {"cent", 0xA2}, {"shy", 0xAD}, {"ensp", 0x2002}, {"emsp", 0x2003},
        {"thinsp", 0x2009}, {"larr", 0x2190}, {"rarr", 0x2192}, {"le", 0x2264}, {"ge", 0x2265}, {"ne", 0x2260}};
    // Python html._invalid_charrefs (0x80-0x9F as Windows-1252, 0x00 and 0x0D special).
    static const std::pair<unsigned, char32_t> kInvalid[] = {
        {0x00, 0xFFFD}, {0x0D, 0x0D}, {0x80, 0x20AC}, {0x81, 0x81}, {0x82, 0x201A}, {0x83, 0x0192}, {0x84, 0x201E},
        {0x85, 0x2026}, {0x86, 0x2020}, {0x87, 0x2021}, {0x88, 0x02C6}, {0x89, 0x2030}, {0x8A, 0x0160},
        {0x8B, 0x2039}, {0x8C, 0x0152}, {0x8D, 0x8D}, {0x8E, 0x017D}, {0x8F, 0x8F}, {0x90, 0x90}, {0x91, 0x2018},
        {0x92, 0x2019}, {0x93, 0x201C}, {0x94, 0x201D}, {0x95, 0x2022}, {0x96, 0x2013}, {0x97, 0x2014},
        {0x98, 0x02DC}, {0x99, 0x2122}, {0x9A, 0x0161}, {0x9B, 0x203A}, {0x9C, 0x0153}, {0x9D, 0x9D},
        {0x9E, 0x017E}, {0x9F, 0x0178}};
    std::string out;
    out.reserve(s.size());
    std::size_t i = 0;
    while (i < s.size()) {
        if (s[i] != '&') {
            out += s[i++];
            continue;
        }
        std::size_t j = i + 1;
        if (j < s.size() && s[j] == '#') {
            ++j;
            bool hex = false;
            if (j < s.size() && (s[j] == 'x' || s[j] == 'X')) {
                hex = true;
                ++j;
            }
            const std::size_t start = j;
            while (j < s.size() && (hex ? std::isxdigit(static_cast<unsigned char>(s[j])) != 0
                                        : (s[j] >= '0' && s[j] <= '9')))
                ++j;
            if (j == start) {
                out += s[i++];
                continue;
            }
            unsigned long long v = 0;
            bool big = false;
            for (std::size_t k = start; k < j; ++k) {
                const char c = s[k];
                const int d = c >= '0' && c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10;
                v = v * (hex ? 16 : 10) + static_cast<unsigned>(d);
                if (v > 0x10FFFFull) big = true;
            }
            if (j < s.size() && s[j] == ';') ++j;
            char32_t cp = 0;
            bool found = false;
            for (const auto& [k, r] : kInvalid)
                if (!big && v == k) {
                    cp = r;
                    found = true;
                }
            if (!found) {
                if (big || (v >= 0xD800 && v <= 0xDFFF)) cp = 0xFFFD;
                else {
                    const bool invalid = (v >= 0x1 && v <= 0x8) || (v >= 0xE && v <= 0x1F) || (v >= 0x7F && v <= 0x9F) ||
                                         (v >= 0xFDD0 && v <= 0xFDEF) || v == 0xB || (v & 0xFFFE) == 0xFFFE;
                    if (invalid) {
                        i = j;
                        continue;  // Python returns '' for these
                    }
                    cp = static_cast<char32_t>(v);
                }
            }
            py::appendUtf8(out, cp);
            i = j;
            continue;
        }
        // named reference: [^\t\n\f <&#;]{1,32};?
        std::size_t k = j;
        while (k < s.size() && k - j < 32 && std::string_view("\t\n\f <&#;").find(s[k]) == std::string_view::npos) ++k;
        if (k == j) {
            out += s[i++];
            continue;
        }
        const std::string name(s.substr(j, k - j));
        const bool semi = k < s.size() && s[k] == ';';
        bool done = false;
        if (semi) {
            for (const auto& [nm, cp] : kNamed)
                if (name == nm) {
                    py::appendUtf8(out, cp);
                    i = k + 1;
                    done = true;
                    break;
                }
        }
        if (!done) {
            out.append(s.substr(i, k - i + (semi ? 1 : 0)));
            i = k + (semi ? 1 : 0);
        }
    }
    return out;
}

// ---------------------------------------------------------------------------------------------- JSON
// json.dumps(..., sort_keys=True): every object's keys sorted by code point (UTF-8 byte order is the same).
inline py::Value sortKeys(const py::Value& v) {
    if (v.isArr()) {
        auto out = py::Value::array();
        for (const auto& it : v.items()) out.push(sortKeys(it));
        return out;
    }
    if (!v.isObj()) return v;
    std::vector<std::size_t> idx(v.keys().size());
    for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
    std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return v.keys()[a] < v.keys()[b]; });
    auto out = py::Value::object();
    for (std::size_t i : idx) out.set(v.keys()[i], sortKeys(v.values()[i]));
    return out;
}

inline py::Value str(std::string s) { return py::Value::string(std::move(s)); }
inline py::Value num(long long n) { return py::Value::integer(n); }

// String form of an optional JSON field as Python's f"{value}" (None for a missing key).
inline std::string fmt(const py::Value* v) { return v ? py::str(*v) : std::string("None"); }

// ---------------------------------------------------------------------------------------------- planted cases
struct ReleaseCase {
    std::string name;
    std::function<void(const fs::path& dir, const fs::path& repo)> make;  // writes the case folder
    std::vector<std::string> args;  // subcommand arguments; "{dir}" is replaced by the case folder
    int wantExit = 1;
    std::vector<std::string> needles;     // must occur in the output
    std::vector<std::string> absent = {};  // must not occur in the output
    // Extra assertion on the case folder after the run (empty message = passed).
    std::function<std::string(const fs::path& dir)> after = {};
};

inline std::vector<std::string> substituteArgs(const std::vector<std::string>& args, const std::string& dir) {
    std::vector<std::string> out;
    for (auto a : args) {
        std::size_t p;
        while ((p = a.find("{dir}")) != std::string::npos) a.replace(p, 5, dir);
        out.push_back(a);
    }
    return out;
}

// `--plant DIR`: each case folder plus <name>/cmd.txt with one argument per line ("{dir}/" stays a placeholder).
inline int plantCases(const std::vector<ReleaseCase>& cases, const fs::path& dir, const fs::path& repo, std::string_view label) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    for (const auto& c : cases) {
        const fs::path dest = dir / c.name;
        fs::remove_all(dest, ec);
        fs::create_directories(dest, ec);
        c.make(dest, repo);
        std::string a;
        for (const auto& x : c.args) a += x + "\n";
        py::writeText(dest / "cmd.txt", a);
        py::writeText(dest / "expect.txt", std::to_string(c.wantExit) + "\n");
    }
    std::cout << label << ": " << cases.size() << " planted cases written\n";
    return kExitOk;
}

// `--self-test`: each case in its own temporary folder.
inline void runCases(Cases& cases, const std::vector<ReleaseCase>& list, const fs::path& repo, RunFn run) {
    for (const auto& c : list) {
        TempTree t("rel_" + c.name);
        c.make(t.root(), repo);
        Context ctx;
        const std::string dir = utf8(t.root());
        ctx.args = substituteArgs(c.args, dir);
        ctx.root = repo;
        for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
            if (ctx.args[i] == "--root") {
                ctx.root = pathFromUtf8(ctx.args[i + 1]);
                ctx.args.erase(ctx.args.begin() + static_cast<std::ptrdiff_t>(i), ctx.args.begin() + static_cast<std::ptrdiff_t>(i) + 2);
                break;
            }
        const auto o = runCaptured(run, ctx);
        const std::string all = gov::joinLines(o.lines);
        bool ok = o.exit == c.wantExit;
        std::string why;
        for (const auto& n : c.needles)
            if (all.find(n) == std::string::npos) {
                ok = false;
                why += ", missing '" + n + "'";
            }
        for (const auto& n : c.absent)
            if (all.find(n) != std::string::npos) {
                ok = false;
                why += ", unexpected '" + n + "'";
            }
        if (ok && c.after) {
            const std::string m = c.after(t.root());
            if (!m.empty()) {
                ok = false;
                why += ", " + m;
            }
        }
        cases.expect(c.name, ok, "exit " + std::to_string(o.exit) + " (want " + std::to_string(c.wantExit) + ")" + why + "\n" + all);
    }
}

// ---------------------------------------------------------------------------------------------- cross-check API
// Defined in the check sources; shared so one check can reuse another's rules (as the Python tools imported each
// other).
std::vector<std::string> qtAttributionProblems(const fs::path& package);              // qt_attribution.cpp
void plantQtFixture(const fs::path& dir);  // synthetic Qt docs (dir/Docs/Qt-6.11.1) and package (dir/pkg)
void plantQtPage(const fs::path& dir);     // generates dir/pkg attribution page from the fixture
const std::vector<std::string>& packageRequired();                                    // check_package.cpp
const std::vector<std::vector<std::string>>& packageLaunchCommands();                 // check_package.cpp
void checkPackageCases(Cases& cases, const fs::path& repo);                           // check_package.cpp
const std::vector<std::string>& sbomRulePatterns();                                   // sbom.cpp

}  // namespace mg::repo_check::rel
