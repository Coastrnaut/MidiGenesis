// size-report (CTest governance.size_report, governance.size_report_fixtures; MG-1167, refactor group F09).
//   mg_repo_check size-report [--root DIR] [--files FILE] [--out FILE] [--previous FILE] [--commit SHA] [--pinned FILE]
//                             [--write]
// Lists the longest C++ and CMake files and functions of four areas (product src/ include/, tooling tools/, tests
// tests/, build cmake/ and every CMakeLists.txt) as refactor candidates, with per-area totals and the change since the
// last report. It never fails on size: exit 0 whenever the report is written, 2 when it cannot be written or an option
// is bad, never 1.
//   --out FILE       the Markdown report (default <root>/build/reports/size-report.md)
//   --previous FILE  the last report, a tab-separated copy (default <root>/tools/repo_check/data/size-report.tsv)
//   --write          also writes this run's tab-separated copy to the --previous path (refreshes the last report)
//   --commit SHA     the commit line of the report (default "unknown"); the report holds no date or time
//   --pinned FILE    pinned paths, one per line, instead of the registration paths of the ledger (mg_ledger
//                    registration-paths: the fixed list, the tracked *frozen.json files and every path they name)
// Plain string steps only (no regular expressions). Paths that name the holdout are counted, never opened or listed.
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "ledger/process.h"
#include "ledger/repath.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr int kListed = 20;
const char* const kAreas[] = {"product", "tooling", "tests", "build"};

struct Func {
    std::string name;
    int first = 0;  // line of the name (1-based)
    int last = 0;   // line of the closing brace or end command
    int code = 0;
};

struct FileInfo {
    std::string path;
    std::string area;
    int lines = 0;
    int code = 0;
    std::vector<Func> funcs;
};

struct Item {  // one listed file or function
    std::string path;
    std::string name;  // empty for a file
    int lines = 0;
    int code = 0;
};

struct Totals {
    long files = 0, lines = 0, code = 0, functions = 0;
};

struct Previous {
    bool found = false;
    std::string note;  // why it could not be read, when it exists
    std::string commit;
    std::map<std::string, Totals> totals;
    std::vector<Item> files, functions;
};

bool namesHoldout(const std::string& path) { return asciiLower(path).find("holdout") != std::string::npos; }

std::string baseName(const std::string& path) { return path.substr(path.rfind('/') + 1); }

