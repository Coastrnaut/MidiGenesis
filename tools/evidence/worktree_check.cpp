// Contract: specs/4730-mg-4730-unindexed-songs-block-worktree-removal/contracts/guard.md. There is no backup folder here, so
// each song that isn't in Git keeps the worktree. The script comes from the driving checkout, mg_repo_check from the folder of
// this program; when either is missing the worktree stays.
#include "worktree_check.h"

#include "canonjson.h"
#include "experiments.h"
#include "proc.h"

#include <iostream>
#include <system_error>

namespace mgevidence {

std::vector<std::string> worktreeKept(const std::filesystem::path& root, const std::filesystem::path& worktree) {
    namespace fs = std::filesystem;
    std::vector<std::string> lines;
    std::error_code ec;
    const fs::path script = root / "cmake" / "worktree_cleanup.cmake";
    const fs::path check = exePath(programDir(), "mg_repo_check");
    if (!fs::is_regular_file(script, ec)) {
        lines.push_back("REFUSED check_failed (cmake/worktree_cleanup.cmake is missing)");
    } else if (!fs::is_regular_file(check, ec)) {
        lines.push_back("REFUSED check_failed (mg_repo_check is missing beside mg_evidence)");
    } else {
        const ProcResult r = runProgram("cmake", {"-DCHECK_ONLY=ON", "-DWORKTREE=" + pathToUtf8(worktree),
                                                  "-DCHECK=" + pathToUtf8(check), "-P", pathToUtf8(script)}, root);
        if (r.rc == 0) return {};
        std::string line;
        for (const char c : r.err + r.out + "\n") {
            if (c != '\n') {
                if (c != '\r') line += c;
                continue;
            }
            if (!line.empty()) lines.push_back(line);
            line.clear();
        }
        if (lines.empty()) lines.push_back("REFUSED check_failed (cmake: " + std::to_string(r.rc) + ")");
    }
    std::cerr << "worktree kept: " << pathToUtf8(worktree) << "\n";
    for (const auto& l : lines) std::cerr << "  " << l << "\n";
    return lines;
}

}  // namespace mgevidence
