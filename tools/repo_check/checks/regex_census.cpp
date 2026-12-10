// regex-census (CTest governance.r8_regex_census, MG-1006, Round 8 R8F05-AC04): every regular expression pattern in
// tracked C/C++ and CMake files, with file, line, engine, pattern (or <dynamic>), pattern digest, worst-case risk class
// and a purpose from the reviewed purpose table.
//   mg_repo_check regex-census [--files LIST] --purposes TSV --out DIR [--reviewed-files A,B,...]
// MG-1032: with --reviewed-files every pattern in a named file must have a purpose row (defect `regex-census:
// unreviewed pattern in <file>:<line> digest <digest>`); a named file that does not exist is a defect too.
// One row per pattern construction: a std::regex/std::wregex object or temporary (also through `using std::regex`), a
// CMake MATCHES, string(REGEX MATCH|MATCHALL|REPLACE) or list(FILTER ... REGEX). regex_match/regex_search/
// regex_replace calls are counted per file in the summary. Risk: back-reference, an unbounded quantifier on a group
// holding one, or two unbounded quantified atoms in a row -> high; any unbounded quantifier -> medium; else low; a
// non-literal pattern -> unknown. Purposes come only from the table (file, digest, purpose, reviewer); a pattern
// without one is `unclassified` and needs review; a table row matching no pattern is stale (exit 1). The census is a
// review list: it proposes no change and sets no count target. Long-input timings come after the paid window.
// Starts no process.
#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/hash.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

enum class Mask : char { Code, Comment, String };

bool identChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}
bool space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f'; }
bool digit(char c) { return c >= '0' && c <= '9'; }

std::string escapeCell(std::string_view s) {
    std::string o;
    for (char ch : s) {
        if (ch == '\\') o += "\\\\";
        else if (ch == '\t') o += "\\t";
        else if (ch == '\n') o += "\\n";
        else if (ch == '\r') o += "\\r";
        else o += ch;
    }
    return o;
}

int lineAt(const std::string& text, std::size_t pos) {
    return 1 + static_cast<int>(std::count(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(std::min(pos, text.size())), '\n'));
}

std::size_t skipSpace(const std::string& t, const std::vector<Mask>& m, std::size_t i) {
    while (i < t.size() && (m[i] == Mask::Comment || space(t[i]))) ++i;
    return i;
}

// ---- C++ ----

// Marks comments and literals of a C++ text (raw strings included).
std::vector<Mask> cppMask(const std::string& t) {
    std::vector<Mask> m(t.size(), Mask::Code);
    std::size_t i = 0;
    while (i < t.size()) {
        const char c = t[i];
        if (c == '/' && i + 1 < t.size() && t[i + 1] == '/') {
            while (i < t.size() && t[i] != '\n') m[i++] = Mask::Comment;
        } else if (c == '/' && i + 1 < t.size() && t[i + 1] == '*') {
            const auto e = t.find("*/", i + 2);
            const std::size_t end = e == std::string::npos ? t.size() : e + 2;
            while (i < end) m[i++] = Mask::Comment;
        } else if (c == '"' && i > 0 && t[i - 1] == 'R' &&
                   (i < 2 || !identChar(t[i - 2]) || t[i - 2] == '8' || t[i - 2] == 'u' || t[i - 2] == 'U' ||
                    t[i - 2] == 'L')) {
            const auto open = t.find('(', i + 1);
            if (open == std::string::npos) {
                ++i;
                continue;
            }
            const std::string close = ")" + t.substr(i + 1, open - i - 1) + "\"";
            const auto e = t.find(close, open);
            const std::size_t end = e == std::string::npos ? t.size() : e + close.size();
            while (i < end) m[i++] = Mask::String;
        } else if (c == '"' || (c == '\'' && !(i > 0 && digit(t[i - 1])))) {
            m[i++] = Mask::String;
            while (i < t.size() && t[i] != c && t[i] != '\n') {
                if (t[i] == '\\' && i + 1 < t.size()) m[i++] = Mask::String;
                m[i++] = Mask::String;
            }
            if (i < t.size() && t[i] == c) m[i++] = Mask::String;
        } else {
            ++i;
        }
    }
    return m;
}

