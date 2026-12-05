#pragma once
// Batch R6-279 (MG-855): Python-compatible text helpers shared by the two plan-quality A/B protocol checks
// (prompt-kit-ab, songwriter-guide-ab) and the Round 4 scripted journeys check: the `re.M | re.S` section scanner of
// the former scripts (`^## <title>\s*$(.*?)(?=^## |\Z)`) and its replace form, table rows, the prompt pin parser,
// case-insensitive word-list search with Python word boundaries and line-wise edits. Header-only, so the batch adds no
// entry to a shared source list; no subcommand is registered here. Standard C++20 only; no process start, no network.
#include <cstddef>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "checks/pystyle.h"
#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check::abtext {

// ---------------------------------------------------------------------------------------------- word boundaries
// Python's \w on the code point (approximation): ASCII letters, digits and '_'; non-ASCII code points count as word
// characters except Latin-1 punctuation and symbols, general punctuation, arrows and symbols, and CJK punctuation.
inline bool isWordCp(char32_t c) {
    if (c < 0x80) return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    if (c >= 0x80 && c <= 0xBF)
        return c == 0xAA || c == 0xB2 || c == 0xB3 || c == 0xB5 || c == 0xB9 || c == 0xBA || (c >= 0xBC && c <= 0xBE);
    if (c == 0xD7 || c == 0xF7) return false;
    if (c >= 0x2000 && c <= 0x206F) return false;
    if (c >= 0x2190 && c <= 0x2BFF) return false;
    if (c >= 0x3000 && c <= 0x303F) return false;
    return true;
}
// Code point that ends just before byte i (nullopt at the start).
inline std::optional<char32_t> cpBefore(std::string_view s, std::size_t i) {
    if (i == 0) return std::nullopt;
    std::size_t b = i - 1;
    while (b > 0 && (static_cast<unsigned char>(s[b]) & 0xC0) == 0x80) --b;
    const auto cps = py::codepoints(s.substr(b, i - b));
    return cps.empty() ? std::nullopt : std::optional<char32_t>(cps.front());
}
// Code point that starts at byte i (nullopt at the end).
inline std::optional<char32_t> cpAt(std::string_view s, std::size_t i) {
    if (i >= s.size()) return std::nullopt;
    std::size_t e = i + 1;
    while (e < s.size() && (static_cast<unsigned char>(s[e]) & 0xC0) == 0x80) ++e;
    const auto cps = py::codepoints(s.substr(i, e - i));
    return cps.empty() ? std::nullopt : std::optional<char32_t>(cps.front());
}
inline bool wordBefore(std::string_view s, std::size_t i) {
    const auto c = cpBefore(s, i);
    return c && isWordCp(*c);
}
inline bool wordAt(std::string_view s, std::size_t i) {
    const auto c = cpAt(s, i);
    return c && isWordCp(*c);
}
inline bool boundaryAt(std::string_view s, std::size_t i) { return wordBefore(s, i) != wordAt(s, i); }

inline char lowerChar(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }
inline bool equalsIcaseAt(std::string_view s, std::size_t i, std::string_view lit) {
    if (i + lit.size() > s.size()) return false;
    for (std::size_t k = 0; k < lit.size(); ++k)
        if (lowerChar(s[i + k]) != lowerChar(lit[k])) return false;
    return true;
}

struct Match {
    std::size_t pos = 0;
    std::size_t len = 0;
};
// One alternative of `\b(a|b|c)\b`: its literal spellings in the order the Python engine tries them (for example
// {"participants", "participant"} for `participants?`).
using Alternative = std::vector<std::string>;

// re.search(r"\b(alt1|alt2|...)\b", s, re.I) from byte `from`: leftmost match, alternatives in order.
inline std::optional<Match> wordSearch(std::string_view s, const std::vector<Alternative>& alts, std::size_t from = 0) {
    for (std::size_t i = from; i < s.size(); ++i) {
        if (!boundaryAt(s, i)) continue;
        for (const auto& alt : alts)
            for (const auto& spelling : alt)
                if (equalsIcaseAt(s, i, spelling) && boundaryAt(s, i + spelling.size())) return Match{i, spelling.size()};
    }
    return std::nullopt;
}
// re.finditer of the same pattern: non-overlapping matches left to right.
inline std::vector<Match> wordFindAll(std::string_view s, const std::vector<Alternative>& alts) {
    std::vector<Match> out;
    std::size_t from = 0;
    while (const auto m = wordSearch(s, alts, from)) {
        out.push_back(*m);
        from = m->pos + (m->len ? m->len : 1);
    }
    return out;
}
// re.search(r"a|b|c", s, re.I) without word boundaries.
inline bool icaseContainsAny(std::string_view s, const std::vector<std::string>& lits) {
    for (std::size_t i = 0; i < s.size(); ++i)
        for (const auto& l : lits)
            if (equalsIcaseAt(s, i, l)) return true;
    return false;
}