bool endsWith(const std::string& s, std::string_view tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

bool isCMake(const std::string& path) { return baseName(path) == "CMakeLists.txt" || endsWith(path, ".cmake"); }

bool isCpp(const std::string& path) {
    for (const char* ext : {".cpp", ".cc", ".cxx", ".h", ".hpp", ".hh", ".hxx", ".ipp", ".inl"})
        if (endsWith(path, ext)) return true;
    return false;
}

std::string areaOf(const std::string& path) {
    if (baseName(path) == "CMakeLists.txt" || path.rfind("cmake/", 0) == 0) return "build";
    if (path.rfind("src/", 0) == 0 || path.rfind("include/", 0) == 0) return "product";
    if (path.rfind("tools/", 0) == 0) return "tooling";
    if (path.rfind("tests/", 0) == 0) return "tests";
    return "";
}

// The rule that excludes a path, or "" when it is counted.
std::string exclusionRule(const std::string& path) {
    const std::string p = "/" + path;
    if (p.find("/fixtures/") != std::string::npos) return "fixture data (a fixtures/ folder)";
    if (p.find("/planted/") != std::string::npos) return "planted cases (a planted/ folder)";
    if (p.find("/generated/") != std::string::npos) return "generated (a generated/ folder)";
    for (const char* tp : {"/third_party/", "/thirdparty/", "/external/", "/vendor/"})
        if (p.find(tp) != std::string::npos) return "third-party code";
    return "";
}

bool isIdentChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

// ---- C++ scanner ----

// Blanks comments, the contents of string, character and raw-string literals, and preprocessor lines (each replaced
// character becomes a space; line breaks stay). codeLine[i] is true when line i+1 has code (anything outside a comment).
std::string cleanCpp(const std::string& text, std::vector<bool>& codeLine) {
    std::string out = text;
    int line = 0;
    codeLine.assign(1, false);
    auto mark = [&](char c) {
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n' && c != '\f' && c != '\v') codeLine[static_cast<std::size_t>(line)] = true;
    };
    auto newline = [&]() {
        ++line;
        codeLine.push_back(false);
    };
    bool lineStart = true;  // only whitespace so far on this line
    std::size_t i = 0;
    const std::size_t n = text.size();
    while (i < n) {
        const char c = text[i];
        if (c == '\n') {
            newline();
            lineStart = true;
            ++i;
            continue;
        }
        if (lineStart && c == '#') {  // preprocessor line, with backslash continuations
            while (i < n && text[i] != '\n') {
                mark(text[i]);
                if (text[i] == '\\' && i + 1 < n && text[i + 1] == '\n') {
                    out[i] = ' ';
                    ++i;
                    newline();
                    ++i;
                    continue;
                }
                if (text[i] == '/' && i + 1 < n && text[i + 1] == '/') break;  // the comment is handled below
                out[i] = ' ';
                ++i;
            }
            lineStart = false;
            continue;
        }
        if (c != ' ' && c != '\t' && c != '\r') lineStart = false;
        if (c == '/' && i + 1 < n && text[i + 1] == '/') {
            while (i < n && text[i] != '\n') out[i++] = ' ';
            continue;
        }
        if (c == '/' && i + 1 < n && text[i + 1] == '*') {
            out[i] = out[i + 1] = ' ';
            i += 2;
            while (i < n && !(text[i] == '*' && i + 1 < n && text[i + 1] == '/')) {
                if (text[i] == '\n') {
                    newline();
                } else {
                    out[i] = ' ';
                }
                ++i;
            }
            if (i < n) {
                out[i] = out[i + 1] = ' ';
                i += 2;
            }
            continue;
        }
        if (c == '"' && i > 0 && text[i - 1] == 'R' && (i < 2 || !isIdentChar(text[i - 2]) || text[i - 2] == '8' ||
                                                        text[i - 2] == 'u' || text[i - 2] == 'U' || text[i - 2] == 'L')) {
            // raw string R"delim( ... )delim"
            mark(c);
            const std::size_t open = text.find('(', i + 1);
            if (open == std::string::npos) {
                ++i;
                continue;
            }
            const std::string close = ")" + text.substr(i + 1, open - i - 1) + "\"";
            std::size_t end = text.find(close, open + 1);
            if (end == std::string::npos) end = n;
            for (std::size_t k = i + 1; k < end && k < n; ++k) {
                if (text[k] == '\n') {
                    newline();
                } else {
                    mark(text[k]);
                    out[k] = ' ';
                }
            }
            i = std::min(n, end + close.size());
            continue;
        }
        if (c == '\'') {  // a digit separator (1'000) is not a literal
            std::size_t b = i;
            while (b > 0 && (isIdentChar(text[b - 1]) || text[b - 1] == '\'')) --b;
            if (b < i && text[b] >= '0' && text[b] <= '9') {
                mark(c);
                ++i;
                continue;
            }
        }
        if (c == '"' || c == '\'') {
            mark(c);
            ++i;
            while (i < n && text[i] != c && text[i] != '\n') {
                mark(text[i]);
                if (text[i] == '\\' && i + 1 < n) {
                    out[i] = ' ';
                    ++i;
                    if (text[i] == '\n') {
                        newline();
                        ++i;
                        continue;
                    }
                }
                out[i] = ' ';
                ++i;
            }
            if (i < n && text[i] == c) {
                mark(c);
                ++i;
            }
            continue;
        }
        mark(c);
        ++i;
    }
    return out;
}

// Removes everything inside parentheses (keeps the outer ones) so "f(a, (b))" reads "f()".
std::string flattenParens(const std::string& s) {
    std::string out;
    int depth = 0;
    for (char c : s) {
        if (c == '(') {
            if (depth == 0) out += c;
            ++depth;
        } else if (c == ')') {
            if (depth > 0) --depth;
            if (depth == 0) out += c;
        } else if (depth == 0) {
            out += c;
        }
    }
    return out;
}

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// Where the word `word` starts in `s`, searched from `from`, or npos.
std::size_t findWord(const std::string& s, const std::string& word, std::size_t from) {
    for (std::size_t k = s.find(word, from); k != std::string::npos; k = s.find(word, k + 1))
        if ((k == 0 || !isIdentChar(s[k - 1])) && (k + word.size() >= s.size() || !isIdentChar(s[k + word.size()]))) return k;
    return std::string::npos;
}

// Blanks every "=" that starts no initializer: the ones in an operator's name (operator=, operator+=, operator==) and the
// ones of the defaults in `template <class T = int>`. Parameter defaults are gone already (flattenParens).
std::string withoutNamedEquals(std::string flat) {
    for (std::size_t k = findWord(flat, "operator", 0); k != std::string::npos; k = findWord(flat, "operator", k + 1)) {
        std::size_t e = k + 8;
        while (e < flat.size() && isSpace(flat[e])) ++e;
        while (e < flat.size() && std::string("+-*/%^&|~!=<>").find(flat[e]) != std::string::npos) flat[e++] = ' ';
    }
    for (std::size_t k = findWord(flat, "template", 0); k != std::string::npos; k = findWord(flat, "template", k + 1)) {
        std::size_t e = k + 8;
        while (e < flat.size() && isSpace(flat[e])) ++e;
        for (int depth = 0; e < flat.size(); ++e) {
            if (flat[e] == '<') ++depth;
            if (flat[e] == '>') --depth;
            if (depth <= 0) break;
            if (flat[e] == '=') flat[e] = ' ';
        }
    }
    return flat;
}

// Kind of a brace that opens after `head` (the code since the last ';', '{' or '}' at this level).
enum class Brace { Function, Scope, Other };

Brace classify(const std::string& head, std::size_t* nameEnd) {
    const std::string flat = withoutNamedEquals(flattenParens(head));
    // An initializer (`= {`, `x = [](...) {`) is never a function.
    for (std::size_t k = 0; k < flat.size(); ++k)
        if (flat[k] == '=' && (k + 1 >= flat.size() || flat[k + 1] != '=') && (k == 0 || std::string("=!<>").find(flat[k - 1]) == std::string::npos))
            return Brace::Other;
    // Words that open a scope that may hold functions.
    std::istringstream words(flat);
    std::string w;
    bool scope = false, other = false;
    while (words >> w) {
        if (w == "namespace" || w == "class" || w == "struct" || w == "union" || w == "extern") scope = true;
        if (w == "enum") other = true;
    }
    if (other) return Brace::Other;
    // The parameter list: the last top-level "(...)" before an initializer list colon (a single ':').
    std::size_t cut = head.size();
    int depth = 0;
    for (std::size_t k = 0; k < head.size(); ++k) {
        const char c = head[k];
        if (c == '(') ++depth;
        if (c == ')' && depth > 0) --depth;
        if (c == ':' && depth == 0 && (k + 1 >= head.size() || head[k + 1] != ':') && (k == 0 || head[k - 1] != ':')) {
            // a constructor's initializer list starts after its parameter list
            if (head.find(')') != std::string::npos && head.find(')') < k) {
                cut = k;
                break;
            }
        }
    }
    if (cut < head.size()) {  // after an initializer list, `name{` initializes a member; the body follows it
        std::size_t e = head.size();
        while (e > 0 && (head[e - 1] == ' ' || head[e - 1] == '\t' || head[e - 1] == '\r' || head[e - 1] == '\n')) --e;
        if (e > 0 && isIdentChar(head[e - 1])) return Brace::Other;
    }
    std::size_t close = head.rfind(')', cut == 0 ? 0 : cut - 1);
    if (close == std::string::npos || close >= cut) return scope ? Brace::Scope : Brace::Other;
    depth = 0;
    std::size_t open = std::string::npos;
    for (std::size_t k = close + 1; k-- > 0;) {
        if (head[k] == ')') ++depth;
        if (head[k] == '(') {
            if (--depth == 0) {
                open = k;
                break;
            }
        }
    }
    if (open == std::string::npos) return Brace::Other;
    if (scope && flat.find("namespace") != std::string::npos) return Brace::Scope;
    *nameEnd = open;
    return Brace::Function;
}

std::vector<Func> cppFunctions(const std::string& text, const std::vector<bool>& codeLine, const std::vector<std::size_t>& lineStarts) {
    auto lineOf = [&](std::size_t pos) {
        return static_cast<int>(std::upper_bound(lineStarts.begin(), lineStarts.end(), pos) - lineStarts.begin()) + 1;
    };
    std::vector<Func> out;
    std::vector<Brace> stack;  // open braces outside functions
    std::size_t headStart = 0;
    int otherDepth = 0;  // depth of Other braces at a scope level (their text stays in the head)
    std::size_t i = 0;
    const std::size_t n = text.size();
    while (i < n) {
        const char c = text[i];
        if (c == ';' && otherDepth == 0) {
            headStart = i + 1;
        } else if (c == '{') {
            if (otherDepth > 0) {
                ++otherDepth;
            } else {
                const std::string head = text.substr(headStart, i - headStart);
                std::size_t nameEnd = 0;
                const Brace kind = classify(head, &nameEnd);
                if (kind == Brace::Function) {
                    // name: the word before the parameter list
                    std::size_t e = headStart + nameEnd;
                    while (e > headStart && (text[e - 1] == ' ' || text[e - 1] == '\t' || text[e - 1] == '\r' || text[e - 1] == '\n')) --e;
                    std::size_t b = e;
                    // an operator's name is its word and its signs: operator+=, operator*, operator()
                    const std::string before = text.substr(headStart, e - headStart);
                    for (std::size_t k = findWord(before, "operator", 0); k != std::string::npos; k = findWord(before, "operator", k + 1)) {
                        std::size_t s = k + 8;
                        while (s < before.size() && !isIdentChar(before[s])) ++s;
                        if (s == before.size()) b = headStart + k;
                    }
                    while (b > headStart && text[b - 1] != ' ' && text[b - 1] != '\t' && text[b - 1] != '\n' &&
                           text[b - 1] != '\r' && text[b - 1] != '*' && text[b - 1] != '&' && text[b - 1] != '(' &&
                           text[b - 1] != ',' && text[b - 1] != '>')
                        --b;
                    Func f;
                    f.name = text.substr(b, e - b);
                    if (f.name.empty()) f.name = "(unnamed)";
                    f.first = lineOf(b == e ? i : b);
                    // the body: to the matching brace
                    int depth = 1;
                    std::size_t k = i + 1;
                    while (k < n && depth > 0) {
                        if (text[k] == '{') ++depth;
                        if (text[k] == '}') --depth;
                        ++k;
                    }
                    f.last = lineOf(k == 0 ? 0 : k - 1);
                    for (int l = f.first; l <= f.last; ++l)
                        if (static_cast<std::size_t>(l - 1) < codeLine.size() && codeLine[static_cast<std::size_t>(l - 1)]) ++f.code;
                    out.push_back(f);
                    i = k;
                    headStart = k;
                    continue;
                }
                if (kind == Brace::Scope) {
                    stack.push_back(kind);
                    headStart = i + 1;
                } else {
                    otherDepth = 1;
                }
            }
        } else if (c == '}') {
            if (otherDepth > 0) {
                --otherDepth;
            } else {
                if (!stack.empty()) stack.pop_back();
                headStart = i + 1;
            }
        }
        ++i;
    }
    return out;
}

// ---- CMake scanner ----

std::vector<Func> cmakeFunctions(const std::vector<std::string>& lines, const std::vector<bool>& codeLine) {
    std::vector<Func> out;
    std::vector<Func> open;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string t = asciiLower(trim(lines[i]));
        auto starts = [&](const char* word) {
            const std::string w = word;
            if (t.rfind(w, 0) != 0) return false;
            std::size_t k = w.size();
            while (k < t.size() && (t[k] == ' ' || t[k] == '\t')) ++k;
            return k < t.size() && t[k] == '(';
        };
        if (starts("function") || starts("macro")) {
            const std::string raw = trim(lines[i]);
            const std::size_t p = raw.find('(');
            std::size_t b = p + 1;
            while (b < raw.size() && (raw[b] == ' ' || raw[b] == '\t')) ++b;
            std::size_t e = b;
            while (e < raw.size() && raw[e] != ' ' && raw[e] != '\t' && raw[e] != ')') ++e;
            Func f;
            f.name = raw.substr(b, e - b);
            if (f.name.empty()) f.name = "(unnamed)";
            f.first = static_cast<int>(i) + 1;
            open.push_back(f);
        } else if ((starts("endfunction") || starts("endmacro")) && !open.empty()) {
            Func f = open.back();
            open.pop_back();
            f.last = static_cast<int>(i) + 1;
            for (int l = f.first; l <= f.last; ++l)
                if (codeLine[static_cast<std::size_t>(l - 1)]) ++f.code;
            out.push_back(f);
        }
    }
    std::sort(out.begin(), out.end(), [](const Func& a, const Func& b) { return a.first < b.first; });
    return out;
}

