// build-guide-commands (CTest docs.build_guide_commands_exist, MG-3784): every cmake, ctest or cpack command of the
// build guide names only presets, targets, scripts and options that exist, and every block with such a command says
// which computer it is for (`host=` in the fence line: windows, linux, macos). The commands are read, never run:
// running them builds the product.
//   mg_repo_check build-guide-commands [--root DIR] [--files LIST] [--guide FILE]
// Reads the guide, CMakePresets.json and the CMakeLists.txt and *.cmake files of the repository; starts no process.
// Exit 0 no defects, 1 defects (DEFECT <guide>:<line> <CLASS> <text>), 2 the guide or the presets cannot be read.
#include <iostream>
#include <map>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* const kGuide = "docs/guides/build.md";
const char* const kPresets = "CMakePresets.json";
const std::set<std::string> kHosts = {"windows", "linux", "macos"};
const std::set<std::string> kCmakeOwnTargets = {"all", "install", "clean", "test", "package", "ALL_BUILD"};

bool isWordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

std::set<std::string> wordsOf(const std::string& text) {
    std::set<std::string> out;
    std::string cur;
    for (char c : text) {
        if (isWordChar(c)) {
            cur += c;
        } else if (!cur.empty()) {
            out.insert(cur);
            cur.clear();
        }
    }
    if (!cur.empty()) out.insert(cur);
    return out;
}

