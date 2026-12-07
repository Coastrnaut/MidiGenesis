// The Paper v2 claim table (MG-911, Round 7 G2): evidence.py claims holm / table (MG-820) in C++. `claims holm`
// adjusts each claim family once over its preregistered members (Holm from mg_core, unrun members counted with p = 1
// and named) and once across all registered primaries; `claims table` gives every inventory reason its before and
// after status by the frozen claim-table rules. Result files, the rules, frozen.json and the multiplicity registry
// are only read.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <string>

namespace mgevidence {

inline constexpr const char* kFamilySchema = "midigenesis.r6.family_table.v1";
inline constexpr const char* kClaimSchema = "midigenesis.r6.claim_table.v1";
inline constexpr const char* kInventoryFile = "docs/lab/round6/inventory.md";
inline constexpr const char* kEvidenceRelease = "docs/lab/engineering/rounds/round6/evidence-release";

mg::Json familyTable(const fs::path& root);
mg::Json claimTable(const fs::path& root, const mg::Json& familyTable);
std::string claimTableMd(const mg::Json& table);

}  // namespace mgevidence
