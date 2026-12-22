// rng-draw-order (CTest governance.rng_draw_order): a generator never takes two random draws in one function-call argument
// list. C++ leaves the order in which arguments are evaluated open, so `f(rng.range(0, 7), rng.range(1, 2))` draws in one
// order with MSVC and in the other with Clang, and the same seed gives different notes (the ra_coupled_cells fix, batch J).
// Take each draw in its own statement instead.
//   mg_repo_check rng-draw-order [--root DIR] [--files FILE]
// Scanned: .cpp and .h files under src/generators/. Comments and string literals are ignored. A draw is a member call on a
// variable named `rng` or `rng_` (`rng.range(`, `rng->next(`). For each call `name(...)` the arguments are split at the
// commas outside nested brackets; two or more arguments that each hold a draw are a defect. One argument may hold several
// draws: a braced list `{rng.a(), rng.b()}` is evaluated left to right. `if`, `for`, `while`, `switch` and `return` are not
// calls.
// Defects (`DEFECT <file>:<line> N random draws in the arguments of <name>(...); take each draw in its own statement`, exit 1);
// exit 2 for an unreadable file.
#include <cctype>
#include <iostream>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kFolder = "src/generators/";

bool identChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

bool endsWith(const std::string& s, std::string_view p) { return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0; }

// The text with comments, string and character literals replaced by spaces (newlines kept, so line numbers hold).
std::string codeOnly(const std::string& text) {
    std::string out = text;
    enum { Code, Line, Block, Str, Chr } state = Code;
    for (std::size_t i = 0; i < out.size(); ++i) {
        const char c = text[i];
        const char next = i + 1 < text.size() ? text[i + 1] : '\0';
        if (state == Code) {
            if (c == '/' && next == '/') state = Line, out[i] = ' ';
            else if (c == '/' && next == '*') state = Block, out[i] = ' ';
            else if (c == '"') state = Str;
            else if (c == '\'') state = Chr;
        } else if (state == Line) {
            if (c == '\n') state = Code;
            else out[i] = ' ';
        } else if (state == Block) {
            if (c == '*' && next == '/') out[i] = out[i + 1] = ' ', ++i, state = Code;
            else if (c != '\n') out[i] = ' ';
        } else if (c == '\\' && i + 1 < text.size()) {  // inside a string or character literal
            out[i] = ' ';
            if (text[i + 1] != '\n') out[i + 1] = ' ';
            ++i;
        } else if ((state == Str && c == '"') || (state == Chr && c == '\'') || c == '\n') {
            state = Code;
        } else {
            out[i] = ' ';
        }
    }
    return out;
}

// True when a draw (`rng.` or `rng->` followed by a name and `(`) starts at `at`.
bool drawAt(const std::string& code, std::size_t at) {
    if (at > 0 && (identChar(code[at - 1]) || code[at - 1] == '.' || code[at - 1] == '>' || code[at - 1] == ':')) return false;
    std::size_t i = at + 3;
    if (code.compare(at, 3, "rng") != 0) return false;
    if (i < code.size() && code[i] == '_') ++i;
    if (i < code.size() && code[i] == '.') ++i;
    else if (i + 1 < code.size() && code[i] == '-' && code[i + 1] == '>') i += 2;
    else return false;
    const std::size_t name = i;
    while (i < code.size() && identChar(code[i])) ++i;
    while (i < code.size() && (code[i] == ' ' || code[i] == '\t' || code[i] == '\n' || code[i] == '\r')) ++i;
    return i > name && i < code.size() && code[i] == '(';
}

int lineOf(const std::string& code, std::size_t at) {
    int line = 1;
    for (std::size_t i = 0; i < at; ++i) line += code[i] == '\n' ? 1 : 0;
    return line;
}

