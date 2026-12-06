// cmake-script-policy (CTest governance.cmake_script_policy / governance.cmake_script_policy_selftest; lead chore
// 2026-12-06).
//
// A script run with `cmake -P` starts with every policy unset (OLD behaviour) until it calls cmake_minimum_required.
// `if(x IN_LIST y)` then fails ("if given arguments ... Unknown arguments specified", CMP0057), quoted arguments are
// dereferenced again (CMP0054), and a function or macro defined before the call keeps the old policy settings
// (cmake/gate.cmake history). Rule: every CMake script under cmake/ or tests/ that is meant for `cmake -P` calls
// cmake_minimum_required(VERSION ...) before its first if/elseif/while/foreach/function/macro command and before any
// IN_LIST.
//
// A script is meant for `cmake -P` when a CMake file, CMakePresets.json, CLAUDE.md or a GitHub workflow names it after
// `-P` (by file name; `${...}` parts of the name match anything), or when it reads CMAKE_SCRIPT_MODE_FILE, CMAKE_ARGC
// or CMAKE_ARGV<n>. Comments are not scanned. A file only include()d by others is not checked.
//   mg_repo_check cmake-script-policy [--root DIR] [--files FILE] [--self-test]
// Output: one `DEFECT <file>:<line> <text>` line per script (exit 1), else `cmake script policy: OK (S scripts)`.
// Portable standard C++20; no process start, no network.
#include <iostream>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

bool endsWith(std::string_view s, std::string_view tail) {
    return s.size() >= tail.size() && s.substr(s.size() - tail.size()) == tail;
}
bool startsWith(std::string_view s, std::string_view head) { return s.substr(0, head.size()) == head; }
std::string baseName(std::string_view p) {
    const auto k = p.find_last_of('/');
    return std::string(k == std::string_view::npos ? p : p.substr(k + 1));
}

// Shell-style match where '*' matches any run of characters.
bool wildMatch(std::string_view pat, std::string_view s) {
    if (pat.empty()) return s.empty();
    if (pat[0] == '*') {
        for (std::size_t i = 0; i <= s.size(); ++i)
            if (wildMatch(pat.substr(1), s.substr(i))) return true;
        return false;
    }
    return !s.empty() && pat[0] == s[0] && wildMatch(pat.substr(1), s.substr(1));
}

bool isReferrer(const std::string& rel) {
    return endsWith(rel, ".cmake") || baseName(rel) == "CMakeLists.txt" || rel == "CMakePresets.json" ||
           rel == "CLAUDE.md" || (startsWith(rel, ".github/workflows/") && (endsWith(rel, ".yml") || endsWith(rel, ".yaml")));
}

// File-name patterns of every `-P <path>` in the text.
void collectPatterns(const std::string& text, std::set<std::string>& out) {
    static const std::regex dashP(R"((^|[\s"'(\[,])-P\s+["']?([^\s"')\],]+))");
    for (std::sregex_iterator it(text.begin(), text.end(), dashP), end; it != end; ++it) {
        std::string name = baseName((*it)[2].str());
        std::string pat;
        for (std::size_t i = 0; i < name.size(); ++i) {
            if (name[i] == '$' && i + 1 < name.size() && name[i + 1] == '{') {
                const auto close = name.find('}', i);
                if (close == std::string::npos) break;
                pat += '*';
                i = close;
            } else {
                pat += name[i];
            }
        }
        if (endsWith(pat, ".cmake") && pat != "*.cmake") out.insert(pat);
    }
}

// Code lines with comments removed (line comments outside quoted strings, bracket comments #[[ ... ]]).
std::vector<std::string> codeLines(const std::string& text) {
    std::vector<std::string> out;
    bool inBracket = false;
    for (const auto& raw : splitLines(text)) {
        std::string line;
        bool quoted = false;
        for (std::size_t i = 0; i < raw.size(); ++i) {
            if (inBracket) {
                if (raw.compare(i, 2, "]]") == 0) {
                    inBracket = false;
                    ++i;
                }
                continue;
            }
            const char ch = raw[i];
            if (quoted) {
                if (ch == '\\') {
                    line += ch;
                    if (i + 1 < raw.size()) line += raw[++i];
                    continue;
                }
                if (ch == '"') quoted = false;
                line += ch;
            } else if (ch == '"') {
                quoted = true;
                line += ch;
            } else if (ch == '#') {
                if (raw.compare(i, 3, "#[[") == 0 || std::regex_search(raw.substr(i, 8), std::regex(R"(^#\[=*\[)"))) {
                    inBracket = true;
                    continue;
                }
                break;
            } else {
                line += ch;
            }
        }
        out.push_back(line);
    }
    return out;
}

struct Finding {
    int line = 0;
    std::string text;
};

// The defect of one -P script, if any.
std::optional<Finding> judge(const std::string& text) {
    static const std::regex minReq(R"((^|[^A-Za-z0-9_])cmake_minimum_required\s*\(\s*VERSION\b)", std::regex::icase);
    static const std::regex sensitive(
        R"(((^|[^A-Za-z0-9_])(if|elseif|while|foreach|function|macro)\s*\()|(\bIN_LIST\b))", std::regex::icase);
    const auto lines = codeLines(text);
    int firstMin = 0, firstSensitive = 0;
    std::string what;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::smatch m;
        if (!firstMin && std::regex_search(lines[i], minReq)) firstMin = static_cast<int>(i) + 1;
        if (!firstSensitive && std::regex_search(lines[i], m, sensitive)) {
            firstSensitive = static_cast<int>(i) + 1;
            what = m[3].matched ? m[3].str() + "(" : m[4].str();
        }
    }
    if (!firstMin)
        return Finding{1, "cmake -P script without cmake_minimum_required(VERSION ...): policies such as CMP0057 "
                          "(IN_LIST) and CMP0054 stay OLD"};
    if (firstSensitive && firstSensitive < firstMin)
        return Finding{firstSensitive, "cmake -P script uses " + what + " on line " + std::to_string(firstSensitive) +
                                           " before cmake_minimum_required(VERSION ...) on line " +
                                           std::to_string(firstMin) + ": move the call to the top"};
    return std::nullopt;
}

