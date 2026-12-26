// The one check before mg_evidence removes a worktree of its own (MG-4730): cmake/worktree_cleanup.cmake -DCHECK_ONLY=ON.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace mgevidence {

// Empty: no song would be lost, the worktree may go. Otherwise why it must stay (songs that neither Git nor a backup has, a
// folder that may not be opened, or a check that couldn't run). The reasons are also printed to standard error. A refusal is
// a result of its own: not a failed step, and not to be tried again.
std::vector<std::string> worktreeKept(const std::filesystem::path& root, const std::filesystem::path& worktree);

}  // namespace mgevidence
