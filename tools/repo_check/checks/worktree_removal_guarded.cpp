// worktree-removal-guarded (CTest governance.worktree_removal_guarded; MG-4730): nothing new under cmake/, tools/ or scripts/
// removes a worktree, or a whole folder in a file that deals with worktrees, before somebody has looked at it.
//
//   mg_repo_check worktree-removal-guarded [--root DIR] [--files FILE] [--self-test]
//
// Why: `git worktree remove --force` deletes songs that nobody has saved, and says nothing. The safe way is
// cmake/worktree_cleanup.cmake; with -DCHECK_ONLY=ON it only answers. Two kinds of lines count, comments don't:
//   - one that runs git's `worktree remove`, in any file;
//   - one that deletes a whole folder (file(REMOVE_RECURSE), remove_all, rmtree), in a file that has the word worktree.
// kReviewed below says how many such lines each file may have and why they are safe. More or fewer lines, or a file that
// isn't listed, is a defect. To add one: let it ask the check first, then change the table with the reason.
// Output: DEFECT lines, or `worktree removal guarded: OK, N lines in M files`. Exit 0 or 1. Read-only, offline.
#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

struct Reviewed {
    std::string path;
    int lines;
    std::string why;
};

const std::vector<Reviewed> kReviewed = {
    {"cmake/gate.cmake", 6, "old test folders in the temporary folder, and the gate's own scratch and stage folders"},
    {"cmake/gate_family_parity.cmake", 2, "its own temporary folder"},
    {"cmake/golden_compare.cmake", 1, "its own work folder"},
    {"cmake/idle_builds.cmake", 2, "build trees, after the look for songs made by hand"},
    {"cmake/release_regression.cmake", 3, "its own temporary folders"},
    {"cmake/worktree_cleanup.cmake", 2, "the check itself: its temporary folder, and the removal after a safe answer"},
    {"scripts/experiments/e26/analysis.py", 3, "asks worktree_kept first; a copy of the control files"},
    {"scripts/experiments/evidence.py", 5, "asks worktree_kept first; its own build trees and temporary folder"},
    {"tools/evidence/bundle.cpp", 1, "removes nothing: a line of the clean-room report that says whether the worktree went"},
    {"tools/evidence/cleanroom.cpp", 2, "asks worktreeKept first"},
    {"tools/evidence/entries/e26.cpp", 1, "removes nothing: the text of deviation D4, which lists the steps of arm B"},
    {"tools/evidence/equiv_run.cpp", 3, "asks worktreeKept first; the scripts folder that it replaces before the run"},
    {"tools/repo_check/checks/qt_free_core.cpp", 1, "its own copies of the source tree"},
    {"tools/repo_check/helpers/selftest.cpp", 3, "the temporary folders of self-tests"},
};

bool has(const std::string& line, const char* what) { return line.find(what) != std::string::npos; }

// The lines of one file that count, as line numbers from 1.
std::vector<int> removals(const std::string& text) {
    const bool worktrees = asciiLower(text).find("worktree") != std::string::npos;
    std::vector<int> found;
    int n = 0;
    for (const auto& line : splitLines(text)) {
        ++n;
        const auto at = line.find_first_not_of(" \t");
        if (at == std::string::npos || line[at] == '#' || line.compare(at, 2, "//") == 0) continue;
        const bool gitRemoves = has(line, "worktree remove") || has(line, "\"worktree\", \"remove\"");
        const bool folder = has(line, "REMOVE_RECURSE") || has(line, "remove_all(") || has(line, "rmtree(");
        if (gitRemoves || (worktrees && folder)) found.push_back(n);
    }
    return found;
}

