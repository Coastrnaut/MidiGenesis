// portable-math-calls (CTest governance.portable_math_calls, MG-1246, MG-3786): code that makes or writes notes calls the
// bit-reproducible mg::pmath functions, never the platform's functions whose last digit may differ (kNames), so the same seed
// gives the same song on every platform.
//   mg_repo_check portable-math-calls [--root DIR] [--files FILE]
// Scanned: .cpp and .h files under the folders of kFolders. sqrt is exact everywhere, so only src/generators/ and
// src/orchestration/specialists/ must send it through mg::pmath. Comments and string literals are
// ignored. A direct call is one of the names followed by optional spaces and `(`, where the name is not part of a
// longer identifier or a member access (`x.log(`), is not qualified by `pmath::` and does not follow a type name
// (`DecisionLog log(store)` declares a variable).
// Defects (`DEFECT <file>:<line> direct <name>( call; use mg::pmath::<name>`, exit 1); exit 2 for an unreadable file.
#include <cctype>
#include <iostream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kNames[] = {"sin", "cos", "tan", "asin", "acos", "atan", "atan2", "sinh", "cosh", "tanh", "exp", "exp2", "expm1",
                                  "pow", "log", "log2", "log10", "log1p", "cbrt", "hypot", "tgamma", "lgamma", "erf", "erfc", "sqrt"};
constexpr const char* kFolders[] = {"src/generators/", "src/orchestration/specialists/", "src/mgl/", "src/composer/", "src/evolution/",
                                    "src/midi/", "src/theory/"};

bool startsWith(const std::string& s, std::string_view p) { return s.rfind(p, 0) == 0; }

bool endsWith(const std::string& s, std::string_view p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}

bool identChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

// The text with comments, string and character literals replaced by spaces (newlines kept, so line numbers hold).
std::string codeOnly(const std::string& text) {
    std::string out = text;
    enum { Code, Line, Block, Str, Chr } state = Code;
    for (std::size_t i = 0; i < out.size(); ++i) {
        const char c = text[i];
        const char next = i + 1 < text.size() ? text[i + 1] : '\0';
        switch (state) {
        case Code:
            if (c == '/' && next == '/') state = Line, out[i] = ' ';
            else if (c == '/' && next == '*') state = Block, out[i] = ' ';
            else if (c == '"') state = Str;
            else if (c == '\'') state = Chr;
            break;
        case Line:
            if (c == '\n') state = Code;
            else out[i] = ' ';
            break;
        case Block:
            if (c == '*' && next == '/') {
                out[i] = out[i + 1] = ' ';
                ++i;
                state = Code;
            } else if (c != '\n') {
                out[i] = ' ';
            }
            break;
        case Str:
        case Chr:
            if (c == '\\' && i + 1 < text.size()) {
                out[i] = ' ';
                if (text[i + 1] != '\n') out[i + 1] = ' ';
                ++i;
            } else if ((state == Str && c == '"') || (state == Chr && c == '\'') || c == '\n') {
                state = Code;
            } else {
                out[i] = ' ';
            }
            break;
        }
    }
    return out;
}

void scanLine(const std::string& line, const std::string& rel, int lineNo, Reporter& rep) {
    for (const char* name : kNames) {
        const std::string n = name;
        if (n == "sqrt" && !startsWith(rel, kFolders[0]) && !startsWith(rel, kFolders[1])) continue;
        for (std::size_t at = line.find(n); at != std::string::npos; at = line.find(n, at + 1)) {
            if (at > 0 && (identChar(line[at - 1]) || line[at - 1] == '.')) continue;
            std::size_t after = at + n.size();
            if (after < line.size() && identChar(line[after])) continue;
            while (after < line.size() && (line[after] == ' ' || line[after] == '\t')) ++after;
            if (after >= line.size() || line[after] != '(') continue;
            {  // MG-3786: `Type log(args)` declares a variable named like a function; it calls nothing
                std::size_t w = at;
                while (w > 0 && (line[w - 1] == ' ' || line[w - 1] == '\t')) --w;
                std::size_t s = w;
                while (s > 0 && identChar(line[s - 1])) --s;
                const std::string word = line.substr(s, w - s);
                if (w < at && !word.empty() && !std::isdigit(static_cast<unsigned char>(word[0])) && word != "return" && word != "else" &&
                    word != "case" && word != "throw" && word != "co_return" && word != "co_yield" && word != "and" && word != "or" && word != "not")
                    continue;
            }
            if (at >= 2 && line.compare(at - 2, 2, "::") == 0) {
                std::size_t q = at - 2;
                while (q > 0 && identChar(line[q - 1])) --q;
                if (line.compare(q, at - 2 - q, "pmath") == 0 && at - 2 - q == 5) continue;
            }
            rep.defect(rel, lineNo, "direct " + n + "( call; use mg::pmath::" + n);
        }
    }
}