// ---------------------------------------------------------------------------------------------- sections
inline bool lineStart(std::string_view s, std::size_t p) { return p == 0 || s[p - 1] == '\n'; }
// First line start r >= from that begins with "## ", or s.size() (the `(?=^## |\Z)` look-ahead of a lazy body).
inline std::size_t nextHeading(std::string_view s, std::size_t from) {
    for (std::size_t r = from; r < s.size(); ++r)
        if (lineStart(s, r) && s.substr(r, 3) == "## ") return r;
    return s.size();
}

struct SectionSpan {
    std::size_t dollar = 0;  // where `\s*$` stopped (the last newline of the whitespace after the heading, or the end)
    std::size_t end = 0;     // start of the next "## " line or the end of the text
};
// The first `^## <title>\s*$` of the text. requireNewline: the replace form `^## <title>\s*$\n` (the `$` must sit on a
// newline it then consumes).
inline std::optional<SectionSpan> findSection(std::string_view s, std::string_view title, bool requireNewline) {
    const std::string head = "## " + std::string(title);
    for (std::size_t p = 0; p < s.size(); ++p) {
        if (!lineStart(s, p) || s.substr(p, head.size()) != head) continue;
        const std::size_t k = p + head.size();
        std::size_t w = k;
        while (w < s.size() && pyt::isSpace(s[w])) ++w;
        std::optional<std::size_t> q;
        if (w == s.size() && !requireNewline) q = s.size();
        if (!q)
            for (std::size_t x = w; x > k; --x)
                if (s[x - 1] == '\n') {
                    q = x - 1;
                    break;
                }
        if (!q) continue;
        const std::size_t bodyFrom = requireNewline ? *q + 1 : *q;
        return SectionSpan{*q, nextHeading(s, bodyFrom)};
    }
    return std::nullopt;
}
// section(text, title): group 1 of `^## <title>\s*$(.*?)(?=^## |\Z)` with re.M | re.S, "" when absent.
inline std::string section(std::string_view s, std::string_view title) {
    const auto sp = findSection(s, title, false);
    return sp ? std::string(s.substr(sp->dollar, sp->end - sp->dollar)) : std::string();
}
// section_replace(text, title, body): re.sub(r"(^## <title>\s*$\n)(.*?)(?=^## |\Z)", \1 + body + "\n", count=1).
inline std::string sectionReplace(std::string_view s, std::string_view title, std::string_view body) {
    const auto sp = findSection(s, title, true);
    if (!sp) return std::string(s);
    return std::string(s.substr(0, sp->dollar + 1)) + std::string(body) + "\n" + std::string(s.substr(sp->end));
}

// ---------------------------------------------------------------------------------------------- tables, lines
// table_rows(block): stripped "|" lines that are not separators, split into stripped cells, header row dropped.
inline std::vector<std::vector<std::string>> tableRows(std::string_view block) {
    std::vector<std::vector<std::string>> rows;
    for (const auto& raw : splitLines(block)) {
        const std::string line = py::strip(raw);
        if (!pyt::startsWith(line, "|")) continue;
        bool sep = true;
        for (char c : line)
            if (c != '|' && c != '-' && c != ':' && c != ' ') sep = false;
        if (sep) continue;
        std::vector<std::string> cells;
        for (const auto& c : pyt::split(pyt::stripChars(line, "|"), '|')) cells.push_back(py::strip(c));
        rows.push_back(std::move(cells));
    }
    if (!rows.empty()) rows.erase(rows.begin());
    return rows;
}

