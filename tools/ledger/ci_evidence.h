// Port of scripts/ci_evidence.py (MG-839, R6-263): `ci-evidence record --run ID --commit SHA --from-json FILE
// [--out DIR]`. Offline: it reads the run the owner exported with `gh run view ID --json ...`; it never starts gh or
// any network client. Same refusals, messages and exit codes; `recorded_by` names `mg_ledger ci-evidence`.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace mgledger {

int cmdCiEvidence(const std::filesystem::path& repo, const std::vector<std::string>& args);

}  // namespace mgledger
