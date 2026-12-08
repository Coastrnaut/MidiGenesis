// The reproducibility lint seam of `mg_evidence op freeze` (MG-959; studio.py lint_experiment). The lint reports and
// never refuses: its findings ([{rule, file, line}]) go into prereg.lock.json. Lead decision 2026-12-07 (round7-plan.md
// section 11.1, cycle-time rule 7): the scanner (tokenizer, shape helpers, the five rules, the repository domain) is
// plan sub-id MG-959b; until it lands this seam reports no findings, MG-959's tests use lint-free drafts only, and
// MG-959 is recorded only on a gate that holds both parts.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <string>
#include <vector>

namespace mgevidence::op {

inline mg::Json lintExperiment(const fs::path& /*folder*/, const fs::path& /*root*/,
                               const std::vector<std::string>& /*listedFixtures*/) {
    return mg::Json::array();
}

}  // namespace mgevidence::op