// Decodes one C++ string literal starting at i (prefix allowed); returns the end position, or npos when none.
std::size_t cppLiteral(const std::string& t, std::size_t i, std::string* value) {
    std::size_t p = i;
    while (p < t.size() && identChar(t[p])) ++p;
    const std::string prefix = t.substr(i, p - i);
    static const std::set<std::string> ok = {"", "u8", "u", "U", "L", "R", "u8R", "uR", "UR", "LR"};
    if (!ok.count(prefix) || p >= t.size() || t[p] != '"') return std::string::npos;
    if (!prefix.empty() && prefix.back() == 'R') {
        const auto open = t.find('(', p + 1);
        if (open == std::string::npos) return std::string::npos;
        const std::string close = ")" + t.substr(p + 1, open - p - 1) + "\"";
        const auto e = t.find(close, open);
        if (e == std::string::npos) return std::string::npos;
        *value += t.substr(open + 1, e - open - 1);
        return e + close.size();
    }
    std::size_t k = p + 1;
    while (k < t.size() && t[k] != '"') {
        if (t[k] == '\\' && k + 1 < t.size()) {
            const char n = t[++k];
            *value += n == 'n' ? '\n' : n == 't' ? '\t' : n == 'r' ? '\r' : n;
        } else {
            *value += t[k];
        }
        ++k;
    }
    return k < t.size() ? k + 1 : std::string::npos;
}

struct Pattern {
    std::string file;
    int line = 0;
    std::string engine;
    bool dynamic = false;
    std::string text;  // decoded literal, or the argument source when dynamic
};

// First argument of a call whose '(' or '{' is at open: the literal value when it is only adjacent string literals.
// Returns false when the argument list is empty or looks like a parameter declaration (a function, not a pattern).
bool cppFirstArgument(const std::string& t, const std::vector<Mask>& m, std::size_t open, Pattern* p) {
    const char closeCh = t[open] == '(' ? ')' : '}';
    int depth = 0;
    std::size_t end = open + 1;
    for (; end < t.size(); ++end) {
        if (m[end] != Mask::Code) continue;
        const char c = t[end];
        if (c == '(' || c == '{' || c == '[') ++depth;
        else if ((c == ')' || c == '}' || c == ']') && depth > 0) --depth;
        else if (depth == 0 && (c == closeCh || c == ',')) break;
    }
    std::string raw;
    for (std::size_t k = open + 1; k < end && k < t.size(); ++k)
        if (m[k] != Mask::Comment) raw += t[k];
    const std::string arg = trim(raw);
    if (arg.empty()) return false;
    std::string value;
    std::size_t k = skipSpace(t, m, open + 1);
    bool literal = k < end;
    while (k < end) {
        const auto next = cppLiteral(t, k, &value);
        if (next == std::string::npos || next > end) {
            literal = false;
            break;
        }
        k = skipSpace(t, m, next);
    }
    if (literal) {
        p->text = value;
        return true;
    }
    // A parameter declaration such as `const std::string& s` or `std::string s`: not a pattern.
    if (arg.rfind("const ", 0) == 0) return false;
    std::size_t q = 0;
    while (q < arg.size() && (identChar(arg[q]) || arg[q] == ':' || arg[q] == '<' || arg[q] == '>')) ++q;
    std::size_t r = q;
    while (r < arg.size() && (space(arg[r]) || arg[r] == '&' || arg[r] == '*')) ++r;
    std::size_t s = r;
    while (s < arg.size() && identChar(arg[s])) ++s;
    if (q > 0 && r > q && s > r && s == arg.size()) return false;
    std::string collapsed;
    for (char c : arg) {
        if (space(c)) {
            if (!collapsed.empty() && collapsed.back() != ' ') collapsed += ' ';
        } else {
            collapsed += c;
        }
    }
    p->dynamic = true;
    p->text = collapsed;
    return true;
}

