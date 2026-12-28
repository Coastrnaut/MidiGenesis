// temp-cleanup (CTest governance.temp_cleanup / governance.temp_cleanup_selftest; chore C11, 2026-12-06). %TEMP% had
// about 200,000 MidiGenesis test leftovers (tens of GB): folders made by tests, drivers and harnesses that were not
// removed when the test ended, or whose removal silently failed. This check flags temporary-folder creation without a
// removal path in the test code, so new leaks are caught before they land.
//
//   mg_repo_check temp-cleanup [--root DIR] [--files FILE] [--self-test]
//
// Guarded files: tests/** and tools/** (C++ sources and headers, Python, CMake) and the top-level cmake/*.cmake.
// scripts/experiments/** is out of scope: frozen experiment code under the freeze manifest (a change re-freezes
// entries); its analyses remove their own folders.
// Rules (comment lines are never scanned):
//   cpp-no-cleanup     a C++ file uses temp_directory_path but has no removal: remove_all, remove(, cleanupTemp,
//                      ScopedTempDir, TempGuard or TempTree (tests/support/mg_temp_dir.h, tools/repo_check TempTree);
//   qt-kept            QTemporaryDir set not to remove itself (setAutoRemove with false);
//   py-no-cleanup      a Python file calls tempfile.mkdtemp but never removes a tree (cleanup_temp, remove_tree,
//                      rmtree; TemporaryDirectory removes itself and is not flagged);
//   py-silent-removal  a Python file that calls mkdtemp removes with rmtree(..., ignore_errors=True) (or the
//                      positional form addCleanup(shutil.rmtree, tmp, True)), which silently
//                      leaves a folder holding a read-only file (git objects); use tests/r6/runner/tmpclean.py;
//   cmake-no-cleanup   a CMake file uses $ENV{TEMP}, $ENV{TMP} or $ENV{TMPDIR} but never removes (file(REMOVE...)).
// Output: ALLOWED lines (with the entry reason), then "temp cleanup: OK (<n> files, <a> allowlisted hits)" (exit 0);
// one "DEFECT <file>:<line> [<rule>] <text>" line per hit outside the allowlist and per stale entry (exit 1); exit 2
// when a guarded file cannot be read. Read-only, offline, no process start.
// Conventions: docs/guides/build.md#tests-under-load.
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
bool endsWith(std::string_view s, std::string_view p) { return s.size() >= p.size() && s.substr(s.size() - p.size()) == p; }
bool has(std::string_view s, std::string_view p) { return s.find(p) != std::string_view::npos; }

// The QTemporaryDir call that keeps its folder, split so this file holds no such call itself.
const std::string kKeepQt = std::string("setAutoRemove") + "(false)";

enum class Lang { None, Cpp, Python, CMake };

Lang guardedLang(const std::string& rel) {
    const bool cmakeTop = startsWith(rel, "cmake/") && rel.find('/', 6) == std::string::npos;
    if (!startsWith(rel, "tests/") && !startsWith(rel, "tools/") && !cmakeTop) return Lang::None;
    const std::string low = asciiLower(rel);
    if (endsWith(low, ".cmake") || endsWith(low, "/cmakelists.txt")) return Lang::CMake;
    if (cmakeTop) return Lang::None;
    if (endsWith(low, ".py")) return Lang::Python;
    for (const char* e : {".cpp", ".cc", ".cxx", ".h", ".hpp"})
        if (endsWith(low, e)) return Lang::Cpp;
    return Lang::None;
}

struct AllowEntry {
    std::string file;
    std::string rule;
    std::string reason;
};

// Lead decisions (chore C11, reversible). Keep this list short; an entry whose file no longer has the hit is stale.
const std::vector<AllowEntry>& realAllowlist() {
    static const std::vector<AllowEntry> list = {
        {"tests/ledger_cpp/cases/record/09-record-manifest-outside.cmake", "cmake-no-cleanup",
         "one fixed-name file (mg838-outside-manifest.json) outside the repository by design, overwritten by every run; "
         "it never accumulates"},
        {"tests/support/mg_test_runner_main.cpp", "cpp-no-cleanup",
         "the documents folder of a Qt test program lies in the run's own temporary folder, which RunTemp "
         "(tests/support/mg_temp_root.h) removes at the end"},
    };
    return list;
}

