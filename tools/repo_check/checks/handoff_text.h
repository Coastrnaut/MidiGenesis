#pragma once
// Shared text rules of the handoff checks (MG-851, R6-275): the parts scripts/round5_handoff_check.py imported from
// scripts/handoff_check.py (section, FENCE, EMAIL, PROFILE) and the attribution patterns both took from the
// quality-gate scan (quality_gate.cpp, was scripts/quality_gate.py), plus Python-faithful helpers for the planted
// cases (ledger edits, literal and line edits).
// Header-only so the batch adds no entry to a shared source list. Portable standard C++20; no process start, no
// network. No subcommand is registered here.
#include <optional>
#include <regex>
#include <string>
#include <string_view>
#include <vector>

#include "checks/gov_text.h"

namespace mg::repo_check::handoff {

namespace fs = std::filesystem;

// handoff_check.section: the lines after the line whose strip() equals heading, up to the next "## " line, joined
// with "\n"; nullopt when the heading is absent.
inline std::optional<std::string> section(std::string_view text, std::string_view heading) {
    std::vector<std::string> out;
    bool inside = false;
    for (const auto& ln : splitLines(text)) {
        if (py::strip(ln) == heading) {
            inside = true;
            continue;
        }
        if (inside && py::startsWith(ln, "## ")) break;
        if (inside) out.push_back(ln);
    }
    if (!inside) return std::nullopt;
    return gov::joinLines(out);
}

inline std::string sectionOr(std::string_view text, std::string_view heading) {
    return section(text, heading).value_or(std::string());
}

// "\n".join(FENCE.findall(body)) with FENCE = ^```[^\n]*\n(.*?)^``` (re.M | re.S): an opener line starting with three
// backticks that is followed by a newline, then the body lines (each with its newline) up to the next line starting
// with three backticks.
inline std::string fencedBlocks(std::string_view body) {
    std::vector<std::string> blocks;
    std::size_t pos = 0;
    const std::size_t n = body.size();
    while (pos < n) {
        // pos is a line start
        const std::size_t eol = body.find('\n', pos);
        if (body.substr(pos, 3) == "```" && eol != std::string_view::npos) {
            std::size_t p = eol + 1;
            bool closed = false;
            while (p <= n) {
                if (body.substr(p, 3) == "```") {
                    blocks.emplace_back(body.substr(eol + 1, p - (eol + 1)));
                    closed = true;
                    break;
                }
                const std::size_t e = body.find('\n', p);
                if (e == std::string_view::npos) break;
                p = e + 1;
            }
            if (closed) {
                // the search resumes after the closing backticks; the rest of that line holds no line start
                const std::size_t e = body.find('\n', p + 3);
                if (e == std::string_view::npos) break;
                pos = e + 1;
                continue;
            }
        }
        if (eol == std::string_view::npos) break;
        pos = eol + 1;
    }
    return gov::joinLines(blocks);
}

// handoff_check.EMAIL and PROFILE, searched per line.
inline bool hasEmail(const std::string& line) {
    static const std::regex rx(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,})");
    return std::regex_search(line, rx);
}
inline bool hasProfile(const std::string& line) {
    static const std::regex rx(R"([A-Za-z]:\\Users\\)", std::regex::icase);
    return std::regex_search(line, rx);
}

// the quality-gate ATTRIBUTION patterns (verbatim copy; the words are joined from fragments there as here).
inline bool hasAttribution(const std::string& text) {
    static const std::regex a(std::string(R"(\bco-auth)") + "ored-by", std::regex::icase);
    static const std::regex b(std::string(R"(\bgenerated\s+with\s+)") + R"(claude\s+code)", std::regex::icase);
    return std::regex_search(text, a) || std::regex_search(text, b);
}

// re.findall(r"`([^`]+)`", s)
inline std::vector<std::string> backticked(std::string_view s) {
    std::vector<std::string> out;
    std::size_t pos = 0;
    while (true) {
        const std::size_t a = s.find('`', pos);
        if (a == std::string_view::npos) break;
        const std::size_t b = s.find('`', a + 1);
        if (b == std::string_view::npos) break;
        if (b > a + 1) {
            out.emplace_back(s.substr(a + 1, b - a - 1));
            pos = b + 1;
        } else {
            pos = a + 1;  // "``": the empty pair matches nothing; the second backtick may open a match
        }
    }
    return out;
}

// re.search(r"\b[0-9a-f]{8,40}\b", s)
inline bool hasRevision(const std::string& s) {
    static const std::regex rx(R"(\b[0-9a-f]{8,40}\b)");
    return std::regex_search(s, rx);
}

inline bool hasResearchPreview(const std::string& s) {
    return py::lowerAscii(s).find("research preview") != std::string::npos;
}

// re.findall(r"\bMG-\d{3}\b", s)
inline std::vector<std::string> mgIds(const std::string& s) {
    static const std::regex rx(R"(\bMG-\d{3}\b)");
    std::vector<std::string> out;
    for (auto it = std::sregex_iterator(s.begin(), s.end(), rx); it != std::sregex_iterator(); ++it)
        out.push_back(it->str());
    return out;
}

inline bool isPySpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