void scanCpp(const std::string& rel, const std::string& t, std::vector<Pattern>* out, std::map<std::string, int>* calls) {
    const auto m = cppMask(t);
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (m[i] != Mask::Code || !identChar(t[i]) || (i > 0 && identChar(t[i - 1]))) continue;
        std::size_t e = i;
        while (e < t.size() && identChar(t[e])) ++e;
        const std::string word = t.substr(i, e - i);
        if (word == "regex_match" || word == "regex_search" || word == "regex_replace") {
            ++(*calls)[word.substr(6)];
            i = e - 1;
            continue;
        }
        if (word != "regex" && word != "wregex") {
            i = e - 1;
            continue;
        }
        // Qualified by anything other than std:: (a member, another namespace) is not the standard type.
        if (i >= 2 && t[i - 1] == ':' && t[i - 2] == ':') {
            const std::size_t q = i - 2;
            if (q < 3 || t.compare(q - 3, 3, "std") != 0 || (q > 3 && identChar(t[q - 4]))) {
                i = e - 1;
                continue;
            }
        }
        const std::size_t k = skipSpace(t, m, e);
        std::size_t open = std::string::npos;
        if (k < t.size() && (t[k] == '(' || t[k] == '{')) {
            open = k;  // temporary
        } else if (k < t.size() && identChar(t[k]) && !digit(t[k])) {
            std::size_t n = k;
            while (n < t.size() && identChar(t[n])) ++n;
            const std::size_t after = skipSpace(t, m, n);
            if (after < t.size() && (t[after] == '(' || t[after] == '{')) open = after;
        }
        if (open != std::string::npos) {
            Pattern p;
            p.file = rel;
            p.line = lineAt(t, i);
            p.engine = "std";
            if (cppFirstArgument(t, m, open, &p)) out->push_back(p);
        }
        i = e - 1;
    }
}

// ---- CMake ----

// Closing text of a bracket opener `[=*[` at i (empty when none); len receives the opener length.
std::string bracketClose(const std::string& t, std::size_t i, std::size_t* len) {
    if (i >= t.size() || t[i] != '[') return {};
    std::size_t j = i + 1;
    while (j < t.size() && t[j] == '=') ++j;
    if (j >= t.size() || t[j] != '[') return {};
    *len = j - i + 1;
    return "]" + std::string(j - i - 1, '=') + "]";
}

std::vector<Mask> cmakeMask(const std::string& t) {
    std::vector<Mask> m(t.size(), Mask::Code);
    std::size_t i = 0;
    while (i < t.size()) {
        std::size_t len = 0;
        if (t[i] == '#') {
            const std::string close = bracketClose(t, i + 1, &len);
            std::size_t end;
            if (!close.empty()) {
                const auto e = t.find(close, i + 1 + len);
                end = e == std::string::npos ? t.size() : e + close.size();
            } else {
                const auto e = t.find('\n', i);
                end = e == std::string::npos ? t.size() : e;
            }
            while (i < end) m[i++] = Mask::Comment;
        } else if (t[i] == '"') {
            m[i++] = Mask::String;
            while (i < t.size() && t[i] != '"') {
                if (t[i] == '\\' && i + 1 < t.size()) m[i++] = Mask::String;
                m[i++] = Mask::String;
            }
            if (i < t.size()) m[i++] = Mask::String;
        } else if (const std::string close = bracketClose(t, i, &len); !close.empty()) {
            const auto e = t.find(close, i + len);
            const std::size_t end = e == std::string::npos ? t.size() : e + close.size();
            while (i < end) m[i++] = Mask::String;
        } else {
            ++i;
        }
    }
    return m;
}

struct CmakeArg {
    std::size_t begin = 0, end = 0;
    std::string value;
    bool dynamic = false;
};

// Reads one CMake argument at or after i (comments skipped); end == begin when none (a parenthesis or end of text).
CmakeArg cmakeArg(const std::string& t, const std::vector<Mask>& m, std::size_t i) {
    i = skipSpace(t, m, i);
    CmakeArg a;
    a.begin = a.end = i;
    if (i >= t.size() || t[i] == ')' || t[i] == '(') return a;
    std::size_t len = 0;
    if (t[i] == '"') {
        std::size_t k = i + 1;
        while (k < t.size() && t[k] != '"') {
            if (t[k] == '\\' && k + 1 < t.size()) {
                const char n = t[++k];
                a.value += n == 'n' ? '\n' : n == 't' ? '\t' : n == 'r' ? '\r' : n;
            } else {
                a.value += t[k];
            }
            ++k;
        }
        a.end = k < t.size() ? k + 1 : k;
    } else if (const std::string close = bracketClose(t, i, &len); !close.empty()) {
        const auto e = t.find(close, i + len);
        a.value = t.substr(i + len, (e == std::string::npos ? t.size() : e) - i - len);
        a.end = e == std::string::npos ? t.size() : e + close.size();
        return a;  // bracket arguments never expand variables
    } else {
        std::size_t k = i;
        while (k < t.size() && !space(t[k]) && t[k] != ')' && t[k] != '(' && t[k] != '#') {
            if (t[k] == '\\' && k + 1 < t.size()) a.value += t[++k];
            else a.value += t[k];
            ++k;
        }
        a.end = k;
    }
    a.dynamic = a.value.find("${") != std::string::npos || a.value.find("$<") != std::string::npos ||
                a.value.find("$ENV{") != std::string::npos;
    return a;
}