struct Hit {
    std::string file;
    int line = 0;
    std::string rule;
    std::string text;
};

bool commentLine(Lang lang, std::string_view line) {
    const std::string t = trim(line);
    if (lang == Lang::Cpp) return startsWith(t, "//") || startsWith(t, "*") || startsWith(t, "/*");
    return startsWith(t, "#");
}

void scanFile(const std::string& rel, Lang lang, const std::string& text, std::vector<Hit>& hits) {
    const auto lines = splitLines(text);
    std::string code;  // the file without its comment lines
    for (const auto& l : lines)
        if (!commentLine(lang, l)) code += l + "\n";
    auto firstLine = [&](std::string_view needle) {
        for (std::size_t i = 0; i < lines.size(); ++i)
            if (!commentLine(lang, lines[i]) && has(lines[i], needle)) return static_cast<int>(i + 1);
        return 1;
    };
    if (lang == Lang::Cpp) {
        if (has(code, "temp_directory_path") &&
            !(has(code, "remove_all") || has(code, "remove(") || has(code, "cleanupTemp") || has(code, "ScopedTempDir") ||
              has(code, "TempGuard") || has(code, "TempTree")))
            hits.push_back({rel, firstLine("temp_directory_path"), "cpp-no-cleanup", "temp_directory_path"});
        if (has(code, kKeepQt)) hits.push_back({rel, firstLine(kKeepQt), "qt-kept", kKeepQt});
    } else if (lang == Lang::Python) {
        // mkdtemp(..., dir=<folder>) makes its folder inside a folder the test owns (its build-tree work folder), not
        // in %TEMP%: only a call without dir= needs its own removal.
        int inTemp = 0;
        for (std::size_t i = 0; i < lines.size() && !inTemp; ++i)
            if (!commentLine(lang, lines[i]) && has(lines[i], "mkdtemp(") && !has(lines[i], "dir=")) inTemp = int(i + 1);
        if (has(code, "mkdtemp(")) {
            // cleanup_temp / remove_tree also count when passed as a callable (addCleanup(cleanup_temp, tmp)).
            if (inTemp && !(has(code, "cleanup_temp") || has(code, "remove_tree") || has(code, "rmtree(") ||
                            has(code, "rmtree, ")))
                hits.push_back({rel, inTemp, "py-no-cleanup", "mkdtemp"});
            for (std::size_t i = 0; i < lines.size(); ++i)
                if (!commentLine(lang, lines[i]) &&
                    ((has(lines[i], "rmtree(") && has(lines[i], "ignore_errors=True")) ||
                     (has(lines[i], "rmtree, ") && has(lines[i], ", True)"))))  // addCleanup(shutil.rmtree, tmp, True)
                    hits.push_back({rel, static_cast<int>(i + 1), "py-silent-removal", "rmtree(..., ignore_errors=True)"});
        }
    } else if (lang == Lang::CMake) {
        for (const char* v : {"$ENV{TEMP}", "$ENV{TMP}", "$ENV{TMPDIR}"}) {
            if (has(code, v) && !has(code, "file(REMOVE")) {
                hits.push_back({rel, firstLine(v), "cmake-no-cleanup", v});
                break;
            }
        }
    }
}

using Reader = std::function<std::optional<std::string>(const std::string& rel)>;

struct Scan {
    int exit = kExitOk;
    std::vector<std::string> lines;
};