int check(const Context& ctx, const std::vector<Reviewed>& reviewed) {
    const std::string self = "tools/repo_check/checks/worktree_removal_guarded.cpp";  // its table and planted lines
    std::map<std::string, std::vector<int>> found;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        const bool below = rel.rfind("cmake/", 0) == 0 || rel.rfind("tools/", 0) == 0 || rel.rfind("scripts/", 0) == 0;
        const std::string ending = pySuffix(rel);
        const bool code = ending == ".cmake" || ending == ".cpp" || ending == ".h" || ending == ".py" || ending == ".txt" ||
                          ending == ".ps1" || ending == ".sh" || ending == ".cmd" || ending == ".in" || ending == ".lua";
        if (!below || !code || rel == self) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) continue;
        const auto lines = removals(*text);
        if (!lines.empty()) found[rel] = lines;
    }
    Reporter rep;
    std::size_t total = 0;
    for (const auto& r : reviewed) {
        const auto it = found.find(r.path);
        const int now = it == found.end() ? 0 : static_cast<int>(it->second.size());
        total += static_cast<std::size_t>(now);
        if (now == r.lines) continue;
        std::string at;
        if (it != found.end())
            for (const int n : it->second) at += (at.empty() ? " (lines " : ", ") + std::to_string(n);
        rep.defect(r.path, it == found.end() ? 0 : it->second.back(),
                   std::to_string(now) + " lines remove a worktree or a whole folder" + (at.empty() ? "" : at + ")") + ", " +
                       std::to_string(r.lines) + " are reviewed; ask cmake/worktree_cleanup.cmake -DCHECK_ONLY=ON before a "
                       "worktree goes, then change the table in " + self);
    }
    for (const auto& [rel, lines] : found)
        if (std::none_of(reviewed.begin(), reviewed.end(), [&r = rel](const Reviewed& v) { return v.path == r; }))
            rep.defect(rel, lines.front(),
                       "removes a worktree or a whole folder and isn't reviewed; ask cmake/worktree_cleanup.cmake "
                       "-DCHECK_ONLY=ON before a worktree goes, then add the file to the table in " + self);
    if (rep.count() == 0)
        std::cout << "worktree removal guarded: OK, " << total << " lines in " << reviewed.size() << " files\n";
    return rep.finish();
}

int run(const Context& ctx) { return check(ctx, kReviewed); }

int runPlanted(const Context& ctx) {
    return check(ctx, {{"cmake/a.cmake", 1, "planted"}, {"tools/b.cpp", 1, "planted"}});
}

void selfTest(Cases& c, const Context&) {
    TempTree t("worktree_removal");
    const std::string a = "# git worktree remove is only named here\nfile(REMOVE_RECURSE \"${x}\")\n";
    const std::string b = "// fs::remove_all(p) of a worktree\nrun({\"worktree\", \"remove\", \"--force\"});\n";
    t.write("cmake/a.cmake", a);
    t.write("tools/b.cpp", b);
    t.write("tools/other.cpp", "fs::remove_all(dir);\n");       // says nothing of worktrees
    t.write("src/c.cpp", "// worktree\nfs::remove_all(dir);\n");  // not a place that is looked at
    t.write("tools/list.json", "git worktree remove\n");
    Context k;
    k.root = t.root();
    const auto ok = runCaptured(&runPlanted, k);
    c.expect("reviewed", ok.exit == kExitOk && ok.contains("worktree removal guarded: OK, 2 lines in 2 files"));
    t.write("scripts/new.py", "subprocess.run([\"git\", \"worktree\", \"remove\", \"--force\", p])\n");
    const auto fresh = runCaptured(&runPlanted, k);
    c.expect("new-file", fresh.exit == kExitDefects && fresh.contains("scripts/new.py:1 ") && fresh.contains("isn't reviewed"));
    t.remove("scripts/new.py");
    t.write("cmake/a.cmake", a + "execute_process(COMMAND git worktree remove --force ${x})\n");
    const auto more = runCaptured(&runPlanted, k);
    c.expect("new-line", more.exit == kExitDefects && more.contains("cmake/a.cmake:3 2 lines remove") && more.contains("1 are reviewed"));
    t.write("cmake/a.cmake", "# nothing left\n");
    c.expect("line-gone", runCaptured(&runPlanted, k).exit == kExitDefects, "a stale row is a defect too");
}

}  // namespace

MG_REPO_CHECK(worktree_removal_guarded, "worktree-removal-guarded",
              "no new line under cmake/, tools/ or scripts/ removes a worktree without the check for songs", run, selfTest);

}  // namespace mg::repo_check