std::vector<std::string> splitWords(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    char quote = 0;
    for (char c : s) {
        if (quote) {
            if (c == quote) quote = 0;
            else cur += c;
        } else if (c == '"' || c == '\'') {
            quote = c;
        } else if (c == ' ' || c == '\t') {
            if (!cur.empty()) out.push_back(cur), cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string program(const std::string& word) {
    std::string w = word;
    if (w.size() > 4 && w.substr(w.size() - 4) == ".exe") w = w.substr(0, w.size() - 4);
    return (w == "cmake" || w == "ctest" || w == "cpack") ? w : "";
}

bool isEnvWord(const std::string& w) {
    const auto eq = w.find('=');
    if (eq == std::string::npos || eq == 0) return false;
    for (std::size_t i = 0; i < eq; ++i)
        if (!isWordChar(w[i])) return false;
    return true;
}

struct Known {
    std::map<std::string, std::set<std::string>> presets;  // kind -> names
    std::set<std::string> targets;
    std::vector<std::string> cmakeFiles;  // repository-relative
    std::optional<std::set<std::string>> projectWords;  // filled on first use
    std::string presetsText;
};

// Target names defined by add_executable/add_library/add_custom_target in one CMake text.
void collectTargets(const std::string& text, std::set<std::string>& out) {
    for (const std::string cmd : {"add_executable(", "add_library(", "add_custom_target("}) {
        for (std::size_t pos = text.find(cmd); pos != std::string::npos; pos = text.find(cmd, pos + 1)) {
            if (pos > 0 && isWordChar(text[pos - 1])) continue;
            std::size_t i = pos + cmd.size();
            while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\n' || text[i] == '\r')) ++i;
            std::string name;
            while (i < text.size() && (isWordChar(text[i]) || text[i] == '-' || text[i] == '.')) name += text[i++];
            if (!name.empty()) out.insert(name);
        }
    }
}

// Words of a script and of the files it includes through ${CMAKE_CURRENT_LIST_DIR} (three levels deep).
void scriptWords(const fs::path& file, int depth, std::set<std::string>& out, std::set<std::string>& seen) {
    if (depth > 3 || !seen.insert(utf8(file)).second) return;
    const auto text = readText(file);
    if (!text) return;
    const auto w = wordsOf(*text);
    out.insert(w.begin(), w.end());
    const std::string mark = "${CMAKE_CURRENT_LIST_DIR}/";
    for (std::size_t pos = text->find(mark); pos != std::string::npos; pos = text->find(mark, pos + 1)) {
        std::size_t end = pos + mark.size();
        std::string rel;
        while (end < text->size() && (*text)[end] != '"' && (*text)[end] != ')' && (*text)[end] != ' ' &&
               (*text)[end] != '\n')
            rel += (*text)[end++];
        if (rel.size() > 6 && rel.substr(rel.size() - 6) == ".cmake")
            scriptWords(file.parent_path() / pathFromUtf8(rel), depth + 1, out, seen);
    }
}

struct Counts {
    int blocks = 0, commands = 0, names = 0;
};

void checkCommand(const Context& ctx, Known& known, const std::string& guide, int line,
                  const std::vector<std::string>& w, std::size_t start, Reporter& rep, Counts& n) {
    const std::string prog = program(w[start]);
    ++n.commands;
    std::string mode = prog == "ctest" ? "test" : prog == "cpack" ? "package" : "configure";
    std::string preset, script;
    std::vector<std::string> targets, options;
    for (std::size_t i = start + 1; i < w.size(); ++i) {
        const std::string& a = w[i];
        const auto next = [&]() { return i + 1 < w.size() ? w[++i] : std::string(); };
        if (prog == "cmake" && a == "--build") mode = "build";
        else if (prog == "cmake" && a == "--workflow") mode = "workflow";
        else if (prog == "cmake" && a == "--install") mode = "install";
        else if (a == "--preset") preset = next();
        else if (a.rfind("--preset=", 0) == 0) preset = a.substr(9);
        else if (prog == "cmake" && (a == "--target" || a == "-t")) {
            while (i + 1 < w.size() && !w[i + 1].empty() && w[i + 1][0] != '-') targets.push_back(w[++i]);
        } else if (prog == "cmake" && a == "-P") script = next();
        else if (prog == "cmake" && a == "-D") options.push_back(next());
        else if (prog == "cmake" && a.rfind("-D", 0) == 0 && a.size() > 2) options.push_back(a.substr(2));
    }
    if (!script.empty()) mode = "script";
    if (!preset.empty()) {
        ++n.names;
        if (!known.presets[mode].count(preset)) {
            std::string other;
            for (const auto& [kind, names] : known.presets)
                if (names.count(preset)) other = kind;
            rep.defect(guide, line,
                       "PRESET '" + preset + "' is no " + mode + " preset of " + kPresets +
                           (other.empty() ? std::string(" (no such preset)") : " (it is a " + other + " preset)"));
        }
    }
    for (const auto& t : targets) {
        ++n.names;
        if (!known.targets.count(t) && !kCmakeOwnTargets.count(t))
            rep.defect(guide, line, "TARGET '" + t + "' is defined by no CMake file of the repository");
    }
    std::set<std::string> readable;
    bool scriptOk = true;
    if (!script.empty()) {
        ++n.names;
        const fs::path file = ctx.root / pathFromUtf8(script);
        std::error_code ec;
        if (!fs::is_regular_file(file, ec)) {
            rep.defect(guide, line, "SCRIPT '" + script + "' does not exist");
            scriptOk = false;
        } else {
            std::set<std::string> seen;
            scriptWords(file, 0, readable, seen);
        }
    } else if (!options.empty() && !known.projectWords) {
        std::set<std::string> all = wordsOf(known.presetsText);
        for (const auto& rel : known.cmakeFiles)
            if (const auto text = readText(ctx.root / pathFromUtf8(rel))) {
                const auto ws = wordsOf(*text);
                all.insert(ws.begin(), ws.end());
            }
        known.projectWords = std::move(all);
    }
    for (const auto& o : options) {
        ++n.names;
        std::string name = o.substr(0, o.find('='));
        if (const auto colon = name.find(':'); colon != std::string::npos) name = name.substr(0, colon);
        if (!scriptOk) continue;
        const bool read = script.empty() ? known.projectWords->count(name) > 0 : readable.count(name) > 0;
        if (!read)
            rep.defect(guide, line,
                       "OPTION '" + name + "' is read by " +
                           (script.empty() ? std::string("no CMake file of the project") : "no line of " + script));
    }
}

int run(const Context& ctx) {
    const std::string given = optionValue(ctx, "--guide");
    const std::string guide = given.empty() ? kGuide : given;
    const auto text = readText(ctx.root / pathFromUtf8(guide));
    if (!text) {
        std::cerr << "error: cannot read " << guide << "\n";
        return kExitError;
    }
    std::string err;
    const auto presets = readJson(ctx.root / pathFromUtf8(kPresets), &err);
    if (!presets || !presets->isObject()) {
        std::cerr << "error: cannot read " << kPresets << (err.empty() ? "" : ": " + err) << "\n";
        return kExitError;
    }
    Known known;
    known.presetsText = readText(ctx.root / pathFromUtf8(kPresets)).value_or("");
    const std::map<std::string, std::string> kinds = {{"configurePresets", "configure"}, {"buildPresets", "build"},
                                                      {"testPresets", "test"},           {"packagePresets", "package"},
                                                      {"workflowPresets", "workflow"}};
    for (const auto& [key, kind] : kinds) {
        known.presets[kind];
        const auto& list = (*presets)[key];
        if (list.isArray())
            for (const auto& p : list.asArray()) known.presets[kind].insert(p["name"].asString());
    }
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        const std::string base = rel.substr(rel.find_last_of('/') + 1);
        const bool cmakeFile = base == "CMakeLists.txt" || (base.size() > 6 && base.substr(base.size() - 6) == ".cmake");
        if (!cmakeFile || rel.rfind("build/", 0) == 0 || rel.rfind("out/", 0) == 0 || rel.rfind(".claude/", 0) == 0)
            continue;
        known.cmakeFiles.push_back(rel);
        if (const auto t = readText(ctx.root / pathFromUtf8(rel))) collectTargets(*t, known.targets);
    }

    Reporter rep;
    Counts n;
    bool open = false;
    int fenceLine = 0, lineNo = 0;
    std::string info;
    bool blockHasCommand = false;
    const auto closeBlock = [&]() {
        if (!blockHasCommand) return;
        ++n.blocks;
        std::vector<std::string> hosts;
        for (const auto& word : splitWords(info))
            if (word.rfind("host=", 0) == 0) {
                std::string list = word.substr(5) + ",";
                for (std::size_t p = 0, c; (c = list.find(',', p)) != std::string::npos; p = c + 1)
                    if (c > p) hosts.push_back(list.substr(p, c - p));
            }
        if (hosts.empty()) rep.defect(guide, fenceLine, "HOST block with a build command has no host= tag");
        for (const auto& h : hosts)
            if (!kHosts.count(h)) rep.defect(guide, fenceLine, "HOST '" + h + "' is not windows, linux or macos");
    };
    for (const auto& raw : splitLines(*text)) {
        ++lineNo;
        std::string line = raw;
        while (!line.empty() && line.back() == '\r') line.pop_back();
        const auto first = line.find_first_not_of(' ');
        const bool fence = first != std::string::npos && line.compare(first, 3, "```") == 0;
        if (fence) {
            if (!open) {
                open = true;
                fenceLine = lineNo;
                info = line.substr(line.find_first_not_of('`', first));
                blockHasCommand = false;
            } else {
                closeBlock();
                open = false;
            }
            continue;
        }
        if (!open) continue;
        // The code part and a comment part (`# or: cmake --preset ...`); a '#' only starts a comment after a space.
        std::vector<std::string> parts;
        std::size_t hash = std::string::npos;
        for (std::size_t i = 0; i < line.size(); ++i)
            if (line[i] == '#' && (i == 0 || line[i - 1] == ' ')) {
                hash = i;
                break;
            }
        const std::vector<std::string> code = splitWords(line.substr(0, hash));
        std::size_t s = 0;
        while (s < code.size() && isEnvWord(code[s])) ++s;
        if (s < code.size() && !program(code[s]).empty()) {
            blockHasCommand = true;
            checkCommand(ctx, known, guide, lineNo, code, s, rep, n);
        }
        if (hash != std::string::npos) {
            const std::vector<std::string> comment = splitWords(line.substr(hash + 1));
            for (std::size_t i = 0; i + 1 < comment.size(); ++i)
                if (!program(comment[i]).empty() && comment[i + 1].rfind("-", 0) == 0) {
                    blockHasCommand = true;
                    checkCommand(ctx, known, guide, lineNo, comment, i, rep, n);
                    break;
                }
        }
    }
    if (open) closeBlock();
    std::cout << "build guide commands: " << n.blocks << " blocks, " << n.commands << " commands, " << n.names
              << " names checked; " << rep.count() << " defects\n";
    return rep.finish();
}

void selfTest(Cases& c, const Context&) {
    TempTree t("build_guide_cmds");
    t.write(kPresets, R"({"version": 6,
 "configurePresets": [{"name": "cfg"}], "buildPresets": [{"name": "bld", "configurePreset": "cfg"}],
 "testPresets": [{"name": "tst", "configurePreset": "cfg"}], "workflowPresets": [{"name": "flow", "steps": []}]})");
    t.write("CMakeLists.txt", "project(x)\noption(MY_OPTION \"o\" OFF)\nadd_executable(app main.cpp)\n");
    t.write("cmake/run.cmake", "cmake_minimum_required(VERSION 3.25)\ninclude(\"${CMAKE_CURRENT_LIST_DIR}/part.cmake\")\n"
                               "message(\"${MODE}\")\n");
    t.write("cmake/part.cmake", "if(DEFINED LEVEL)\nendif()\n");
    const std::string clean =
        "# Build\n\n```powershell host=windows\ncmake --preset cfg            # or: cmake --preset cfg -DMY_OPTION=ON\n"
        "cmake --build --preset bld --target app all\nctest --preset tst\ncmake --workflow --preset flow\n"
        "cmake --install build/cfg --prefix C:\\x   # use an absolute path\n"
        "cmake -DMODE=a -DLEVEL=2 -P cmake/run.cmake\ngit status\n```\n\n"
        "```sh host=linux,macos\nQT_QPA_PLATFORM=offscreen ctest --preset tst\n```\n\n```text\nno build command here\n```\n";
    auto with = [&](const std::string& guide) {
        t.write(kGuide, guide);
        Context k;
        k.root = t.root();
        return runCaptured(&run, k);
    };
    auto replaced = [&](const std::string& from, const std::string& to) {
        std::string s = clean;
        const auto pos = s.find(from);
        return pos == std::string::npos ? s : s.replace(pos, from.size(), to);
    };
    const Outcome ok = with(clean);
    c.expect("clean", ok.exit == kExitOk && ok.contains("build guide commands: 2 blocks, 8 commands, 12 names checked; 0 defects"));
    const Outcome unknown = with(replaced("ctest --preset tst\n", "ctest --preset no-such-preset\n"));
    c.expect("unknown-preset", unknown.exit == kExitDefects &&
                                   unknown.contains("PRESET 'no-such-preset' is no test preset of CMakePresets.json (no such preset)"));
    const Outcome kind = with(replaced("cmake --preset cfg ", "cmake --preset bld "));
    c.expect("preset-of-another-kind", kind.exit == kExitDefects && kind.contains("(it is a build preset)"));
    const Outcome inComment = with(replaced("# or: cmake --preset cfg", "# or: cmake --preset gone"));
    c.expect("preset-in-comment", inComment.exit == kExitDefects && inComment.contains("PRESET 'gone'"));
    const Outcome target = with(replaced("--target app", "--target nope"));
    c.expect("unknown-target", target.exit == kExitDefects && target.contains("TARGET 'nope' is defined by no CMake file"));
    const Outcome script = with(replaced("-P cmake/run.cmake", "-P cmake/missing.cmake"));
    c.expect("missing-script", script.exit == kExitDefects && script.contains("SCRIPT 'cmake/missing.cmake' does not exist"));
    const Outcome option = with(replaced("-DLEVEL=2", "-DLEVLE=2"));
    c.expect("unread-script-option", option.exit == kExitDefects && option.contains("OPTION 'LEVLE' is read by no line of cmake/run.cmake"));
    const Outcome cacheOption = with(replaced("-DMY_OPTION=ON", "-DNOT_AN_OPTION=ON"));
    c.expect("unread-project-option", cacheOption.exit == kExitDefects && cacheOption.contains("OPTION 'NOT_AN_OPTION' is read by no CMake file"));
    const Outcome noHost = with(replaced("```powershell host=windows", "```powershell"));
    c.expect("missing-host", noHost.exit == kExitDefects && noHost.contains("HOST block with a build command has no host= tag"));
    const Outcome badHost = with(replaced("host=linux,macos", "host=linux,amiga"));
    c.expect("unknown-host", badHost.exit == kExitDefects && badHost.contains("HOST 'amiga' is not windows, linux or macos"));
    t.remove(kPresets);
    c.expect("presets-unreadable", with(clean).exit == kExitError);
    t.remove(kGuide);
    Context none;
    none.root = t.root();
    c.expect("guide-unreadable", runCaptured(&run, none).exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(build_guide_commands, "build-guide-commands",
              "MG-3784: the build guide's cmake, ctest and cpack commands name existing presets, targets, scripts and "
              "options, and every such block carries a host tag",
              run, selfTest);

}  // namespace mg::repo_check