Scan scanTree(const std::vector<std::string>& files, const Reader& read, const std::vector<AllowEntry>& allow) {
    Scan r;
    std::vector<Hit> hits;
    std::size_t guarded = 0;
    for (const auto& rel : files) {
        const Lang lang = guardedLang(rel);
        if (lang == Lang::None) continue;
        ++guarded;
        const auto text = read(rel);
        if (!text) {
            r.lines = {"temp-cleanup: cannot read " + rel};
            r.exit = kExitError;
            return r;
        }
        scanFile(rel, lang, *text, hits);
    }
    std::vector<bool> used(allow.size(), false);
    std::vector<std::string> defects, allowed;
    for (const auto& h : hits) {
        bool ok = false;
        for (std::size_t k = 0; k < allow.size() && !ok; ++k) {
            if (allow[k].file == h.file && allow[k].rule == h.rule) {
                used[k] = ok = true;
                allowed.push_back("ALLOWED " + h.file + ":" + std::to_string(h.line) + " [" + h.rule + "] " + h.text + " (" +
                                  allow[k].reason + ")");
            }
        }
        if (!ok) defects.push_back("DEFECT " + h.file + ":" + std::to_string(h.line) + " [" + h.rule + "] " + h.text);
    }
    for (std::size_t k = 0; k < allow.size(); ++k)
        if (!used[k]) defects.push_back("DEFECT " + allow[k].file + ":1 stale allowlist entry (" + allow[k].rule + ")");
    if (!defects.empty()) {
        r.lines = defects;
        r.exit = kExitDefects;
        return r;
    }
    r.lines = allowed;
    r.lines.push_back("temp cleanup: OK (" + std::to_string(guarded) + " files, " + std::to_string(allowed.size()) +
                      " allowlisted hits)");
    return r;
}

int run(const Context& ctx) {
    const auto files = listFiles(ctx.root, ctx.files);
    const Reader read = [&](const std::string& rel) { return readText(ctx.root / pathFromUtf8(rel)); };
    const Scan s = scanTree(files, read, realAllowlist());
    for (const auto& l : s.lines) std::cout << l << "\n";
    return s.exit;
}

// ---------------------------------------------------------------------------------------------------------------
// planted cases

Scan plantScan(const std::map<std::string, std::string>& tree, const std::vector<AllowEntry>& allow = {}) {
    std::vector<std::string> files;
    for (const auto& [k, v] : tree) files.push_back(k);
    const Reader read = [&](const std::string& rel) -> std::optional<std::string> {
        const auto it = tree.find(rel);
        if (it == tree.end() || it->second == "\x01unreadable") return std::nullopt;
        return it->second;
    };
    return scanTree(files, read, allow);
}

bool hasLine(const Scan& s, std::string_view needle) {
    return std::any_of(s.lines.begin(), s.lines.end(), [&](const std::string& l) { return has(l, needle); });
}

std::size_t defectCount(const Scan& s) {
    return static_cast<std::size_t>(
        std::count_if(s.lines.begin(), s.lines.end(), [](const std::string& l) { return startsWith(l, "DEFECT "); }));
}