void scanCmake(const std::string& rel, const std::string& t, std::vector<Pattern>* out) {
    const auto m = cmakeMask(t);
    auto add = [&](std::size_t at, const CmakeArg& a) {
        if (a.end == a.begin) return;
        Pattern p;
        p.file = rel;
        p.line = lineAt(t, at);
        p.engine = "cmake";
        p.dynamic = a.dynamic;
        p.text = a.dynamic ? trim(t.substr(a.begin, a.end - a.begin)) : a.value;
        out->push_back(p);
    };
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (m[i] != Mask::Code || !identChar(t[i]) || (i > 0 && identChar(t[i - 1]))) continue;
        std::size_t e = i;
        while (e < t.size() && identChar(t[e])) ++e;
        const std::string word = t.substr(i, e - i);
        if (word == "MATCHES") {
            add(i, cmakeArg(t, m, e));
        } else if (const std::string lower = asciiLower(word); lower == "string" || lower == "list") {
            const std::size_t k = skipSpace(t, m, e);
            if (k < t.size() && t[k] == '(') {
                const CmakeArg a1 = cmakeArg(t, m, k + 1);
                if (lower == "string" && a1.value == "REGEX") {
                    const CmakeArg a2 = cmakeArg(t, m, a1.end);
                    if (a2.value == "MATCH" || a2.value == "MATCHALL" || a2.value == "REPLACE")
                        add(i, cmakeArg(t, m, a2.end));
                } else if (lower == "list" && a1.value == "FILTER") {
                    const CmakeArg a2 = cmakeArg(t, m, a1.end);
                    const CmakeArg a3 = cmakeArg(t, m, a2.end);
                    const CmakeArg a4 = cmakeArg(t, m, a3.end);
                    if ((a3.value == "INCLUDE" || a3.value == "EXCLUDE") && a4.value == "REGEX")
                        add(i, cmakeArg(t, m, a4.end));
                }
            }
        }
        i = e - 1;
    }
}

// ---- risk ----

// 0 none, 1 bounded, 2 unbounded quantifier at `at`; len receives its length.
int quantifierAt(const std::string& r, std::size_t at, std::size_t* len) {
    if (at >= r.size()) return 0;
    const char c = r[at];
    if (c == '*' || c == '+') {
        *len = 1;
        return 2;
    }
    if (c == '?') {
        *len = 1;
        return 1;
    }
    if (c == '{') {
        const auto close = r.find('}', at);
        if (close == std::string::npos) return 0;
        const std::string body = r.substr(at + 1, close - at - 1);
        if (body.empty() || !digit(body[0])) return 0;
        for (char b : body)
            if (!digit(b) && b != ',') return 0;
        *len = close - at + 1;
        return body.back() == ',' ? 2 : 1;
    }
    return 0;
}

std::string riskOf(const Pattern& p) {
    if (p.dynamic) return "unknown";
    const std::string& r = p.text;
    std::vector<bool> groupUnbounded{false};  // per open group: holds an unbounded quantifier
    bool any = false, high = false, prevUnbounded = false;
    std::size_t i = 0;
    while (i < r.size()) {
        const char c = r[i];
        bool atom = true, groupHadUnbounded = false;
        if (c == '\\') {
            if (i + 1 < r.size() && r[i + 1] >= '1' && r[i + 1] <= '9') high = true;
            i += 2;
        } else if (c == '[') {
            std::size_t k = i + 1;
            if (k < r.size() && r[k] == '^') ++k;
            if (k < r.size() && r[k] == ']') ++k;
            while (k < r.size() && r[k] != ']') k += r[k] == '\\' ? 2 : 1;
            i = k + 1;
        } else if (c == '(') {
            groupUnbounded.push_back(false);
            i += (i + 2 < r.size() && r[i + 1] == '?') ? 3 : 1;
            atom = false;
            prevUnbounded = false;
        } else if (c == ')') {
            if (groupUnbounded.size() > 1) {
                groupHadUnbounded = groupUnbounded.back();
                groupUnbounded.pop_back();
                if (groupHadUnbounded) groupUnbounded.back() = true;
            }
            ++i;
        } else if (c == '|' || c == '^' || c == '$') {
            atom = false;
            prevUnbounded = false;
            ++i;
        } else {
            ++i;
        }
        if (!atom) continue;
        std::size_t len = 0;
        const int q = quantifierAt(r, i, &len);
        if (q == 0) {
            prevUnbounded = false;
            continue;
        }
        i += len;
        if (i < r.size() && (r[i] == '?' || r[i] == '+')) ++i;  // lazy or possessive marker
        if (q == 2) {
            any = true;
            groupUnbounded.back() = true;
            if (groupHadUnbounded || prevUnbounded) high = true;
            prevUnbounded = true;
        } else {
            prevUnbounded = false;
        }
    }
    return high ? "high" : any ? "medium" : "low";
}