FileInfo scanFile(const std::string& path, const std::string& text) {
    FileInfo fi;
    fi.path = path;
    fi.area = areaOf(path);
    // physical lines: every line break, plus a last line without one
    std::vector<std::size_t> lineStarts;  // offsets of line breaks
    for (std::size_t k = 0; k < text.size(); ++k)
        if (text[k] == '\n') lineStarts.push_back(k);
    fi.lines = static_cast<int>(lineStarts.size()) + (!text.empty() && text.back() != '\n' ? 1 : 0);
    if (isCMake(path)) {
        std::vector<std::string> lines;
        std::size_t s = 0;
        for (std::size_t k = 0; k <= text.size(); ++k) {
            if (k == text.size() || text[k] == '\n') {
                if (k < text.size() || s < text.size()) lines.push_back(text.substr(s, k - s));
                s = k + 1;
            }
        }
        std::vector<bool> code(lines.size(), false);
        for (std::size_t k = 0; k < lines.size(); ++k) {
            const std::string t = trim(lines[k]);
            code[k] = !t.empty() && t[0] != '#';
            if (code[k]) ++fi.code;
        }
        fi.funcs = cmakeFunctions(lines, code);
    } else {
        std::vector<bool> code;
        const std::string clean = cleanCpp(text, code);
        for (int l = 0; l < fi.lines && static_cast<std::size_t>(l) < code.size(); ++l)
            if (code[static_cast<std::size_t>(l)]) ++fi.code;
        fi.funcs = cppFunctions(clean, code, lineStarts);
    }
    // the same name twice in one file: the later ones get #2, #3 in order of appearance
    std::map<std::string, int> seen;
    for (auto& f : fi.funcs) {
        const int k = ++seen[f.name];
        if (k > 1) f.name += "#" + std::to_string(k);
    }
    return fi;
}

// ---- previous report (tab-separated copy) ----