void selfTest(Cases& c, const Context&) {
    // Needles are split so this file itself holds none of the flagged texts.
    const std::string tdp = std::string("temp_directory") + "_path()";
    const std::string keepQt = std::string("setAutoRemove") + "(false)";
    const std::string mkd = std::string("tempfile.mk") + "dtemp(";
    const std::string envTemp = std::string("$ENV") + "{TEMP}";
    struct HitCase {
        std::string name, file, text, needle;
    };
    const std::vector<HitCase> hitCases = {
        {"cpp-no-cleanup", "tests/x/a_check.cpp",
         "int f() {\n  auto d = fs::" + tdp + " / \"mg_x\";\n  fs::create_directories(d);\n  return 0;\n}\n",
         "DEFECT tests/x/a_check.cpp:2 [cpp-no-cleanup] temp_directory_path"},
        {"qt-kept", "tests/gui/t.cpp", "void f() {\n  QTemporaryDir d;\n  d." + keepQt + ";\n}\n",
         "DEFECT tests/gui/t.cpp:3 [qt-kept] " + keepQt},
        {"py-no-cleanup", "tests/r6/x/test_x.py", "import tempfile\ntmp = " + mkd + "prefix=\"mg-x-\")\nprint(tmp)\n",
         "DEFECT tests/r6/x/test_x.py:2 [py-no-cleanup] mkdtemp"},
        {"py-silent-removal", "tools/x/h.py",
         "import shutil, tempfile\ntmp = " + mkd + ")\ntry:\n    pass\nfinally:\n    shutil.rmtree(tmp, ignore_errors=True)\n",
         "DEFECT tools/x/h.py:6 [py-silent-removal] rmtree(..., ignore_errors=True)"},
        {"py-silent-removal/positional", "tests/x/test_h.py",
         "import shutil, tempfile\ntmp = " + mkd + ")\nself.addCleanup(shutil.rmtree, tmp, True)\n",
         "DEFECT tests/x/test_h.py:3 [py-silent-removal] rmtree(..., ignore_errors=True)"},
        {"cmake-no-cleanup", "tests/x/driver.cmake", "set(t \"" + envTemp + "/mg_x\")\nfile(MAKE_DIRECTORY \"${t}\")\n",
         "DEFECT tests/x/driver.cmake:1 [cmake-no-cleanup] $ENV{TEMP}"},
    };
    for (const auto& h : hitCases) {
        const Scan s = plantScan({{h.file, h.text}});
        c.expect(h.name, s.exit == kExitDefects && hasLine(s, h.needle) && defectCount(s) == 1, "expected exactly: " + h.needle);
    }
    // Non-hits: every removal path, comment lines, TemporaryDirectory, files outside the guarded area.
    {
        const Scan s = plantScan({
            {"tests/x/ok1.cpp", "auto d = fs::" + tdp + " / \"mg\";\nfs::remove_all(d, ec);\n"},
            {"tests/x/ok2.cpp", "mgtest::ScopedTempDir t(\"mg_\");\n// fs::" + tdp + " in a comment\n"},
            {"tests/x/ok3.cpp", "// " + keepQt + " only in a comment\n"},
            {"tests/x/ok4.py", "tmp = " + mkd + ")\ncleanup_temp(tmp)\n"},
            {"tests/x/ok5.py", "import tempfile\nwith tempfile.TemporaryDirectory() as d:\n    pass\n"},
            {"tests/x/ok6.py", "# shutil.rmtree(x, ignore_errors=True)\nshutil.rmtree(work, ignore_errors=True)\n"},
            {"tests/x/ok7.cmake", "set(t \"" + envTemp + "/mg\")\nfile(REMOVE_RECURSE \"${t}\")\n"},
            {"tests/x/ok8.cpp", "const auto d = fs::" + tdp + " / \"mg_x\";\nconst mgtest::TempGuard g(d);\n"},
            {"src/x/product.cpp", "auto d = fs::" + tdp + ";\n"},
            {"scripts/experiments/e99/analysis.py", "tmp = " + mkd + ")\n"},
        });
        c.expect("non-hits", s.exit == kExitOk && hasLine(s, "temp cleanup: OK (8 files, 0 allowlisted hits)"),
                 "removal paths (TempGuard included), comments, TemporaryDirectory and unguarded files are not flagged");
    }
    // Allowlist: an entry allows its hit; a stale entry is a defect.
    {
        const std::vector<AllowEntry> allow = {{"tests/x/driver.cmake", "cmake-no-cleanup", "planted reason"}};
        const Scan s = plantScan({{"tests/x/driver.cmake", "set(t \"" + envTemp + "\")\n"}}, allow);
        c.expect("allowed", s.exit == kExitOk && hasLine(s, "ALLOWED tests/x/driver.cmake:1 [cmake-no-cleanup]"));
        const Scan st = plantScan({{"tests/x/driver.cmake", "message(hi)\n"}}, allow);
        c.expect("stale-entry", st.exit == kExitDefects && hasLine(st, "stale allowlist entry (cmake-no-cleanup)"));
    }
    {
        const Scan s = plantScan({{"tests/x/u.py", "\x01unreadable"}});
        c.expect("unreadable", s.exit == kExitError && hasLine(s, "temp-cleanup: cannot read tests/x/u.py"));
    }
    // End to end through the real run function on a scratch tree.
    {
        TempTree t("temp_cleanup");
        t.write("tests/x/leak_check.cpp", "auto d = fs::" + tdp + ";\n");
        Context k;
        k.root = t.root();
        const auto o = runCaptured(&run, k);
        c.expect("end-to-end", o.exit == kExitDefects && o.contains("DEFECT tests/x/leak_check.cpp:1 [cpp-no-cleanup]"),
                 "the run function reports planted hits from files on disk");
    }
}

}  // namespace
}  // namespace mg::repo_check

MG_REPO_CHECK(temp_cleanup, "temp-cleanup",
              "chore C11: tests, drivers and harnesses remove the temporary folders they make (no silent leftovers in %TEMP%)",
              mg::repo_check::run, mg::repo_check::selfTest);
