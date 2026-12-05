// Shared pieces of the premerge_check.py port (MG-840, R6-264). The frozen-spec findings live in commands.cpp since
// MG-838 (`lint` runs them on HEAD); `mg_ledger premerge` (premerge.cpp) runs them on any --rev with --all/--from.
// Names follow premerge_check.py (git, resolve, wording_ok, frozen_findings, UsageError).
#pragma once

#include "json.h"

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace mgledger {

// (code, id, path, detail) of premerge_check.py
struct PremergeFinding {
    std::string code, id, path, detail;
};

// premerge_check.UsageError: the command prints `premerge_check: ERROR <text>` on stderr and exits 2.
struct PremergeUsageError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// premerge_check.git(check=True): stdout decoded as UTF-8 with errors="replace" (universal newlines), not stripped.
// A non-zero exit throws PremergeUsageError("git <first three args> failed") (git's stderr is not captured, plan A4).
std::string premergeGit(const std::filesystem::path& repo, const std::vector<std::string>& args,
                        const std::optional<std::string>& stdinText = std::nullopt);
// premerge_check.resolve(): full commit id of ref^{commit}; PremergeUsageError("unknown revision <ref>") otherwise.
std::string premergeResolve(const std::filesystem::path& repo, const std::string& ref);
// premerge_check.wording_ok(f, rel, blob)
bool premergeWordingOk(const Value& f, const std::string& rel, const std::optional<std::string>& blob);
// premerge_check.frozen_findings(repo, rev, led, frm, all_)
std::vector<PremergeFinding> premergeFrozenFindings(const std::filesystem::path& repo, const std::string& rev,
                                                    const Value& led, long long frm, bool all);

}  // namespace mgledger