std::vector<std::string> tabs(const std::string& line) {
    std::vector<std::string> out;
    std::size_t s = 0;
    for (std::size_t k = 0; k <= line.size(); ++k) {
        if (k == line.size() || line[k] == '\t') {
            out.push_back(line.substr(s, k - s));
            s = k + 1;
        }
    }
    return out;
}

bool toLong(const std::string& s, long* v) {
    if (s.empty()) return false;
    long r = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        r = r * 10 + (c - '0');
    }
    *v = r;
    return true;
}

Previous readPrevious(const fs::path& file) {
    Previous p;
    std::error_code ec;
    if (!fs::exists(file, ec)) return p;
    const auto text = readText(file);
    if (!text) {
        p.note = "the last report could not be read";
        return p;
    }
    std::istringstream in(*text);
    std::string line;
    bool header = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto f = tabs(line);
        long a = 0, b = 0, c = 0, d = 0;
        if (!header) {
            if (f.size() != 3 || f[0] != "size-report" || f[1] != "1") {
                p.note = "the last report is not a size-report copy (first line)";
                return p;
            }
            p.commit = f[2];
            header = true;
        } else if (f[0] == "total" && f.size() == 6 && toLong(f[2], &a) && toLong(f[3], &b) && toLong(f[4], &c) && toLong(f[5], &d)) {
            p.totals[f[1]] = Totals{a, b, c, d};
        } else if (f[0] == "file" && f.size() == 4 && toLong(f[2], &a) && toLong(f[3], &b)) {
            p.files.push_back(Item{f[1], "", static_cast<int>(a), static_cast<int>(b)});
        } else if (f[0] == "function" && f.size() == 5 && toLong(f[3], &a) && toLong(f[4], &b)) {
            p.functions.push_back(Item{f[1], f[2], static_cast<int>(a), static_cast<int>(b)});
        } else {
            p.note = "the last report has a line that is not understood";
            p.totals.clear();
            p.files.clear();
            p.functions.clear();
            return p;
        }
    }
    if (!header) {
        p.note = "the last report is empty";
        return p;
    }
    p.found = true;
    return p;
}

// ---- report ----

std::string signedText(long d) { return d > 0 ? "+" + std::to_string(d) : std::to_string(d); }

std::string itemKey(const Item& it) { return it.path + "\t" + it.name; }

std::string itemLabel(const Item& it) { return it.name.empty() ? "`" + it.path + "`" : "`" + it.path + "` `" + it.name + "`"; }

void changeLines(std::ostringstream& o, const char* what, const std::vector<Item>& before, const std::vector<Item>& now) {
    std::map<std::string, const Item*> b, a;
    for (const auto& it : before) b[itemKey(it)] = &it;
    for (const auto& it : now) a[itemKey(it)] = &it;
    std::vector<std::string> lines;
    for (const auto& it : now) {
        const auto found = b.find(itemKey(it));
        if (found == b.end()) {
            lines.push_back("- entered: " + itemLabel(it) + " (" + std::to_string(it.lines) + " lines)");
        } else if (found->second->lines != it.lines) {
            lines.push_back("- changed: " + itemLabel(it) + " " + std::to_string(found->second->lines) + " -> " +
                            std::to_string(it.lines) + " (" + signedText(it.lines - found->second->lines) + ")");
        }
    }
    for (const auto& it : before)
        if (!a.count(itemKey(it))) lines.push_back("- left: " + itemLabel(it) + " (" + std::to_string(it.lines) + " lines)");
    o << "\n" << what << ":\n\n";
    if (lines.empty()) o << "- no change\n";
    for (const auto& l : lines) o << l << "\n";
}