int riskRank(const std::string& r) { return r == "high" ? 0 : r == "medium" ? 1 : r == "low" ? 2 : 3; }

std::string digestOf(const Pattern& p) {
    return mg::sha256Hex(std::string((p.dynamic ? "<dynamic>:" : "")) + p.text).substr(0, 12);
}

bool excludedPath(const std::string& rel) {
    std::size_t start = 0;
    while (true) {
        if (rel.compare(start, 10, "r6-holdout") == 0) return true;
        const auto slash = rel.find('/', start);
        if (slash == std::string::npos) return false;
        start = slash + 1;
    }
}

std::string kindOf(const std::string& rel) {
    const auto slash = rel.rfind('/');
    const std::string name = slash == std::string::npos ? rel : rel.substr(slash + 1);
    if (name == "CMakeLists.txt") return "cmake";
    const std::string ext = asciiLower(pySuffix(rel));
    static const std::set<std::string> cpp = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl"};
    if (cpp.count(ext)) return "cpp";
    if (ext == ".cmake") return "cmake";
    return {};
}

int run(const Context& ctx) {
    const std::string purposesArg = optionValue(ctx, "--purposes");
    const std::string outArg = optionValue(ctx, "--out");
    if (purposesArg.empty() || outArg.empty()) {
        std::cout << "regex-census: --purposes TSV and --out DIR are required\n";
        return kExitError;
    }
    fs::path purposesPath = pathFromUtf8(purposesArg);
    if (purposesPath.is_relative()) purposesPath = ctx.root / purposesPath;
    const auto ptext = readText(purposesPath);
    if (!ptext) {
        std::cout << "regex-census: cannot read the purpose table\n";
        return kExitError;
    }
    struct Purpose {
        std::string purpose, reviewer;
        int line = 0;
        bool used = false;
    };
    std::map<std::pair<std::string, std::string>, Purpose> purposes;
    int ln = 0;
    for (const auto& raw : splitLines(*ptext)) {
        ++ln;
        const std::string tl = trim(raw);
        if (tl.empty() || tl[0] == '#') continue;
        std::vector<std::string> cells;
        std::stringstream ss(raw);
        std::string cell;
        while (std::getline(ss, cell, '\t')) cells.push_back(trim(cell));
        if (cells.size() >= 2 && cells[0] == "file" && cells[1] == "digest") continue;
        if (cells.size() < 4 || cells[2].empty() || cells[3].empty()) {
            std::cout << "regex-census: purpose table line " << ln << " needs file, digest, purpose and reviewer\n";
            return kExitError;
        }
        if (!purposes.emplace(std::make_pair(cells[0], cells[1]), Purpose{cells[2], cells[3], ln, false}).second) {
            std::cout << "regex-census: purpose table line " << ln << " repeats a file and digest\n";
            return kExitError;
        }
    }
    std::vector<Pattern> patterns;
    std::map<std::string, std::map<std::string, int>> callsByFile;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        if (excludedPath(rel)) continue;
        const std::string kind = kindOf(rel);
        if (kind.empty()) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) continue;
        if (kind == "cpp") {
            std::map<std::string, int> calls;
            scanCpp(rel, *text, &patterns, &calls);
            if (!calls.empty()) callsByFile[rel] = calls;
        } else {
            scanCmake(rel, *text, &patterns);
        }
    }
    struct Row {
        Pattern p;
        std::string digest, risk, purpose, review;
    };
    std::vector<Row> rows;
    std::map<std::string, int> byRisk, byEngine;
    int unclassified = 0;
    for (const auto& p : patterns) {
        Row r{p, digestOf(p), riskOf(p), "unclassified", "yes"};
        const auto it = purposes.find({p.file, r.digest});
        if (it != purposes.end()) {
            it->second.used = true;
            r.purpose = it->second.purpose;
            r.review = p.dynamic ? "yes" : "";
        } else {
            ++unclassified;
        }
        ++byRisk[r.risk];
        ++byEngine[p.engine];
        rows.push_back(r);
    }
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        if (riskRank(a.risk) != riskRank(b.risk)) return riskRank(a.risk) < riskRank(b.risk);
        if (a.p.file != b.p.file) return a.p.file < b.p.file;
        if (a.p.line != b.p.line) return a.p.line < b.p.line;
        return a.digest < b.digest;
    });
    Reporter rep;
    std::stringstream reviewedList(optionValue(ctx, "--reviewed-files"));
    for (std::string reviewed; std::getline(reviewedList, reviewed, ',');) {
        const std::string file = trim(reviewed);
        if (file.empty()) continue;
        std::error_code fec;
        if (!fs::is_regular_file(ctx.root / pathFromUtf8(file), fec)) {
            rep.defect(file, 0, "regex-census: reviewed file " + file + " does not exist");
            continue;
        }
        for (const auto& r : rows)
            if (r.p.file == file && r.purpose == "unclassified")
                rep.defect(file, r.p.line, "regex-census: unreviewed pattern in " + file + ":" + std::to_string(r.p.line) + " digest " + r.digest);
    }
    for (const auto& [key, pur] : purposes)
        if (!pur.used)
            rep.defect(utf8(purposesPath.filename()), pur.line,
                       "stale purpose row: no pattern with digest " + key.second + " in " + key.first);
    std::string tsv = "file\tline\tengine\tpattern\tdigest\trisk\tpurpose\tneeds_review\n";
    for (const auto& r : rows)
        tsv += r.p.file + "\t" + std::to_string(r.p.line) + "\t" + r.p.engine + "\t" +
               (r.p.dynamic ? "<dynamic> " + escapeCell(r.p.text) : escapeCell(r.p.text)) + "\t" + r.digest + "\t" +
               r.risk + "\t" + escapeCell(r.purpose) + "\t" + r.review + "\n";
    std::string summary =
        "# mg_repo_check regex-census (MG-1006, R8F05-AC04): a review list ordered by risk; it proposes no change and "
        "sets no count target\n";
    summary += "patterns=" + std::to_string(rows.size()) + "\n";
    for (const char* k : {"high", "medium", "low", "unknown"})
        summary += std::string("risk ") + k + "=" + std::to_string(byRisk[k]) + "\n";
    for (const auto& [k, n] : byEngine) summary += "engine " + k + "=" + std::to_string(n) + "\n";
    summary += "unclassified=" + std::to_string(unclassified) + " (needs review)\n";
    for (const auto& [file, calls] : callsByFile) {
        summary += "calls " + file;
        for (const auto& [k, n] : calls) summary += " " + k + "=" + std::to_string(n);
        summary += "\n";
    }
    summary += "long-input timings: after the paid window\n";
    std::error_code ec;
    const fs::path out = pathFromUtf8(outArg);
    fs::create_directories(out, ec);
    if (!writeText(out / "regex.tsv", tsv) || !writeText(out / "summary.txt", summary)) {
        std::cout << "regex-census: cannot write into the output folder\n";
        return kExitError;
    }
    if (rep.count() == 0)
        std::cout << "regex census: OK patterns=" << rows.size() << "\n";
    else
        std::cout << "regex census: DEFECTS " << rep.count() << "\n";
    return rep.finish();
}

