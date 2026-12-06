// MG-840 (R6-264): ports of scripts/round6_bootstrap.py (`mg_ledger round bootstrap ...`, `mg_ledger round amend ...`)
// and of `ledger.py amend-round6` (`mg_ledger amend-round6 ...`). The bootstrap dry runs call the extend and the
// amend-round6 cores in process instead of starting Python.
#pragma once

#include "ledger.h"

#include <filesystem>
#include <optional>
#include <string>
#include <utility>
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

// MG-867 (R6-291): facade over the round6_bootstrap ports for the Round 6 migration audit (mg_repo_check
// round6-migration). Python names in brackets.
struct R6Amendment {
    std::string name, date, provenance;
    std::vector<std::pair<std::string, std::string>> pairs;  // R6 id -> MG id ("map")
    std::vector<std::string> mgOnly;  // MG-870: the MG ids of an engineering amendment (no R6 ids, no pairs)
};
struct R6Scope {
    std::vector<std::string> appliedNames;  // applied_amendments(id_map) names, in order
    std::vector<R6Amendment> resolved;      // resolve_amendments(proposal, applied)
    std::vector<std::string> errors;        // both functions' refusals
};
R6Scope round6Scope(const Value& idMap, const Value& proposal);
struct R6Render {
    std::string section;  // render_section(es, amendment_intros(resolved, proposal)); empty when errors
    size_t entries = 0;
    std::vector<std::string> deferred, errors;  // prepare_amended deferred notes; scope plus prepare refusals
};
R6Render round6RenderAmended(const std::filesystem::path& root, const Value& proposal, const Value& idMap);
// amended_id_map(id_map, proposal, applied)
Value round6AmendedIdMap(const std::filesystem::path& root, const Value& idMap, const Value& proposal,
                         const std::vector<std::string>& appliedNames);

}  // namespace mgledger