int run(const Context& ctx) {
    static const std::set<std::string> kWithValue = {"--out", "--previous", "--commit", "--pinned"};
    for (std::size_t k = 0; k < ctx.args.size(); ++k) {
        const std::string& a = ctx.args[k];
        if (kWithValue.count(a)) {
            if (k + 1 >= ctx.args.size()) {
                std::cout << "size-report: " << a << " needs a value\n";
                return kExitError;
            }
            ++k;
        } else if (a != "--write") {
            std::cout << "size-report: unknown option " << a << "\n";
            return kExitError;
        }
    }
    const bool write = std::find(ctx.args.begin(), ctx.args.end(), "--write") != ctx.args.end();
    std::string commit = optionValue(ctx, "--commit");
    if (commit.empty()) commit = "unknown";
    for (char c : commit)
        if (c == '\t' || c == '\n' || c == '\r') {
            std::cout << "size-report: --commit takes one word\n";
            return kExitError;
        }
    const std::string outOpt = optionValue(ctx, "--out");
    const fs::path out = outOpt.empty() ? ctx.root / "build" / "reports" / "size-report.md" : pathFromUtf8(outOpt);
    const std::string prevOpt = optionValue(ctx, "--previous");
    const fs::path prevFile =
        prevOpt.empty() ? ctx.root / "tools" / "repo_check" / "data" / "size-report.tsv" : pathFromUtf8(prevOpt);

    // pinned paths
    std::set<std::string> pinned;
    std::string pinnedNote;
    if (const std::string pf = optionValue(ctx, "--pinned"); !pf.empty()) {
        const auto text = readText(pathFromUtf8(pf));
        if (!text) {
            std::cout << "size-report: cannot read the --pinned file\n";
            return kExitError;
        }
        for (const auto& l : splitLines(*text))
            if (!trim(l).empty()) pinned.insert(trim(l));
        pinnedNote = "pinned: the paths of the --pinned list";
    } else {
        const auto top = mgledger::runGit(ctx.root, {"rev-parse", "--show-toplevel"});
        if (top.rc == 0) {
            std::string s = top.out;
            while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
            for (const auto& r : mgledger::registrationPaths(pathFromUtf8(s), "HEAD")) pinned.insert(r);
            pinnedNote = "pinned: the registration paths (mg_ledger registration-paths: the fixed list, the tracked "
                         "*frozen.json files and every path they name)";
        } else {
            pinnedNote = "pinned: not read (not a git checkout); no file is marked";
        }
    }

    // files
    std::vector<FileInfo> files;
    std::vector<std::pair<std::string, std::string>> excluded, skipped;
    long holdoutNamed = 0;
    for (const auto& path : listFiles(ctx.root, ctx.files)) {
        if (areaOf(path).empty() || !(isCpp(path) || isCMake(path))) continue;
        if (namesHoldout(path)) {
            ++holdoutNamed;
            continue;
        }
        if (const std::string rule = exclusionRule(path); !rule.empty()) {
            excluded.emplace_back(path, rule);
            continue;
        }
        const auto text = readText(ctx.root / pathFromUtf8(path));
        if (!text) {
            skipped.emplace_back(path, "cannot be read");
            continue;
        }
        if (text->find('\0') != std::string::npos) {
            skipped.emplace_back(path, "holds a NUL byte (not text)");
            continue;
        }
        files.push_back(scanFile(path, *text));
    }

    std::map<std::string, Totals> totals;
    for (const char* a : kAreas) totals[a] = Totals{};
    std::vector<Item> fileItems, funcItems;
    for (const auto& f : files) {
        auto& t = totals[f.area];
        ++t.files;
        t.lines += f.lines;
        t.code += f.code;
        t.functions += static_cast<long>(f.funcs.size());
        fileItems.push_back(Item{f.path, "", f.lines, f.code});
        for (const auto& fn : f.funcs) funcItems.push_back(Item{f.path, fn.name, fn.last - fn.first + 1, fn.code});
    }
    auto order = [](const Item& a, const Item& b) {
        if (a.lines != b.lines) return a.lines > b.lines;
        if (a.path != b.path) return a.path < b.path;
        return a.name < b.name;
    };
    std::sort(fileItems.begin(), fileItems.end(), order);
    std::sort(funcItems.begin(), funcItems.end(), order);
    if (fileItems.size() > kListed) fileItems.resize(kListed);
    if (funcItems.size() > kListed) funcItems.resize(kListed);
    Totals all;
    for (const char* a : kAreas) {
        all.files += totals[a].files;
        all.lines += totals[a].lines;
        all.code += totals[a].code;
        all.functions += totals[a].functions;
    }

    const Previous prev = readPrevious(prevFile);

    std::ostringstream o;
    o << "# Size report\n\n";
    o << "commit: " << commit << "\n\n";
    o << "The longest C++ and CMake files and functions, listed as refactor candidates (MG-1167). The lists only "
         "inform splits; nothing here is a target.\n\n";
    o << "## Totals\n\n| area | files | lines | code lines | functions |\n|---|---|---|---|---|\n";
    for (const char* a : kAreas)
        o << "| " << a << " | " << totals[a].files << " | " << totals[a].lines << " | " << totals[a].code << " | "
          << totals[a].functions << " |\n";
    o << "| all | " << all.files << " | " << all.lines << " | " << all.code << " | " << all.functions << " |\n";
    o << "\n## Longest files\n\n| rank | path | lines | code lines | pinned |\n|---|---|---|---|---|\n";
    for (std::size_t k = 0; k < fileItems.size(); ++k)
        o << "| " << k + 1 << " | `" << fileItems[k].path << "` | " << fileItems[k].lines << " | " << fileItems[k].code
          << " | " << (pinned.count(fileItems[k].path) ? "pinned" : "") << " |\n";
    o << "\n## Longest functions\n\n| rank | path | function | lines | code lines | pinned |\n|---|---|---|---|---|---|\n";
    for (std::size_t k = 0; k < funcItems.size(); ++k)
        o << "| " << k + 1 << " | `" << funcItems[k].path << "` | `" << funcItems[k].name << "` | " << funcItems[k].lines
          << " | " << funcItems[k].code << " | " << (pinned.count(funcItems[k].path) ? "pinned" : "") << " |\n";
    o << "\n## Change since the last report\n\n";
    if (!prev.found) {
        o << "first report\n";
        if (!prev.note.empty()) o << "\nNote: " << prev.note << ".\n";
    } else {
        o << "last report: commit " << prev.commit << "\n\n| area | files | lines | code lines | functions |\n|---|---|---|---|---|\n";
        for (const char* a : kAreas) {
            const auto found = prev.totals.find(a);
            const Totals before = found == prev.totals.end() ? Totals{} : found->second;
            o << "| " << a << " | " << signedText(totals[a].files - before.files) << " | "
              << signedText(totals[a].lines - before.lines) << " | " << signedText(totals[a].code - before.code) << " | "
              << signedText(totals[a].functions - before.functions) << " |\n";
        }
        changeLines(o, "Listed files", prev.files, fileItems);
        changeLines(o, "Listed functions", prev.functions, funcItems);
    }
    o << "\n## Excluded paths\n\n";
    if (excluded.empty() && holdoutNamed == 0) o << "none\n";
    if (!excluded.empty()) {
        o << "| path | rule |\n|---|---|\n";
        for (const auto& [p, r] : excluded) o << "| `" << p << "` | " << r << " |\n";
    }
    if (holdoutNamed > 0)
        o << (excluded.empty() ? "" : "\n") << holdoutNamed
          << " paths that name the holdout are left out; they are never opened or listed.\n";
    o << "\n## Skipped files\n\n";
    if (skipped.empty()) o << "none\n";
    for (const auto& [p, r] : skipped) o << "- `" << p << "`: " << r << "\n";
    o << "\n## How it counts\n\n";
    o << "- Files: the tracked C++ files (.cpp .cc .cxx .h .hpp .hh .hxx .ipp .inl) and CMake files (.cmake, "
         "CMakeLists.txt) of src/ and include/ (product), tools/ (tooling), tests/ (tests), cmake/ and every "
         "CMakeLists.txt (build).\n";
    o << "- Lines: physical lines rank the lists; code lines are the lines that are not blank and not only a comment.\n";
    o << "- Functions: from the line of the name to the closing brace (C++) or to endfunction()/endmacro() (CMake), "
         "both included; ties are ordered by path, then name; a name seen twice in a file gets #2, #3.\n";
    o << "- " << pinnedNote << ".\n";
    o << "- What the plain scanner does not see: functions made by macros; braces inside #if branches that differ; "
         "unusual formatting. Lambdas and macro bodies count in the enclosing function; a lambda outside any function "
         "is not a function here.\n";

    const std::string report = o.str();
    if (!writeText(out, report)) {
        std::cout << "size-report: cannot write " << utf8(out) << "\n";
        return kExitError;
    }
    if (write) {
        std::ostringstream t;
        t << "size-report\t1\t" << commit << "\n";
        for (const char* a : kAreas)
            t << "total\t" << a << "\t" << totals[a].files << "\t" << totals[a].lines << "\t" << totals[a].code << "\t"
              << totals[a].functions << "\n";
        for (const auto& it : fileItems) t << "file\t" << it.path << "\t" << it.lines << "\t" << it.code << "\n";
        for (const auto& it : funcItems)
            t << "function\t" << it.path << "\t" << it.name << "\t" << it.lines << "\t" << it.code << "\n";
        if (!writeText(prevFile, t.str())) {
            std::cout << "size-report: cannot write the last report " << utf8(prevFile) << "\n";
            return kExitError;
        }
    }
    std::cout << "size-report: written " << utf8(out) << " (" << all.files << " files, " << all.functions
              << " functions)" << (write ? "; last report refreshed" : "") << "\n";
    return kExitOk;
}

