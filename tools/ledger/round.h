// MG-840 (R6-264): ports of scripts/round6_bootstrap.py (`mg_ledger round bootstrap ...`, `mg_ledger round amend ...`)
// and of `ledger.py amend-round6` (`mg_ledger amend-round6 ...`). The bootstrap dry runs call the extend and the
// amend-round6 cores in process instead of starting Python.
#pragma once

#include "ledger.h"

#include <optional>
#include <string>
#include <vector>

namespace mgledger {

struct AmendRound6Args {
    std::optional<std::string> amendment, idMap, manifest;
    bool dryRun = false, writeManifest = false, checkManifest = false;
};

// cmd_amend_round6(a) of ledger.py: the lines it prints go to `lines` (one entry per print()); returns the exit code.
// Throws PythonError where ledger.py raises (lines printed before stay in `lines`).
int amendRound6Core(const Paths& paths, const AmendRound6Args& a, std::vector<std::string>& lines);

// `python -I scripts/ledger.py validate` output on `paths` (stdout + stderr, stripped) and its exit code.
std::pair<int, std::string> validateText(const Paths& paths);

}  // namespace mgledger
