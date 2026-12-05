// qt-forward-decl (CTest governance.qt_forward_decl, governance.qt_forward_decl_negative): no elaborated `class QXxx*`
// inside a namespace. Port of scripts/qt_forward_decl_check.py (MG-848, R6-272) with the same rules and messages.
//   mg_repo_check qt-forward-decl [--root DIR] [--self-test] [--plant DIR]
// An elaborated type specifier such as `class QLabel* status_;` inside `namespace mg::gui { ... }` declares
// `mg::gui::QLabel` when no `::QLabel` has been declared before it. It compiles only when an earlier Qt header happens
// to declare the Qt class, which differs between Qt versions (CI broke on Qt 6.8 while Qt 6.11 accepted it). Write a
// global-scope `class QLabel;` (or include the header) and use the plain `QLabel*` instead.
// Scans C++ sources and headers under src/, include/ and tests/ (comments, string and character literals and
// preprocessor lines ignored). Reports every `class Q[A-Z]\w*` / `struct Q[A-Z]\w*` followed by `*` or `&` whose
// enclosing scopes include a namespace (named or anonymous; `extern "C"` blocks are transparent). Global scope,
// including members of global-scope classes, is allowed. Exit 0 OK ("qt_forward_decl_check: OK"), 1 defects (one
// 'ERROR ...' line each), 2 unreadable input. The self-test runs the checker over tests/fixtures/qt_forward_decl/
// (bad.h.txt must report exactly the lines marked `// EXPECT`, good.h.txt nothing).
#include <iostream>
#include <set>

#include "checks/gov_text.h"