// re.findall(r"^\d+\.\s+(.+)$", body, re.M): \s+ may cross newlines and backtracks; (.+) runs to the end of a line.
inline std::vector<std::string> numberedItems(std::string_view body) {
    std::vector<std::string> out;
    const std::size_t n = body.size();
    std::size_t pos = 0;
    while (pos < n) {
        std::size_t lineEnd = body.find('\n', pos);
        std::size_t i = pos, next = lineEnd == std::string_view::npos ? n : lineEnd + 1;
        while (i < n && body[i] >= '0' && body[i] <= '9') ++i;
        if (i > pos && i < n && body[i] == '.') {
            const std::size_t j = i + 1;
            std::size_t k = j;
            while (k < n && isPySpace(body[k])) ++k;
            if (k > j) {
                std::optional<std::size_t> start;
                if (k < n) {
                    start = k;
                } else {
                    for (std::size_t p = k - 1; p > j; --p)
                        if (body[p] != '\n') {
                            start = p;
                            break;
                        }
                }
                if (start) {
                    const std::size_t e = body.find('\n', *start);
                    const std::size_t end = e == std::string_view::npos ? n : e;
                    out.emplace_back(body.substr(*start, end - *start));
                    // the next match starts at a line start after the match end
                    next = e == std::string_view::npos ? n : e + 1;
                }
            }
        }
        pos = next;
    }
    return out;
}

// handoff_check.table_rows: "|" lines that are not separator rows (^\|\s*:?-), header skipped, cells stripped.
inline std::vector<std::vector<std::string>> tableRows(std::string_view body) {
    static const std::regex sep(R"(^\|\s*:?-)");
    std::vector<std::vector<std::string>> rows;
    bool header = true;
    for (const auto& ln : splitLines(body)) {
        if (!py::startsWith(ln, "|") || std::regex_search(ln, sep)) continue;
        if (header) {
            header = false;
            continue;
        }
        std::string s = py::strip(ln);
        std::size_t a = 0, b = s.size();
        while (a < b && s[a] == '|') ++a;
        while (b > a && s[b - 1] == '|') --b;
        s = s.substr(a, b - a);
        std::vector<std::string> cells;
        std::size_t p = 0;
        while (true) {
            const std::size_t q = s.find('|', p);
            cells.push_back(py::strip(s.substr(p, q == std::string::npos ? std::string::npos : q - p)));
            if (q == std::string::npos) break;
            p = q + 1;
        }
        rows.push_back(std::move(cells));
    }
    return rows;
}

// str(x) of a ledger value (None for a missing key).
inline std::string pyStr(const py::Value* v) { return v ? py::str(*v) : std::string("None"); }

// ---------------------------------------------------------------------------------------------- planted cases

// str.replace(old, new, 1) on a file; prints a note and leaves the file when old is absent (the Python mutation
// raised, so the case could not be detected).
inline void editFile(const fs::path& root, std::string_view rel, std::string_view from, std::string_view to,
                     int count = 1) {
    const fs::path p = root / pathFromUtf8(rel);
    std::string t = py::readText(p).value_or(std::string());
    if (t.find(from) == std::string::npos) {
        std::cout << "self-test mutation did not apply: " << from << "\n";
        return;
    }
    std::size_t pos = 0;
    int done = 0;
    while ((count < 0 || done < count) && (pos = t.find(from, pos)) != std::string::npos) {
        t.replace(pos, from.size(), to);
        pos += to.size();
        ++done;
    }
    py::writeText(p, t);
}

// Removes every line of section heading (in file rel) that contains needle (s.replace(body, new_body, 1)).
inline bool dropSectionLines(const fs::path& root, std::string_view rel, std::string_view heading,
                             std::string_view needle) {
    const fs::path p = root / pathFromUtf8(rel);
    const std::string s = py::readText(p).value_or(std::string());
    const auto body = section(s, heading);
    if (!body) return false;
    std::vector<std::string> kept;
    for (const auto& ln : splitLines(*body))
        if (ln.find(needle) == std::string::npos) kept.push_back(ln);
    const std::string nb = gov::joinLines(kept);
    if (nb == *body) {
        std::cout << "self-test mutation did not apply: " << needle << " in " << heading << "\n";
        return false;
    }
    std::string out = s;
    const auto at = out.find(*body);
    if (at != std::string::npos) out.replace(at, body->size(), nb);
    py::writeText(p, out);
    return true;
}

inline std::optional<py::Value> readLedger(const fs::path& p) {
    const auto t = py::readText(p);
    if (!t) return std::nullopt;
    return py::loads(*t);
}

inline void writeLedger(const fs::path& p, const py::Value& v) { py::writeText(p, py::dumps(v)); }

inline py::Value* featureById(py::Value& doc, std::string_view id) {
    py::Value* fs_ = doc.find("features");
    if (!fs_ || !fs_->isArr()) return nullptr;
    for (auto& f : fs_->items())
        if (f.isObj()) {
            const py::Value* fid = f.find("id");
            if (fid && fid->isStr() && fid->str() == id) return &f;
        }
    return nullptr;
}

// int(id[3:]) for "MG-NNN" ids (nullopt otherwise).
inline std::optional<long long> idNumber(std::string_view id) {
    if (id.size() < 4 || id.substr(0, 3) != "MG-") return std::nullopt;
    return py::parseInt(id.substr(3));
}

}  // namespace mg::repo_check::handoff
