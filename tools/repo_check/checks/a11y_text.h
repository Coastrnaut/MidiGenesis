#pragma once
// Python-compatible text helpers for the evaluation-document checks of batch R6-271 (MG-847): the Markdown section
// split, table rows and the sentence splitters of the former scripts/accessibility_review_check.py and
// scripts/owner_walkthrough_check.py, plus a few regular-expression conveniences. Standard C++20 only; no subcommand
// is registered here. Inputs are read with universal newlines (ux::readUniversal), like Path.read_text.
#include <map>
#include <regex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mg::repo_check::a11y {

// Python dict of `## ` heading -> "\n".join(body lines): insertion order of the first occurrence, a repeated heading
// restarts its body (out[cur] = []).
struct Sections {
    std::vector<std::string> order;
    std::map<std::string, std::string> body;
    bool has(const std::string& k) const { return body.count(k) != 0; }
    std::string get(const std::string& k) const {  // dict.get(k, "")
        const auto it = body.find(k);
        return it == body.end() ? std::string() : it->second;
    }
};
Sections sections(std::string_view text);

// "\n".join of a list of lines and str.split("\n").
std::string joinLines(const std::vector<std::string>& lines);
std::vector<std::string> splitNl(std::string_view text);

// [c.strip() for c in s.strip("|").split("|")]
std::vector<std::string> cells(std::string_view s);
// Table rows of a section body without the header row; separator rows skipped. accessibility_review_check.py skips a
// row whose characters are all in "|-: "; owner_walkthrough_check.py skips rows matching ^\|[\s:|-]+\|$.
std::vector<std::vector<std::string>> tableRowsA11y(std::string_view body);
std::vector<std::vector<std::string>> tableRowsOwner(std::string_view body);

// re.split(r"(?<=[.!?])\s+|\n", text)
std::vector<std::string> splitSentencesA11y(std::string_view text);
// re.split(r"(?<=[.!?])\s+|\n\s*\n|\n[-*|]", text)
std::vector<std::string> splitSentencesOwner(std::string_view text);

// Python str.lower() / str.strip() on ASCII text, s[:n] on code points.
std::string lower(std::string_view s);
std::string strip(std::string_view s);
std::string head(std::string_view s, std::size_t codePoints);

// re.search / re.match / re.fullmatch with ECMAScript grammar. Patterns are written in Python syntax; the only
// rewrite needed for ECMAScript is "[\s-]" -> "[-\s]" (a class escape followed by a dash).
std::regex compile(std::string_view pythonPattern, bool icase = false);
bool search(const std::regex& re, std::string_view s);
bool fullmatch(const std::regex& re, std::string_view s, std::smatch* m = nullptr);
std::vector<std::string> findall(const std::regex& re, std::string_view s);  // group 1 of every match

// text.replace(from, to) (all) and text.replace(from, to, 1).
std::string replaceAll(std::string text, std::string_view from, std::string_view to);
std::string replaceFirst(std::string text, std::string_view from, std::string_view to);
// re.sub over whole lines with re.M: `edit(line)` returns the replacement for a matching line (including its "\n"
// when the pattern consumed it) or nullopt-like {false, ""} to leave the line; at most `count` lines (0 = all).
struct LineEdit {
    bool matched = false;
    std::string replacement;
};
std::string subLines(const std::string& text, LineEdit (*edit)(const std::string& lineWithNl), int count);

}  // namespace mg::repo_check::a11y