// ---- self-test on planted roots (FR-008; each report is compared byte for byte) ----

std::string functionOf(const std::string& name, int lines) {  // exactly `lines` lines, name line to closing brace
    std::string s = "int " + name + "() {\n";
    for (int k = 0; k < lines - 2; ++k) s += "    x();\n";
    return s + "}\n";
}

Outcome runOn(const TempTree& t, std::vector<std::string> args) {
    Context k;
    k.root = t.root();
    k.args = std::move(args);
    return runCaptured(&run, k);
}

std::string reportOf(const TempTree& t) {
    const auto text = readText(t.root() / "out" / "size-report.md");
    return text ? *text : std::string();
}

std::vector<std::string> base(const TempTree& t) {
    t.write("pinned.txt", "src/pinned.cpp\n");
    return {"--out", utf8(t.root() / "out" / "size-report.md"), "--previous", utf8(t.root() / "last.tsv"), "--pinned",
            utf8(t.root() / "pinned.txt"), "--commit", "0000000"};
}

const char* const kTail =
    "\n## How it counts\n\n"
    "- Files: the tracked C++ files (.cpp .cc .cxx .h .hpp .hh .hxx .ipp .inl) and CMake files (.cmake, CMakeLists.txt) "
    "of src/ and include/ (product), tools/ (tooling), tests/ (tests), cmake/ and every CMakeLists.txt (build).\n"
    "- Lines: physical lines rank the lists; code lines are the lines that are not blank and not only a comment.\n"
    "- Functions: from the line of the name to the closing brace (C++) or to endfunction()/endmacro() (CMake), both "
    "included; ties are ordered by path, then name; a name seen twice in a file gets #2, #3.\n"
    "- pinned: the paths of the --pinned list.\n"
    "- What the plain scanner does not see: functions made by macros; braces inside #if branches that differ; unusual "
    "formatting. Lambdas and macro bodies count in the enclosing function; a lambda outside any function is not a "
    "function here.\n";

const char* const kHead =
    "# Size report\n\ncommit: 0000000\n\n"
    "The longest C++ and CMake files and functions, listed as refactor candidates (MG-1167). The lists only inform "
    "splits; nothing here is a target.\n\n";

bool noQuotaWords(const std::string& report) {
    const std::string low = asciiLower(report);
    for (const char* w : {"quota", "limit", "threshold", "too long", "exceeds", "maximum"})
        if (low.find(w) != std::string::npos) return false;
    return true;
}

void expectReport(Cases& c, const std::string& name, const std::string& got, const std::string& want) {
    std::string why;
    if (got != want) {
        std::size_t k = 0;
        while (k < got.size() && k < want.size() && got[k] == want[k]) ++k;
        why = "differs at byte " + std::to_string(k) + ": got <<" + got.substr(k > 40 ? k - 40 : 0, 160) + ">> want <<" +
              want.substr(k > 40 ? k - 40 : 0, 160) + ">>";
    }
    c.expect(name, got == want, why);
}

