#pragma once
// Text helpers for the documentation note and guide checks (human-factors notes, onboarding research, song craft
// register, user guides): line splitting, Markdown table cells, '## ' section maps, single-line regex find/replace and
// string replace on UTF-8 text, with the semantics the checked notes were written against. Header-only, standard
// C++20; no subcommand is registered here. Lower-casing covers ASCII only: the checked notes and guides are ASCII.
// Provenance: MG-850.
#include <filesystem>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "helpers/py_json.h"
#include "helpers/source_register.h"
#include "repo_check.h"
#include "midigenesis/core/text.h"

namespace mg::repo_check::notetext {

namespace fs = std::filesystem;

// str.split("\n")
inline std::vector<std::string> splitNl(std::string_view text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t k = 0; k <= text.size(); ++k)
        if (k == text.size() || text[k] == '\n') {
            out.emplace_back(text.substr(start, k - start));
            start = k + 1;
        }
    return out;
}

using mg::text::join;  // MG-1028: the shared helper (identical behaviour, MG-1023 contract)

inline bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
inline bool endsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.substr(s.size() - p.size()) == p;
}
inline bool contains(std::string_view s, std::string_view needle) { return s.find(needle) != std::string_view::npos; }

// One note of a page that holds several (docs/lab/engineering/research/studio-research-notes.md): the text between the
// line `<!-- note: <id> -->` and the next such line or the end. A page without any such line is one note and is
// returned whole (the planted single-note files). A page with note lines but without this id gives an empty text, so
// the caller fails instead of checking another feature's note; so does a page that has the line of this id twice.
inline std::string notePart(const std::string& page, const std::string& id) {
    const std::string open = "<!-- note: ";
    if (page.find(open) == std::string::npos) return page;
    const std::string mine = open + id + " -->";
    const auto at = page.find(mine);
    if (at == std::string::npos || page.find(mine, at + 1) != std::string::npos) return {};
    const auto lineEnd = page.find('\n', at);
    if (lineEnd == std::string::npos) return {};
    const auto begin = lineEnd + 1;
    const auto next = page.find(open, begin);
    return page.substr(begin, next == std::string::npos ? std::string::npos : next - begin);
}

// str.lstrip() / str.rstrip(chars) / str.strip(chars)
inline std::string lstrip(std::string_view s) {
    const auto cps = py::codepoints(s);
    std::size_t i = 0, bytes = 0;
    while (i < cps.size() && py::isSpace(cps[i])) {
        std::string tmp;
        py::appendUtf8(tmp, cps[i]);
        bytes += tmp.size();
        ++i;
    }
    return std::string(s.substr(bytes));
}
inline std::string stripChars(std::string_view s, std::string_view chars) {
    std::size_t b = 0, e = s.size();
    while (b < e && chars.find(s[b]) != std::string_view::npos) ++b;
    while (e > b && chars.find(s[e - 1]) != std::string_view::npos) --e;
    return std::string(s.substr(b, e - b));
}
inline std::string rstripChars(std::string_view s, std::string_view chars) {
    std::size_t e = s.size();
    while (e > 0 && chars.find(s[e - 1]) != std::string_view::npos) --e;
    return std::string(s.substr(0, e));
}

// [c.strip() for c in line.strip().strip("|").split("|")]
inline std::vector<std::string> cells(std::string_view line) {
    const std::string inner = stripChars(py::strip(line), "|");
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t k = 0; k <= inner.size(); ++k)
        if (k == inner.size() || inner[k] == '|') {
            out.push_back(py::strip(std::string_view(inner).substr(start, k - start)));
            start = k + 1;
        }
    return out;
}

// The sections() of round4/round5_research_check.py: '## ' heading (re.match(r"^## (.+?)\s*$") then strip) -> the
// lines up to the next such heading; a repeated heading keeps the last body (dict assignment).
inline std::map<std::string, std::vector<std::string>> sectionMap(std::string_view text) {
    const auto lines = splitNl(text);
    std::vector<std::pair<std::size_t, std::string>> heads;
    for (std::size_t i = 0; i < lines.size(); ++i)
        if (startsWith(lines[i], "## ") && lines[i].size() > 3) heads.emplace_back(i, py::strip(lines[i].substr(3)));
    std::map<std::string, std::vector<std::string>> out;
    for (std::size_t k = 0; k < heads.size(); ++k) {
        const std::size_t end = k + 1 < heads.size() ? heads[k + 1].first : lines.size();
        out[heads[k].second] = std::vector<std::string>(lines.begin() + static_cast<std::ptrdiff_t>(heads[k].first + 1),
                                                       lines.begin() + static_cast<std::ptrdiff_t>(end));
    }
    return out;
}

inline const std::vector<std::string>& sectionOr(const std::map<std::string, std::vector<std::string>>& m,
                                                 const std::string& key) {
    static const std::vector<std::string> empty;
    const auto it = m.find(key);
    return it == m.end() ? empty : it->second;
}