int run(const Context& ctx) {
    Reporter rep;
    std::size_t scanned = 0;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        bool inScope = false;
        for (const char* folder : kFolders) inScope = inScope || startsWith(rel, folder);
        if (!inScope) continue;
        if (!endsWith(rel, ".cpp") && !endsWith(rel, ".h")) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            std::cout << "portable-math-calls: cannot read " << rel << "\n";
            return kExitError;
        }
        ++scanned;
        int lineNo = 0;
        for (const auto& line : splitLines(codeOnly(*text))) scanLine(line, rel, ++lineNo, rep);
    }
    if (rep.count() == 0) std::cout << "portable math calls: OK files=" << scanned << "\n";
    return rep.finish();
}

// ---- self-test ----

Outcome runTree(const std::string& rel, const std::string& text) {
    TempTree tree("portable_math_calls");
    tree.write("CMakePresets.json", "{\"version\": 6}\n");
    tree.write(rel, text);
    Context k;
    k.root = tree.root();
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    {
        const auto o = runTree("src/generators/clean.cpp",
                               "// std::sin(x) in a comment\n/* sqrt(2) */\nauto a = mg::pmath::sin(x) + pmath::log(y);\n"
                               "auto b = sinc(x) + x.log(2) + basin(1) + \"cos(1)\";\nauto d = pmath::exp(1) + std::fmod(2, 3);\n");
        c.expect("clean-file-passes", o.exit == kExitOk && o.contains("portable math calls: OK files=1"));
    }
    {
        const auto o = runTree("src/generators/bad.cpp", "#include <cmath>\nauto a = std::sin (x);\n");
        c.expect("std-sin-fails", o.exit == kExitDefects && o.contains("src/generators/bad.cpp:2 direct sin( call; use mg::pmath::sin"));
    }
    {
        const auto o = runTree("src/orchestration/specialists/s.h", "inline double f(double x) { return sqrt(x); }\n");
        c.expect("bare-sqrt-fails", o.exit == kExitDefects && o.contains("s.h:1 direct sqrt( call"));
    }
    {
        const auto o = runTree("src/generators/g.cpp", "auto a = ::log10(x) + std::log2(y);\n");
        c.expect("global-and-log2-fail", o.exit == kExitDefects && o.contains("direct log10(") && o.contains("direct log2("));
    }
    for (const char* name : {"exp", "pow", "tanh", "atan2", "exp2", "hypot"}) {  // MG-3786
        const std::string n = name;
        const auto o = runTree("src/generators/planted.cpp", "auto a = 1;\nauto b = std::" + n + "(x);\n");
        c.expect("planted-" + n + "-fails", o.exit == kExitDefects && o.contains("planted.cpp:2 direct " + n + "( call"));
    }
    for (const char* folder : {"src/mgl/", "src/composer/", "src/evolution/", "src/midi/", "src/theory/"}) {
        const auto o = runTree(std::string(folder) + "a.cpp", "auto a = std::sqrt(x);\nauto b = std::log(x);\n");
        c.expect(std::string("folder-") + folder, o.exit == kExitDefects && o.contains("a.cpp:2 direct log( call") && !o.contains("sqrt"));
    }
    {
        const auto o = runTree("src/composer/d.cpp", "orch::DecisionLog log(store, ids, now);\nreturn log(x);\n");
        c.expect("declaration-is-no-call", o.exit == kExitDefects && o.contains("d.cpp:2 direct log( call") && !o.contains("d.cpp:1"));
    }
    {
        const auto o = runTree("src/core/other.cpp", "auto a = std::sin(x);\n");
        c.expect("outside-scope-ignored", o.exit == kExitOk && o.contains("files=0"));
    }
}

}  // namespace

MG_REPO_CHECK(portable_math_calls, "portable-math-calls",
              "MG-1246, MG-3786: code that makes or writes notes uses mg::pmath, never a platform function whose last digit may differ",
              run, selfTest);

}  // namespace mg::repo_check