void selfTest(Cases& c, const Context&) {
    {  // SC-001: the planted 81-line function is listed with 81
        TempTree t("size_report_81");
        t.write("src/long.cpp", "// planted\n#include <x>\n" + functionOf("planted", 81) + "\nint small() { return 1; }\n");
        const Outcome o = runOn(t, base(t));
        const std::string want = std::string(kHead) +
            "## Totals\n\n| area | files | lines | code lines | functions |\n|---|---|---|---|---|\n"
            "| product | 1 | 85 | 83 | 2 |\n| tooling | 0 | 0 | 0 | 0 |\n| tests | 0 | 0 | 0 | 0 |\n"
            "| build | 0 | 0 | 0 | 0 |\n| all | 1 | 85 | 83 | 2 |\n"
            "\n## Longest files\n\n| rank | path | lines | code lines | pinned |\n|---|---|---|---|---|\n"
            "| 1 | `src/long.cpp` | 85 | 83 |  |\n"
            "\n## Longest functions\n\n| rank | path | function | lines | code lines | pinned |\n|---|---|---|---|---|---|\n"
            "| 1 | `src/long.cpp` | `planted` | 81 | 81 |  |\n| 2 | `src/long.cpp` | `small` | 1 | 1 |  |\n"
            "\n## Change since the last report\n\nfirst report\n"
            "\n## Excluded paths\n\nnone\n\n## Skipped files\n\nnone\n" + kTail;
        c.expect("planted-81-exit-0", o.exit == kExitOk && o.contains("size-report: written"));
        expectReport(c, "planted-81-report", reportOf(t), want);
    }
    {  // SC-002: per-area totals on a known tree; exclusions, the holdout name and a pinned file
        TempTree t("size_report_totals");
        t.write("src/a.cpp", "namespace n {\n// comment {\nvoid f() {\n    const char* s = \"{\";\n}\n}  // namespace n\n");
        t.write("src/pinned.cpp", "struct S {\n    int g() const { return '}'; }\n};\n");
        t.write("include/b.h", "#pragma once\n#define M(x) { x }\nint h(int a);\n");
        t.write("tools/t.cpp",
                "class C : public B {\npublic:\n    C(int a) : x_(a), y_{1} {\n        auto l = [](int v) { return v; };\n"
                "    }\n    int x_;\n    int y_{0};\n};\nconst char* r = R\"(a { b)\";\nint n = 1'000;\n"
                "int k() {\n    /* { */\n    return 0;\n}\n");
        t.write("tests/u.cpp", "\n\nint main() { return 0; }\n");
        t.write("cmake/m.cmake", "# comment\nfunction(mg_one a)\n  message(x)\nendfunction()\nmacro(mg_two)\nendmacro()\n");
        t.write("src/CMakeLists.txt", "add_library(x a.cpp)\n");
        t.write("tests/fixtures/f.cpp", "int fixture() { return 0; }\n");
        t.write("tests/holdout_check.cpp", "int secret() { return 0; }\n");
        t.write("docs/z.md", "# not counted\n");
        const Outcome o = runOn(t, base(t));
        const std::string want = std::string(kHead) +
            "## Totals\n\n| area | files | lines | code lines | functions |\n|---|---|---|---|---|\n"
            "| product | 3 | 12 | 11 | 2 |\n| tooling | 1 | 14 | 13 | 2 |\n| tests | 1 | 3 | 1 | 1 |\n"
            "| build | 2 | 7 | 6 | 2 |\n| all | 7 | 36 | 31 | 7 |\n"
            "\n## Longest files\n\n| rank | path | lines | code lines | pinned |\n|---|---|---|---|---|\n"
            "| 1 | `tools/t.cpp` | 14 | 13 |  |\n| 2 | `cmake/m.cmake` | 6 | 5 |  |\n| 3 | `src/a.cpp` | 6 | 5 |  |\n"
            "| 4 | `include/b.h` | 3 | 3 |  |\n| 5 | `src/pinned.cpp` | 3 | 3 | pinned |\n| 6 | `tests/u.cpp` | 3 | 1 |  |\n"
            "| 7 | `src/CMakeLists.txt` | 1 | 1 |  |\n"
            "\n## Longest functions\n\n| rank | path | function | lines | code lines | pinned |\n|---|---|---|---|---|---|\n"
            "| 1 | `tools/t.cpp` | `k` | 4 | 3 |  |\n| 2 | `cmake/m.cmake` | `mg_one` | 3 | 3 |  |\n"
            "| 3 | `src/a.cpp` | `f` | 3 | 3 |  |\n| 4 | `tools/t.cpp` | `C` | 3 | 3 |  |\n"
            "| 5 | `cmake/m.cmake` | `mg_two` | 2 | 2 |  |\n| 6 | `src/pinned.cpp` | `g` | 1 | 1 | pinned |\n"
            "| 7 | `tests/u.cpp` | `main` | 1 | 1 |  |\n"
            "\n## Change since the last report\n\nfirst report\n"
            "\n## Excluded paths\n\n| path | rule |\n|---|---|\n| `tests/fixtures/f.cpp` | fixture data (a fixtures/ folder) |\n"
            "\n1 paths that name the holdout are left out; they are never opened or listed.\n"
            "\n## Skipped files\n\nnone\n" + kTail;
        c.expect("known-totals-exit-0", o.exit == kExitOk);
        expectReport(c, "known-totals-report", reportOf(t), want);
    }
    {  // FR-002, FR-012: a "=" in an operator's name or in a template default starts no initializer; every function after it counts
        TempTree t("size_report_equals");
        t.write("src/ops.cpp",
                "struct S {\n    S& operator=(const S& o) {\n        return *this;\n    }\n    int after_assign() { return 1; }\n"
                "    int operator()(int a) const { return a; }\n};\n"
                "S& S::operator+=(const S& o) {\n    a += o.a;\n    return *this;\n}\nint after_plus() { return 2; }\n"
                "bool operator==(const S& a, const S& b) { return true; }\n"
                "template <class T = int>\nT pick(T v) {\n\n    return v;\n}\nint after_template() { return 3; }\n"
                "template <class T = std::vector<int>, int N = 2>\nstruct Box {\n    int inside() { return N; }\n};\n"
                "int table[] = {1, 2};\nauto twice = [](int v) { return 2 * v; };\nint last_one() { return 4; }\n");
        const Outcome o = runOn(t, base(t));
        const std::string got = reportOf(t);
        const std::string want =
            "\n## Longest functions\n\n| rank | path | function | lines | code lines | pinned |\n|---|---|---|---|---|---|\n"
            "| 1 | `src/ops.cpp` | `S::operator+=` | 4 | 4 |  |\n| 2 | `src/ops.cpp` | `pick` | 4 | 3 |  |\n"
            "| 3 | `src/ops.cpp` | `operator=` | 3 | 3 |  |\n| 4 | `src/ops.cpp` | `after_assign` | 1 | 1 |  |\n"
            "| 5 | `src/ops.cpp` | `after_plus` | 1 | 1 |  |\n| 6 | `src/ops.cpp` | `after_template` | 1 | 1 |  |\n"
            "| 7 | `src/ops.cpp` | `inside` | 1 | 1 |  |\n| 8 | `src/ops.cpp` | `last_one` | 1 | 1 |  |\n"
            "| 9 | `src/ops.cpp` | `operator()` | 1 | 1 |  |\n| 10 | `src/ops.cpp` | `operator==` | 1 | 1 |  |\n"
            "\n## Change since the last report\n";
        const std::size_t from = std::min(got.size(), got.find("\n## Longest functions\n")), to = got.find("\nfirst report\n");
        c.expect("equals-exit-0", o.exit == kExitOk && o.contains("(1 files, 10 functions)"));
        expectReport(c, "equals-in-names", got.substr(from, to == std::string::npos ? to : to - from), want);
    }
    {  // FR-001, FR-002, FR-006, FR-009, FR-010: 21 files and 21 functions (20 are listed), a file with a NUL byte, a generated/ and
       // a third_party/ path, no --commit, and a run without --write
        TempTree t("size_report_21");
        std::string files, funcs;
        for (int k = 1; k <= 21; ++k) {  // f21 is the longest with 22 lines, f01 the shortest with 2
            const std::string n = (k < 10 ? "0" : "") + std::to_string(k);
            t.write("src/f" + n + ".cpp", functionOf("fn" + n, k + 1));
        }
        for (int k = 21; k >= 2; --k) {
            const std::string n = (k < 10 ? "0" : "") + std::to_string(k), rank = std::to_string(22 - k), lines = std::to_string(k + 1);
            files += "| " + rank + " | `src/f" + n + ".cpp` | " + lines + " | " + lines + " |  |\n";
            funcs += "| " + rank + " | `src/f" + n + ".cpp` | `fn" + n + "` | " + lines + " | " + lines + " |  |\n";
        }
        t.write("src/nul.cpp", std::string("int a() { return 0; }\n\0\n", 24));
        t.write("src/generated/g.cpp", "int g() { return 0; }\n");
        t.write("tools/third_party/z.cpp", "int z() { return 0; }\n");
        const std::string last = "size-report\t1\tabc1234\n";
        t.write("last.tsv", last);
        t.write("pinned.txt", "");
        const Outcome o = runOn(t, {"--out", utf8(t.root() / "out" / "size-report.md"), "--previous", utf8(t.root() / "last.tsv"), "--pinned",
                                    utf8(t.root() / "pinned.txt")});
        const std::string got = reportOf(t);
        auto has = [&](const std::string& s) { return got.find(s) != std::string::npos; };
        c.expect("twenty-of-21-files", o.exit == kExitOk && o.contains("(21 files, 21 functions)") &&
                                           has("|---|---|---|---|---|\n" + files + "\n## Longest functions\n"));
        c.expect("twenty-of-21-functions", has("|---|---|---|---|---|---|\n" + funcs + "\n## Change since the last report\n"));
        c.expect("nul-file-skipped", has("\n## Skipped files\n\n- `src/nul.cpp`: holds a NUL byte (not text)\n\n## How it counts\n"));
        c.expect("generated-and-third-party-excluded",
                 has("\n## Excluded paths\n\n| path | rule |\n|---|---|\n| `src/generated/g.cpp` | generated (a generated/ folder) |\n"
                     "| `tools/third_party/z.cpp` | third-party code |\n\n## Skipped files\n"));
        c.expect("no-commit-unknown", has("# Size report\n\ncommit: unknown\n\n"));
        const auto kept = readText(t.root() / "last.tsv");
        c.expect("no-write-keeps-last", has("last report: commit abc1234\n") && kept && *kept == last);
    }
    {  // US2: a function shrank by 20 lines since the last report; a file entered and one left
        TempTree t("size_report_change");
        t.write("src/s.cpp", functionOf("shrunk", 30));
        t.write("last.tsv", "size-report\t1\tabc1234\ntotal\tproduct\t1\t50\t50\t1\ntotal\ttooling\t0\t0\t0\t0\n"
                            "total\ttests\t0\t0\t0\t0\ntotal\tbuild\t0\t0\t0\t0\nfile\tsrc/old.cpp\t50\t50\n"
                            "function\tsrc/s.cpp\tshrunk\t50\t50\n");
        const Outcome o = runOn(t, base(t));
        const std::string want = std::string(kHead) +
            "## Totals\n\n| area | files | lines | code lines | functions |\n|---|---|---|---|---|\n"
            "| product | 1 | 30 | 30 | 1 |\n| tooling | 0 | 0 | 0 | 0 |\n| tests | 0 | 0 | 0 | 0 |\n"
            "| build | 0 | 0 | 0 | 0 |\n| all | 1 | 30 | 30 | 1 |\n"
            "\n## Longest files\n\n| rank | path | lines | code lines | pinned |\n|---|---|---|---|---|\n"
            "| 1 | `src/s.cpp` | 30 | 30 |  |\n"
            "\n## Longest functions\n\n| rank | path | function | lines | code lines | pinned |\n|---|---|---|---|---|---|\n"
            "| 1 | `src/s.cpp` | `shrunk` | 30 | 30 |  |\n"
            "\n## Change since the last report\n\nlast report: commit abc1234\n\n"
            "| area | files | lines | code lines | functions |\n|---|---|---|---|---|\n"
            "| product | 0 | -20 | -20 | 0 |\n| tooling | 0 | 0 | 0 | 0 |\n| tests | 0 | 0 | 0 | 0 |\n| build | 0 | 0 | 0 | 0 |\n"
            "\nListed files:\n\n- entered: `src/s.cpp` (30 lines)\n- left: `src/old.cpp` (50 lines)\n"
            "\nListed functions:\n\n- changed: `src/s.cpp` `shrunk` 50 -> 30 (-20)\n"
            "\n## Excluded paths\n\nnone\n\n## Skipped files\n\nnone\n" + kTail;
        c.expect("change-exit-0", o.exit == kExitOk);
        expectReport(c, "change-report", reportOf(t), want);
        // --write refreshes the last report, which the next run reads back without a change
        auto args = base(t);
        args.push_back("--write");
        const Outcome w = runOn(t, args);
        const auto copy = readText(t.root() / "last.tsv");
        c.expect("write-refreshes-last", w.exit == kExitOk && w.contains("last report refreshed") && copy &&
                                             *copy == "size-report\t1\t0000000\ntotal\tproduct\t1\t30\t30\t1\n"
                                                      "total\ttooling\t0\t0\t0\t0\ntotal\ttests\t0\t0\t0\t0\n"
                                                      "total\tbuild\t0\t0\t0\t0\nfile\tsrc/s.cpp\t30\t30\n"
                                                      "function\tsrc/s.cpp\tshrunk\t30\t30\n");
        runOn(t, base(t));
        const std::string again = reportOf(t);
        c.expect("reread-no-change", again.find("- no change\n\nListed functions:\n\n- no change\n") != std::string::npos);
        // an unreadable last report gives "first report" with a note
        t.write("last.tsv", "not a report\n");
        runOn(t, base(t));
        c.expect("bad-last-first-report", reportOf(t).find("first report\n\nNote: the last report is not a size-report "
                                                           "copy (first line).\n") != std::string::npos);
    }
    {  // SC-004: a 10,000-line function passes; FR-005 no quota words; SC-003 same bytes on two runs
        TempTree t("size_report_10000");
        t.write("src/huge.cpp", functionOf("huge", 10000));
        const Outcome a = runOn(t, base(t));
        const std::string first = reportOf(t);
        const Outcome b = runOn(t, base(t));
        c.expect("ten-thousand-passes", a.exit == kExitOk && b.exit == kExitOk &&
                                            first.find("| 1 | `src/huge.cpp` | `huge` | 10000 | 10000 |  |\n") != std::string::npos);
        c.expect("same-bytes-twice", !first.empty() && first == reportOf(t));
        c.expect("no-quota-words", noQuotaWords(first) && noQuotaWords(std::string(kHead) + kTail));
    }
    {  // FR-004: a bad option and an output that cannot be written give 2, never 1
        TempTree t("size_report_exit");
        t.write("src/a.cpp", "int a() { return 0; }\n");
        auto bad = base(t);
        bad.push_back("--max");
        c.expect("bad-option-2", runOn(t, bad).exit == kExitError);
        t.write("blocker", "a file where a folder is needed\n");
        const Outcome o = runOn(t, {"--out", utf8(t.root() / "blocker" / "r.md"), "--pinned", utf8(t.root() / "pinned.txt")});
        c.expect("unwritable-2", o.exit == kExitError && o.contains("cannot write"));
    }
}

}  // namespace

MG_REPO_CHECK(size_report, "size-report",
              "MG-1167: the longest C++ and CMake files and functions per area, no quota; never fails on size", run,
              selfTest);

}  // namespace mg::repo_check