// re.findall with one group (group 1) or none (whole match).
inline std::vector<std::string> findall(const std::regex& re, std::string_view s, int group = 1) {
    std::vector<std::string> out;
    const std::string str(s);
    for (std::sregex_iterator it(str.begin(), str.end(), re), end; it != end; ++it)
        out.push_back((*it)[static_cast<std::size_t>(group)].str());
    return out;
}
inline bool search(const std::regex& re, std::string_view s) {
    const std::string str(s);
    return std::regex_search(str, re);
}
inline bool fullmatch(const std::regex& re, std::string_view s) {
    const std::string str(s);
    return std::regex_match(str, re);
}

// str.replace(from, to) and str.replace(from, to, 1)
using mg::text::replaceAll;  // MG-1028: the shared helper (identical behaviour, MG-1023 contract)
inline std::string replaceFirst(std::string s, std::string_view from, std::string_view to) {
    const auto pos = s.find(from);
    if (pos != std::string::npos) s.replace(pos, from.size(), to);
    return s;
}

// re.sub(pattern, repl, text, count, flags=re.M) for a pattern that starts with '^' and cannot cross a line end:
// applied to each line (without its '\n'); at most `count` lines change (0 = every match). `repl` uses $1 syntax.
inline std::string subLines(const std::string& text, const std::regex& re, const std::string& repl, int count = 0) {
    std::vector<std::string> lines = splitNl(text);
    int done = 0;
    for (auto& ln : lines) {
        if (count && done >= count) break;
        std::smatch m;
        if (std::regex_search(ln, m, re, std::regex_constants::match_continuous)) {
            ln = m.format(repl) + m.suffix().str();
            ++done;
        }
    }
    return join(lines, "\n");
}

// re.sub(r"^<prefix>.*\n", "", text, flags=re.M): drops every line starting with prefix that ends with '\n'.
inline std::string dropLinesStartingWith(const std::string& text, std::string_view prefix) {
    const auto lines = splitNl(text);
    std::vector<std::string> kept;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const bool hasNl = i + 1 < lines.size();
        if (hasNl && startsWith(lines[i], prefix)) continue;
        kept.push_back(lines[i]);
    }
    return join(kept, "\n");
}

// Universal-newline UTF-8 read like Path.read_text(encoding="utf-8"); error text like the Python OSError /
// UnicodeDecodeError message prefix.
inline bool validUtf8(std::string_view s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        int n = c < 0x80 ? 0 : (c >> 5) == 0x6 ? 1 : (c >> 4) == 0xE ? 2 : (c >> 3) == 0x1E ? 3 : -1;
        if (n < 0 || (n == 1 && c < 0xC2)) return false;
        if (n > 0 && i + static_cast<std::size_t>(n) >= s.size()) return false;
        for (int k = 1; k <= n; ++k)
            if ((static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) >> 6) != 0x2) return false;
        i += static_cast<std::size_t>(n) + 1;
    }
    return true;
}
inline std::optional<std::string> readUtf8(const fs::path& p, std::string* error) {
    auto t = py::readText(p);
    if (!t) {
        if (error) *error = "[Errno 2] No such file or directory: " + sreg::pathRepr(p);
        return std::nullopt;
    }
    if (!validUtf8(*t)) {
        if (error) *error = "'utf-8' codec can't decode bytes";
        return std::nullopt;
    }
    return t;
}

// Writes `text` to root/rel (folders created). Used by the planted roots of --plant.
inline bool writeFile(const fs::path& root, std::string_view rel, std::string_view text) {
    return py::writeText(root / pathFromUtf8(rel), text);
}

// Copies one file (folders created); false when the source is not a regular file.
inline bool copyFile(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    if (!fs::is_regular_file(from, ec)) return false;
    fs::create_directories(to.parent_path(), ec);
    fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
    return !ec;
}

// Name of a planted case folder: lower-case letters and digits, other characters as '_'.
inline std::string caseDir(std::string_view name) {
    std::string out;
    for (char c : name) {
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') out += c;
        else if (c >= 'A' && c <= 'Z') out += static_cast<char>(c - 'A' + 'a');
        else out += '_';
    }
    return out;
}

// Value of an option `--name VALUE` in args, if present.
inline std::optional<std::string> option(const std::vector<std::string>& args, std::string_view name) {
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == name) return args[i + 1];
    return std::nullopt;
}
inline bool flag(const std::vector<std::string>& args, std::string_view name) {
    for (const auto& a : args)
        if (a == name) return true;
    return false;
}

// root / p with Python's Path semantics (an absolute p wins).
inline fs::path joinPath(const fs::path& root, std::string_view p) { return root / pathFromUtf8(p); }

}  // namespace mg::repo_check::notetext