namespace mg::repo_check {
namespace {

const char* const kScanDirs[] = {"src", "include", "tests"};
const std::set<std::string> kExtensions = {".h", ".hpp", ".hh", ".hxx", ".inl", ".cpp", ".cc", ".cxx"};
constexpr const char* kFixtures = "tests/fixtures/qt_forward_decl";

bool pyAlnum(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           static_cast<unsigned char>(c) >= 0x80;
}
bool isWordChar(char c) { return pyAlnum(c) || c == '_'; }
bool isWs(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

// Text with comments, string/char literals and preprocessor lines replaced by spaces (newlines kept).
std::string blankCode(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    const std::size_t n = text.size();
    std::size_t i = 0;
    bool lineStart = true;
    const auto blankRange = [&](std::size_t a, std::size_t b) {
        for (std::size_t k = a; k < b; ++k) out += text[k] == '\n' ? '\n' : ' ';
    };
    while (i < n) {
        const char c = text[i];
        if (lineStart && (c == ' ' || c == '\t')) {
            out += c;
            ++i;
            continue;
        }
        if (lineStart && c == '#') {
            while (i < n) {
                if (text[i] == '\\' && i + 1 < n && text[i + 1] == '\n') {
                    out += " \n";
                    i += 2;
                    continue;
                }
                if (text[i] == '\n') break;
                out += ' ';
                ++i;
            }
            continue;
        }
        lineStart = false;
        if (c == '\n') {
            out += c;
            lineStart = true;
            ++i;
        } else if (c == '/' && i + 1 < n && text[i + 1] == '/') {
            while (i < n && text[i] != '\n') {
                out += ' ';
                ++i;
            }
        } else if (c == '/' && i + 1 < n && text[i + 1] == '*') {
            auto end = text.find("*/", i + 2);
            end = end == std::string::npos ? n : end + 2;
            blankRange(i, end);
            i = end;
        } else if (c == 'R' && i + 1 < n && text[i + 1] == '"' && (i == 0 || !isWordChar(text[i - 1]))) {
            std::size_t k = i + 2;
            while (k < n && text[k] != '(' && !isWs(text[k])) ++k;
            if (k >= n || text[k] != '(') {
                out += c;
                ++i;
                continue;
            }
            const std::string close = ")" + text.substr(i + 2, k - (i + 2)) + "\"";
            auto end = text.find(close, k + 1);
            end = end == std::string::npos ? n : end + close.size();
            blankRange(i, end);
            i = end;
        } else if (c == '"' || c == '\'') {
            if (c == '\'' && i > 0 && pyAlnum(text[i - 1]) && i + 1 < n && pyAlnum(text[i + 1])) {
                out += ' ';
                ++i;
                continue;
            }
            std::size_t j = i + 1;
            while (j < n && text[j] != c && text[j] != '\n') j += text[j] == '\\' ? 2 : 1;
            const std::size_t end = std::min(j + 1, n);
            blankRange(i, end);
            i = end;
        } else {
            out += c;
            ++i;
        }
    }
    return out;
}

// NAMESPACE_HEAD: (?:\binline\s+)?\bnamespace\b(?:\s+[\w:]+)?\s*$ on the stripped head.
bool endsWithWordAt(const std::string& h, std::size_t end, std::string_view word) {
    if (end < word.size() || h.compare(end - word.size(), word.size(), word) != 0) return false;
    const std::size_t start = end - word.size();
    return start == 0 || !isWordChar(h[start - 1]);
}

bool namespaceHead(const std::string& h) {
    if (endsWithWordAt(h, h.size(), "namespace")) return true;
    std::size_t k = h.size();
    while (k > 0 && (isWordChar(h[k - 1]) || h[k - 1] == ':')) --k;
    if (k == h.size()) return false;
    std::size_t w = k;
    while (w > 0 && isWs(h[w - 1])) --w;
    if (w == k) return false;
    return endsWithWordAt(h, w, "namespace");
}

bool externHead(const std::string& h) {
    return h.size() >= 6 && h.compare(h.size() - 6, 6, "extern") == 0;  // also covers \bextern\s*$ on stripped text
}

std::string asciiStrip(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && isWs(s[a])) ++a;
    while (b > a && isWs(s[b - 1])) --b;
    return s.substr(a, b - a);
}

struct Hit {
    int line;
    std::string name;
};

std::vector<Hit> findDefects(const std::string& text) {
    const std::string code = blankCode(text);
    // ELABORATED: \b(class|struct)\s+(Q[A-Z]\w*)\s*[*&]
    std::vector<std::pair<std::size_t, std::string>> hits;
    const std::size_t n = code.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (i > 0 && isWordChar(code[i - 1])) continue;
        std::size_t k;
        if (code.compare(i, 5, "class") == 0) k = i + 5;
        else if (code.compare(i, 6, "struct") == 0) k = i + 6;
        else continue;
        std::size_t s = k;
        while (s < n && isWs(code[s])) ++s;
        if (s == k || s + 1 >= n || code[s] != 'Q' || !(code[s + 1] >= 'A' && code[s + 1] <= 'Z')) continue;
        std::size_t e = s + 2;
        while (e < n && isWordChar(code[e])) ++e;
        std::size_t t = e;
        while (t < n && isWs(code[t])) ++t;
        if (t < n && (code[t] == '*' || code[t] == '&')) hits.emplace_back(i, code.substr(s, e - s));
    }
    std::vector<Hit> defects;
    std::vector<char> stack;  // 'n' namespace, 't' transparent, 'o' other
    std::size_t stmtStart = 0, h = 0;
    int line = 1;
    for (std::size_t i = 0; i < n; ++i) {
        const char c = code[i];
        if (h < hits.size() && hits[h].first == i) {
            if (std::find(stack.begin(), stack.end(), 'n') != stack.end()) defects.push_back({line, hits[h].second});
            ++h;
        }
        if (c == '{') {
            const std::string head = asciiStrip(code.substr(stmtStart, i - stmtStart));
            if (namespaceHead(head)) stack.push_back('n');
            else if (externHead(head)) stack.push_back('t');
            else stack.push_back('o');
            stmtStart = i + 1;
        } else if (c == '}') {
            if (!stack.empty()) stack.pop_back();
            stmtStart = i + 1;
        } else if (c == ';') {
            stmtStart = i + 1;
        } else if (c == '\n') {
            ++line;
        }
    }
    return defects;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) {
        // Parity fixtures: the two committed fixtures as scannable headers.
        std::vector<gov::Plant> plants;
        for (const char* f : {"bad", "good"})
            plants.push_back({std::string(f), [f](const fs::path& dst, const fs::path& repo) {
                                  gov::copyFile(repo / pathFromUtf8(kFixtures) / (std::string(f) + ".h.txt"),
                                                dst / "src" / (std::string(f) + ".h"));
                              }});
        return gov::writePlants(plants, *dir, ctx.root, "qt-forward-decl");
    }
    std::vector<std::string> errors;
    for (const char* d : kScanDirs) {
        for (const auto& path : gov::rglobFiles(ctx.root / d)) {
            if (!kExtensions.count(gov::lowerAscii(gov::suffix(path)))) continue;
            const auto text = py::readText(path);
            if (!text) {
                std::cout << "ERROR unreadable " << utf8(path) << "\n";
                return kExitError;
            }
            const std::string rel = relPosix(ctx.root, path);
            for (const auto& [line, name] : findDefects(*text))
                errors.push_back("ERROR " + rel + ":" + std::to_string(line) + ": elaborated 'class " + name +
                                 "*' inside a namespace declares a namespace-local " + name +
                                 "; forward-declare 'class " + name + ";' at global scope and use '" + name + "*'");
        }
    }
    for (const auto& e : errors) std::cout << e << "\n";
    if (!errors.empty()) return kExitDefects;
    std::cout << "qt_forward_decl_check: OK\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    const fs::path fix = ctx.root / pathFromUtf8(kFixtures);
    const auto bad = py::readText(fix / "bad.h.txt");
    const auto good = py::readText(fix / "good.h.txt");
    if (!bad || !good) {
        c.expect("fixtures-readable", false, "fixture unreadable under " + std::string(kFixtures));
        return;
    }
    std::vector<int> expected, got;
    const auto lines = splitLines(*bad);
    for (std::size_t i = 0; i < lines.size(); ++i)
        if (lines[i].find("// EXPECT") != std::string::npos) expected.push_back(static_cast<int>(i + 1));
    for (const auto& d : findDefects(*bad)) got.push_back(d.line);
    std::sort(got.begin(), got.end());
    std::string gs, es;
    for (int g : got) gs += " " + std::to_string(g);
    for (int e : expected) es += " " + std::to_string(e);
    c.expect("bad-fixture-marks-defects", !expected.empty(), "bad fixture marks no expected defect");
    c.expect("bad-fixture-reports-expect-lines", got == expected, "bad fixture reported lines" + gs + ", expected" + es);
    const auto goodHits = findDefects(*good);
    c.expect("good-fixture-clean", goodHits.empty(), "good fixture reported " + std::to_string(goodHits.size()) + " hits");
    // Scope rules on small inline cases.
    c.expect("extern-c-transparent-global", findDefects("extern \"C\" { class QFoo* f; }\n").empty(), "extern C at global scope");
    c.expect("extern-c-in-namespace", findDefects("namespace a { extern \"C\" { class QFoo* f; } }\n").size() == 1,
             "extern C inside a namespace is still a namespace scope");
    c.expect("digit-separator", findDefects("namespace a { int x = 1'000; class QFoo& r(); }\n").size() == 1,
             "a digit separator must not start a character literal");
}

}  // namespace

MG_REPO_CHECK(qt_forward_decl, "qt-forward-decl", "no elaborated class QXxx* inside a namespace (Qt 6.8 CI fix)", run,
              selfTest);

}  // namespace mg::repo_check