// ---- self-test ----

std::vector<std::string> rowsOf(const std::string& tsv, const std::string& file) {
    std::vector<std::string> out;
    for (const auto& l : splitLines(tsv))
        if (l.rfind(file + "\t", 0) == 0) out.push_back(l);
    return out;
}

std::string cellAt(const std::string& row, int n) {
    std::size_t start = 0;
    for (int i = 0; i < n; ++i) {
        const auto tab = row.find('\t', start);
        if (tab == std::string::npos) return "<absent>";
        start = tab + 1;
    }
    return row.substr(start, row.find('\t', start) == std::string::npos ? std::string::npos : row.find('\t', start) - start);
}

std::string rowAtLine(const std::vector<std::string>& rows, const std::string& line) {
    for (const auto& r : rows)
        if (cellAt(r, 1) == line) return r;
    return {};
}

void selfTest(Cases& c, const Context&) {
    {
        Pattern p;
        auto risk = [&](const std::string& r) {
            p.text = r;
            return riskOf(p);
        };
        c.expect("risk-rules",
                 risk("^[a-z]{1,8}$") == "low" && risk("(a+)+b") == "high" && risk("(a)\\1") == "high" &&
                     risk("^x.*y$") == "medium" && risk(".*.*") == "high" && risk("\\d+\\d*") == "high" &&
                     risk("[a-z]+@[a-z]+") == "medium" && risk("(ab){2,}") == "medium" && risk("(a{1,3})*") == "medium" &&
                     risk("((x+)?)+") == "high" && risk("a*?b") == "medium" && risk("[+*]") == "low" &&
                     risk("(?:\\.\\d+)?") == "medium");
        Pattern d;
        d.dynamic = true;
        c.expect("dynamic-risk-unknown", riskOf(d) == "unknown");
    }
    TempTree t("regex_census");
    t.write("src/a.cpp",
            "#include <regex>\n"
            "// std::regex commented(\"x+\");\n"
            "static const std::regex bounded(\"^[a-z]{1,8}$\");\n"
            "static const std::regex nested(R\"((a+)+b)\");\n"
            "std::regex dyn(prefix + \"x\");\n"
            "bool f(const std::string& s, const std::regex& re) { return std::regex_search(s, re); }\n"
            "std::regex make(const std::string& s);\n"
            "auto j = std::regex(\"ab\" \"c+\", std::regex::icase);\n"
            "const char* text = \"std::regex inString(\\\"z\\\")\";\n"
            "static const std::regex again(\"^[a-z]{1,8}$\");\n"
            "bool g(const std::string& s) { return std::regex_match(s, bounded) || std::regex_match(s, nested); }\n");
    t.write("src/b.cpp", "using std::regex;\nstatic const regex back(R\"((a)\\1)\");\nint other::regex(int);\n");
    t.write("cmake/x.cmake",
            "# if(A MATCHES \"commented\")\n"
            "if(NAME MATCHES \"^gov\\\\.[a-z]+$\")\nendif()\n"
            "string(REGEX REPLACE \"[0-9]+\" \"N\" out \"${in}\")\n"
            "list(FILTER files INCLUDE REGEX \"${PATTERN}\")\n"
            "message(\"MATCHES in a string\")\n"
            "string(REGEX MATCH [=[(x*)*]=] m \"${s}\")\n");
    t.write("out/r6-holdout/h.cpp", "std::regex hidden(\"h\");\n");
    const std::string boundedDigest = mg::sha256Hex(std::string("^[a-z]{1,8}$")).substr(0, 12);
    t.write("purposes.tsv", "file\tdigest\tpurpose\treviewer\nsrc/a.cpp\t" + boundedDigest + "\tname check\teng\n");
    const fs::path out = t.root() / "out" / "regex";  // top-level out is never walked
    auto runWith = [&](const std::string& purposes) {
        Context k;
        k.root = t.root();
        k.args = {"--purposes", purposes, "--out", utf8(out)};
        return runCaptured(&run, k);
    };
    const Outcome r1 = runWith("purposes.tsv");
    const std::string tsv = readText(out / "regex.tsv").value_or("");
    const std::string sum = readText(out / "summary.txt").value_or("");
    const auto a = rowsOf(tsv, "src/a.cpp");
    c.expect("one-row-per-construction", r1.exit == kExitOk && a.size() == 5, tsv);
    c.expect("bounded-low-with-purpose", cellAt(rowAtLine(a, "3"), 5) == "low" &&
                                             cellAt(rowAtLine(a, "3"), 6) == "name check" &&
                                             cellAt(rowAtLine(a, "3"), 7).empty());
    c.expect("repeated-pattern-same-purpose",
             cellAt(rowAtLine(a, "10"), 6) == "name check" && cellAt(rowAtLine(a, "10"), 4) == boundedDigest);
    c.expect("nested-high-unclassified", cellAt(rowAtLine(a, "4"), 5) == "high" &&
                                             cellAt(rowAtLine(a, "4"), 6) == "unclassified" &&
                                             cellAt(rowAtLine(a, "4"), 7) == "yes");
    c.expect("dynamic-unknown", cellAt(rowAtLine(a, "5"), 5) == "unknown" &&
                                    cellAt(rowAtLine(a, "5"), 3).rfind("<dynamic>", 0) == 0);
    c.expect("adjacent-literals-joined",
             cellAt(rowAtLine(a, "8"), 3) == "abc+" && cellAt(rowAtLine(a, "8"), 5) == "medium");
    c.expect("comments-strings-declarations-skipped", rowAtLine(a, "2").empty() && rowAtLine(a, "6").empty() &&
                                                          rowAtLine(a, "7").empty() && rowAtLine(a, "9").empty());
    const auto b = rowsOf(tsv, "src/b.cpp");
    c.expect("using-alias-and-back-reference", b.size() == 1 && cellAt(b[0], 5) == "high", tsv);
    const auto x = rowsOf(tsv, "cmake/x.cmake");
    c.expect("cmake-forms",
             x.size() == 4 && cellAt(rowAtLine(x, "2"), 3) == "^gov\\\\.[a-z]+$" &&
                 cellAt(rowAtLine(x, "4"), 5) == "medium" && cellAt(rowAtLine(x, "5"), 5) == "unknown" &&
                 cellAt(rowAtLine(x, "7"), 5) == "high",
             tsv);
    c.expect("calls-counted-per-file", sum.find("calls src/a.cpp match=2 search=1") != std::string::npos, sum);
    const auto lines = splitLines(tsv);
    c.expect("sorted-by-risk", lines.size() > 1 && cellAt(lines[1], 5) == "high");
    c.expect("holdout-never-scanned", tsv.find("r6-holdout") == std::string::npos);
    std::string lower = tsv + sum;
    for (const auto& l : r1.lines) lower += l;
    for (auto& ch : lower) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    c.expect("no-removal-proposal", lower.find("delet") == std::string::npos && lower.find("remov") == std::string::npos &&
                                        lower.find("quota") == std::string::npos);
    c.expect("timings-after-window", sum.find("long-input timings: after the paid window") != std::string::npos);
    const Outcome r2 = runWith("purposes.tsv");
    c.expect("deterministic", r2.exit == r1.exit && readText(out / "regex.tsv").value_or("") == tsv &&
                                  readText(out / "summary.txt").value_or("") == sum);
    t.write("stale.tsv", "src/a.cpp\t000000000000\told\teng\n");
    const Outcome r3 = runWith("stale.tsv");
    c.expect("stale-purpose-defect", r3.exit == kExitDefects && r3.contains("stale purpose row"));
    t.write("bad.tsv", "src/a.cpp\tabc\n");
    const Outcome r4 = runWith("bad.tsv"), r5 = runWith("missing.tsv");
    c.expect("table-errors-exit-2", r4.exit == kExitError && r5.exit == kExitError);
    // MG-1032: --reviewed-files. src/a.cpp holds unreviewed patterns (lines 4, 5 and 8); src/b.cpp's one pattern gets a row.
    auto runReviewed = [&](const std::string& purposesFile, const std::string& files) {
        Context k;
        k.root = t.root();
        k.args = {"--purposes", purposesFile, "--out", utf8(out), "--reviewed-files", files};
        return runCaptured(&run, k);
    };
    const Outcome r6 = runReviewed("purposes.tsv", "src/a.cpp");
    c.expect("unreviewed-pattern-defect",
             r6.exit == kExitDefects && r6.contains("regex-census: unreviewed pattern in src/a.cpp:4 digest ") &&
                 r6.contains("regex-census: unreviewed pattern in src/a.cpp:8 digest ") && !r6.contains("src/a.cpp:3 "));
    const std::string backDigest = mg::sha256Hex(std::string("(a)\\1")).substr(0, 12);
    t.write("reviewed.tsv", "file\tdigest\tpurpose\treviewer\nsrc/a.cpp\t" + boundedDigest + "\tname check\teng\nsrc/b.cpp\t" +
                                backDigest + "\tback reference\teng\n");
    const Outcome r7 = runReviewed("reviewed.tsv", "src/b.cpp");
    std::string r7text;
    for (const auto& l : r7.lines) r7text += l + "\n";
    c.expect("reviewed-files-pass", r7.exit == kExitOk, r7text);
    const Outcome r8 = runReviewed("purposes.tsv", "src/none.cpp");
    c.expect("reviewed-file-missing", r8.exit == kExitDefects && r8.contains("reviewed file src/none.cpp does not exist"));
}

}  // namespace

MG_REPO_CHECK(regex_census, "regex-census",
              "MG-1006: every C++ and CMake regex pattern with risk class and reviewed purpose (a review list)", run,
              selfTest);

}  // namespace mg::repo_check