int run(const Context& ctx) {
    const auto files = listFiles(ctx.root, ctx.files);
    std::set<std::string> patterns;
    for (const auto& rel : files) {
        if (!isReferrer(rel)) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            std::cout << "ERROR cannot read " << rel << "\n";
            return kExitError;
        }
        collectPatterns(*text, patterns);
    }
    static const std::regex scriptVars(R"(\bCMAKE_(SCRIPT_MODE_FILE|ARGC|ARGV[0-9]))");
    Reporter rep;
    int scripts = 0;
    for (const auto& rel : files) {
        if (!(startsWith(rel, "cmake/") || startsWith(rel, "tests/")) || !endsWith(rel, ".cmake")) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            std::cout << "ERROR cannot read " << rel << "\n";
            return kExitError;
        }
        const std::string name = baseName(rel);
        bool script = false;
        for (const auto& p : patterns)
            if (wildMatch(p, name)) script = true;
        if (!script) {
            std::string code;
            for (const auto& l : codeLines(*text)) code += l + "\n";
            script = std::regex_search(code, scriptVars);
        }
        if (!script) continue;
        ++scripts;
        if (const auto f = judge(*text)) rep.defect(rel, f->line, f->text);
    }
    if (rep.count()) return rep.finish();
    std::cout << "cmake script policy: OK (" << scripts << " scripts)\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context&) {
    TempTree t("cmake_script_policy");
    t.write("CMakePresets.json", "{}\n");
    t.write("CMakeLists.txt",
            "add_test(NAME a COMMAND ${CMAKE_COMMAND} -P \"${CMAKE_CURRENT_SOURCE_DIR}/tests/good_test.cmake\")\n"
            "add_test(NAME b COMMAND ${CMAKE_COMMAND} -DX=1 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/late_${n}_test.cmake)\n"
            "add_test(NAME c COMMAND ${CMAKE_COMMAND} -P tests/none.cmake)\n");
    const std::string good = "# comment if( IN_LIST\ncmake_minimum_required(VERSION 3.25)\nif(a IN_LIST b)\nendif()\n";
    t.write("tests/good_test.cmake", good);
    t.write("tests/late_x_test.cmake", "set(L a b)\nif(\"a\" IN_LIST L)\nendif()\ncmake_minimum_required(VERSION 3.25)\n");
    t.write("tests/none.cmake", "message(\"no policies\")\n");
    t.write("tests/helper.cmake", "function(f)\nendfunction()\n");  // include()d only: not checked
    t.write("cmake/argv.cmake", "set(_a \"${CMAKE_ARGV3}\")\nforeach(x IN LISTS _a)\nendforeach()\n");
    t.write("cmake/fn_first.cmake", "function(g)\nendfunction()\ncmake_minimum_required(VERSION 3.25)\n"
                                    "if(CMAKE_SCRIPT_MODE_FILE)\nendif()\n");
    auto runOn = [&]() {
        Context sub;
        sub.root = t.root();
        return runCaptured(&run, sub);
    };
    auto o = runOn();
    c.expect("good script passes", !o.contains("tests/good_test.cmake"));
    c.expect("include-only helper is not checked", !o.contains("tests/helper.cmake"));
    c.expect("IN_LIST before cmake_minimum_required (pattern with ${...})",
             o.contains("DEFECT tests/late_x_test.cmake:2 cmake -P script uses if( on line 2"));
    c.expect("-P script without cmake_minimum_required", o.contains("DEFECT tests/none.cmake:1"));
    c.expect("script-mode variables mark a script", o.contains("DEFECT cmake/argv.cmake:1"));
    c.expect("function defined before the call", o.contains("DEFECT cmake/fn_first.cmake:1 cmake -P script uses function("));
    c.expect("defects exit 1", o.exit == kExitDefects);
    t.write("tests/late_x_test.cmake", "cmake_minimum_required(VERSION 3.25)\nset(L a b)\nif(\"a\" IN_LIST L)\nendif()\n");
    t.write("tests/none.cmake", "cmake_minimum_required(VERSION 3.25)\nmessage(\"#[[ not a comment\")\n");
    t.write("cmake/argv.cmake", "#[[ if(x)\n]]\ncmake_minimum_required(VERSION 3.25)\nset(_a \"${CMAKE_ARGV3}\")\n");
    t.write("cmake/fn_first.cmake", "cmake_minimum_required(VERSION 3.25)\nfunction(g)\nendfunction()\n"
                                    "if(CMAKE_SCRIPT_MODE_FILE)\nendif()\n");
    o = runOn();
    c.expect("fixed tree passes", o.exit == kExitOk && o.contains("cmake script policy: OK (5 scripts)"));
}

}  // namespace

MG_REPO_CHECK(cmake_script_policy, "cmake-script-policy",
              "cmake -P scripts call cmake_minimum_required(VERSION) before IN_LIST, if, function and macro", run,
              selfTest);

}  // namespace mg::repo_check
