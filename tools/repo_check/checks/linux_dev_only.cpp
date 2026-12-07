// linux-dev-only (CTest governance.r7_linux_dev_only, MG-993, Round 7 L4): Linux CI and Linux tests use dev fixtures
// only; the run of record stays on Windows. A Linux job or test must never name the sealed evaluation set, its backup,
// the holdout fixtures or prompts, a registered-mode entry run or the private results repository.
//   mg_repo_check linux-dev-only [--root DIR] [--files FILE]
// Scanned: Linux workflows (.github/workflows/*.yml|*.yaml whose file name starts with `linux` or that have a
// `runs-on:` value containing `ubuntu` or `linux`; the whole file, comments included), the whole CMakePresets.json and
// every file under tests/r7/linux*. Without --files the root is walked (build, out and .claude below the root are
// pruned, so out/ is never entered). The guard applies unconditionally; lifting any part of it after the Windows run of
// record is a later explicit change (Track B runs by its runbook, outside CI).
// Defects (`DEFECT <file>:<line> Linux job or test names <what> ('<pattern>')`, exit 1). Exit 2 for an unreadable file.
#include <array>
#include <iostream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

struct Forbidden {
    const char* pattern;  // lower-case substring
    const char* what;
};

// Built from parts so this source file never holds the literal holdout folder name as one token.
const std::array<Forbidden, 7>& forbidden() {
    static const std::string holdout = std::string("r6-") + "holdout";
    static const std::array<Forbidden, 7> list = {{
        {holdout.c_str(), "the sealed evaluation set"},
        {"holdout-backup", "the sealed evaluation set's backup"},
        {"tests/fixtures/r6/holdout", "the holdout fixtures"},
        {"prompts/holdout.json", "the holdout prompts"},
        {"--bin-root", "a registered-mode entry run (bin root)"},
        {"--mode registered", "a registered-mode entry run (mode flag)"},
        {"midigenesis-out", "the private results repository"},
    }};
    return list;
}

bool startsWith(const std::string& s, std::string_view p) { return s.rfind(p, 0) == 0; }

bool endsWith(const std::string& s, std::string_view p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}

bool isLinuxWorkflow(const std::string& rel, const std::string& text) {
    const std::string base = rel.substr(rel.find_last_of('/') + 1);
    if (startsWith(asciiLower(base), "linux")) return true;
    for (const auto& line : splitLines(text)) {
        const std::string l = asciiLower(trim(line));
        const auto at = l.find("runs-on:");
        if (at == std::string::npos) continue;
        const std::string value = l.substr(at + 8);
        if (value.find("ubuntu") != std::string::npos || value.find("linux") != std::string::npos) return true;
    }
    return false;
}

int run(const Context& ctx) {
    Reporter rep;
    std::size_t scanned = 0, workflows = 0;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        const bool workflow = startsWith(rel, ".github/workflows/") && (endsWith(rel, ".yml") || endsWith(rel, ".yaml"));
        const bool presets = rel == "CMakePresets.json";
        const bool linuxTest = startsWith(rel, "tests/r7/linux");
        if (!workflow && !presets && !linuxTest) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            std::cout << "linux-dev-only: cannot read " << rel << "\n";
            return kExitError;
        }
        if (workflow) {
            if (!isLinuxWorkflow(rel, *text)) continue;
            ++workflows;
        }
        ++scanned;
        int lineNo = 0;
        for (const auto& line : splitLines(*text)) {
            ++lineNo;
            const std::string l = asciiLower(line);
            for (const auto& f : forbidden())
                if (l.find(f.pattern) != std::string::npos)
                    rep.defect(rel, lineNo, std::string("Linux job or test names ") + f.what + " ('" + f.pattern + "')");
        }
    }
    if (rep.count() == 0)
        std::cout << "linux dev only: OK files=" << scanned << " linux_workflows=" << workflows << "\n";
    return rep.finish();
}

// ---- self-test ----

const char* kCleanLinux =
    "name: linux-ci\njobs:\n  build:\n    runs-on: ubuntu-latest\n    steps:\n      - run: ctest --preset linux-gcc-release\n";
const char* kWindowsWithBinRoot =
    "name: windows\njobs:\n  build:\n    runs-on: windows-2022\n    steps:\n      - run: python run_experiment.py --bin-root x\n";

Outcome runTree(const std::vector<std::pair<std::string, std::string>>& files) {
    TempTree tree("linux_dev_only");
    tree.write("CMakePresets.json", "{\"version\": 6}\n");
    for (const auto& [rel, text] : files) tree.write(rel, text);
    Context k;
    k.root = tree.root();
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    const std::string holdout = std::string("out/r6-") + "holdout";
    {
        const auto o = runTree({{".github/workflows/ci.yml", kCleanLinux}, {".github/workflows/win.yml", kWindowsWithBinRoot},
                                {"tests/r7/linux_qt/a.cmake", "message(dev fixtures only)\n"}});
        c.expect("clean-tree-and-windows-workflow-pass", o.exit == kExitOk && o.contains("linux_workflows=1"),
                 "a clean Linux workflow passes; a Windows-only workflow is out of scope");
    }
    {
        const auto o = runTree({{".github/workflows/ci.yml",
                                 std::string(kCleanLinux) + "      - run: ls " + holdout + "\n"}});
        c.expect("holdout-in-linux-workflow-fails",
                 o.exit == kExitDefects && o.contains(".github/workflows/ci.yml:7 Linux job or test names the sealed evaluation set"));
    }
    {
        const auto o = runTree({{".github/workflows/linux-extra.yml",
                                 "jobs:\n  x:\n    runs-on: ${{ matrix.os }}\n    steps:\n      - run: python evidence.py run-all --bin-root b\n"}});
        c.expect("registered-run-in-linux-workflow-fails",
                 o.exit == kExitDefects && o.contains("a registered-mode entry run (bin root)"),
                 "a workflow named linux* is a Linux workflow whatever its runner expression");
    }
    {
        const auto o = runTree({{"tests/r7/linux_qt/b.cmake", "set(P docs/lab/engineering/protocol/prompts/holdout.json)\n"}});
        c.expect("holdout-prompts-in-linux-test-fails", o.exit == kExitDefects && o.contains("the holdout prompts"));
    }
    {
        TempTree tree("linux_dev_only_presets");
        tree.write("CMakePresets.json", "{\"version\": 6, \"x\": \"git clone MidiGenesis-out\"}\n");
        Context k;
        k.root = tree.root();
        const auto o = runCaptured(&run, k);
        c.expect("private-results-repo-in-presets-fails",
                 o.exit == kExitDefects && o.contains("CMakePresets.json:1 Linux job or test names the private results repository"));
    }
}

}  // namespace

MG_REPO_CHECK(linux_dev_only, "linux-dev-only",
              "MG-993: Linux jobs and tests never name registered inputs, the sealed set or a registered entry run", run,
              selfTest);

}  // namespace mg::repo_check