void scanFile(const std::string& code, const std::string& rel, Reporter& rep) {
    static const std::set<std::string> kNotCalls = {"if", "for", "while", "switch", "return", "catch", "sizeof", "decltype", "alignof"};
    for (std::size_t open = 0; open < code.size(); ++open) {
        if (code[open] != '(') continue;
        std::size_t w = open;  // the name before `(`, spaces allowed
        while (w > 0 && (code[w - 1] == ' ' || code[w - 1] == '\t')) --w;
        std::size_t s = w;
        while (s > 0 && identChar(code[s - 1])) --s;
        const std::string name = code.substr(s, w - s);
        if (name.empty() || std::isdigit(static_cast<unsigned char>(name[0])) || kNotCalls.count(name)) continue;
        // Walk to the matching `)`, counting the top-level arguments that hold a draw.
        int depth = 0, withDraw = 0;
        bool argHasDraw = false;
        for (std::size_t i = open + 1; i < code.size(); ++i) {
            const char c = code[i];
            if (c == '(' || c == '[' || c == '{') ++depth;
            else if ((c == ')' || c == ']' || c == '}') && depth > 0) --depth;
            else if (c == ')' || (c == ',' && depth == 0)) {
                withDraw += argHasDraw ? 1 : 0;
                argHasDraw = false;
                if (c == ')') break;
            } else if (c == 'r' && drawAt(code, i)) {
                argHasDraw = true;
            }
        }
        if (withDraw >= 2)
            rep.defect(rel, lineOf(code, open), std::to_string(withDraw) + " random draws in the arguments of " + name +
                                                     "(...); take each draw in its own statement");
    }
}

int run(const Context& ctx) {
    Reporter rep;
    std::size_t scanned = 0;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        if (rel.rfind(kFolder, 0) != 0 || (!endsWith(rel, ".cpp") && !endsWith(rel, ".h"))) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            std::cout << "rng-draw-order: cannot read " << rel << "\n";
            return kExitError;
        }
        ++scanned;
        scanFile(codeOnly(*text), rel, rep);
    }
    if (rep.count() == 0) std::cout << "rng draw order: OK files=" << scanned << "\n";
    return rep.finish();
}

// ---- self-test ----

Outcome runTree(const std::string& rel, const std::string& text) {
    TempTree tree("rng_draw_order");
    tree.write("CMakePresets.json", "{\"version\": 6}\n");
    tree.write(rel, text);
    Context k;
    k.root = tree.root();
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    {  // one draw per statement, a draw inside another draw's call, a braced list and draws in comments and strings
        const auto o = runTree("src/generators/clean.cpp",
                               "const auto a = rng.range(0, 7);\nconst auto b = rng.range(1, 2);\nf(a, b);\n"
                               "g(rng.range(0, rng.next()), 3);\nh({rng.next(), rng.next()}, 8);\n"
                               "// f(rng.a(), rng.b())\nauto s = \"f(rng.a(), rng.b())\";\nif (rng.chance(p) && rng.chance(q)) {}\n"
                               "auto m = myrng.next() + other(orng.a(), xrng.b());\n");
        c.expect("clean-file-passes", o.exit == kExitOk && o.contains("rng draw order: OK files=1"), o.lines.empty() ? "" : o.lines.front());
    }
    {  // the ra_coupled_cells call before the batch J fix, spread over two lines
        const auto o = runTree("src/generators/planted.cpp",
                               "auto a = 1;\nfor (const auto& row : ra::coupledRun({rng.range(0,7),rng.range(0,7),rng.range(0,7)},8,\n"
                               "                                     rng.range(1,2),128))\n    use(row);\n");
        c.expect("ra-coupled-cells-fails", o.exit == kExitDefects && o.contains("planted.cpp:2 2 random draws in the arguments of coupledRun"));
    }
    {
        const auto o = runTree("src/generators/two.h", "inline Note n() { return Note(rng_.next(), 64, rng->range(1, 9)); }\n");
        c.expect("constructor-and-pointer-fail", o.exit == kExitDefects && o.contains("two.h:1 2 random draws in the arguments of Note"));
    }
    {
        const auto o = runTree("src/generators/max.cpp", "auto x = std::max(rng.uniform(), rng.uniform());\n");
        c.expect("std-max-fails", o.exit == kExitDefects && o.contains("max.cpp:1 2 random draws in the arguments of max"));
    }
    {
        const auto o = runTree("src/composer/other.cpp", "f(rng.a(), rng.b());\n");
        c.expect("outside-scope-ignored", o.exit == kExitOk && o.contains("files=0"));
    }
}

}  // namespace

MG_REPO_CHECK(rng_draw_order, "rng-draw-order",
              "generators take at most one random draw per function-call argument list (argument order is unspecified in C++)",
              run, selfTest);

}  // namespace mg::repo_check