// Lines of s with their "\n" (the last one without, when s does not end with a newline).
inline std::vector<std::string> linesKeepEnds(std::string_view s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (s[i] == '\n') {
            out.emplace_back(s.substr(start, i + 1 - start));
            start = i + 1;
        }
    if (start < s.size()) out.emplace_back(s.substr(start));
    return out;
}
// re.sub(r"^<prefix>.*\n", "", s, flags=re.M): drops every newline-terminated line whose start matches `prefix`
// (an ECMAScript pattern matched at the line start, no newline inside it).
inline std::string dropLines(std::string_view s, const std::regex& prefix) {
    std::string out;
    for (const auto& ln : linesKeepEnds(s)) {
        const bool terminated = !ln.empty() && ln.back() == '\n';
        const std::string body = terminated ? ln.substr(0, ln.size() - 1) : ln;
        if (terminated && std::regex_search(body, prefix, std::regex_constants::match_continuous)) continue;
        out += ln;
    }
    return out;
}

// ---------------------------------------------------------------------------------------------- pins
using PinKey = std::pair<std::string, long long>;
// pinned_hashes: {"name", version, "<64 hex>|PIN"} entries of the C++ pin sources; later sources override.
inline std::map<PinKey, std::string> pinnedHashes(const std::vector<std::string>& sources) {
    static const std::regex re(R"rx(\{"([a-z_.]+)", (\d+), "([0-9a-f]{64}|PIN)"\})rx");
    std::map<PinKey, std::string> pins;
    for (const auto& src : sources)
        for (std::sregex_iterator it(src.begin(), src.end(), re), end; it != end; ++it) {
            const auto v = py::parseInt((*it)[2].str());
            if (v) pins[{(*it)[1].str(), *v}] = (*it)[3].str();
        }
    return pins;
}
inline bool isHex64(std::string_view v) {
    if (v.size() != 64) return false;
    for (char c : v)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
// repr(sorted(set_of_(str, int)_tuples))
inline std::string reprPinKeys(const std::set<PinKey>& keys) {
    std::string out = "[";
    bool first = true;
    for (const auto& [n, v] : keys) {
        if (!first) out += ", ";
        first = false;
        out += "(" + pyt::repr(n) + ", " + std::to_string(v) + ")";
    }
    return out + "]";
}

// One row loop of the "Pinned prompts" table, shared by the two A/B checks: defects for bad rows, non-hex values and
// values that differ from the pins; returns the keys seen.
inline std::set<PinKey> checkPinRows(const std::vector<std::vector<std::string>>& rows,
                                     const std::map<PinKey, std::string>& pins, std::vector<std::string>& defects) {
    std::set<PinKey> seen;
    for (const auto& r : rows) {
        const auto ver = py::parseInt(r[1]);
        if (!ver) {
            defects.push_back("bad pinned prompt row " + pyt::reprList(r));
            continue;
        }
        const PinKey key{pyt::stripChars(r[0], "`"), *ver};
        seen.insert(key);
        const std::string value = pyt::stripChars(r[2], "`");
        const std::string label = key.first + " v" + std::to_string(key.second);
        if (!isHex64(value)) {
            defects.push_back("pinned hash of " + label + " is not a SHA-256 hex value");
        } else {
            const auto it = pins.find(key);
            if (it == pins.end() || it->second != value) defects.push_back("pinned hash of " + label + " differs from the test pin");
        }
    }
    return seen;
}

// re.search(r"^<literal>", s, re.M)
inline bool lineStartsWith(std::string_view s, std::string_view lit) {
    for (std::size_t p = 0; p < s.size(); ++p)
        if (lineStart(s, p) && s.substr(p, lit.size()) == lit) return true;
    return false;
}

// re.sub(r"## Stop rules\n(.*?)(?=^## )", "## Stop rules\n\n", s, flags=re.M | re.S)
inline std::string emptyStopRules(std::string_view s) {
    const std::string head = "## Stop rules\n";
    std::string out;
    std::size_t i = 0, copied = 0;
    while ((i = s.find(head, i)) != std::string_view::npos) {
        const std::size_t from = i + head.size();
        const std::size_t r = nextHeading(s, from);
        if (r == s.size()) {
            ++i;
            continue;
        }
        out += std::string(s.substr(copied, i - copied)) + head + "\n";
        copied = r;
        i = r;
    }
    out += std::string(s.substr(copied));
    return out;
}

// re.sub(pattern, repl, s, count=1) with an ECMAScript pattern.
inline std::string regexReplaceFirst(const std::string& s, const std::regex& re, const std::string& fmt) {
    return std::regex_replace(s, re, fmt, std::regex_constants::format_first_only);
}

}  // namespace mg::repo_check::abtext
