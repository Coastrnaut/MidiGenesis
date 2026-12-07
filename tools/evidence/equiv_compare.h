// `mg_evidence equiv compare` (MG-907): the Track C comparator of two run folders. Per file and per field (JSON path
// `$.key[3].key`), with the value-class tolerances of docs/lab/paper/v2/reproduction-rules.md section 2 decided by the
// last object key on the path (research D1-D2), run-specific fields excluded by name, the closed cause list, and the
// worst verdict winning: different > not_reproduced > within_tolerance > identical.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <set>
#include <string>
#include <vector>

namespace mgevidence {

struct CompareOptions {
    std::string inputClass = "D";      // D, S, P or I
    std::set<std::string> exclude;     // added to the default run-specific exclusions
    fs::path causesFile;               // empty: none
    fs::path root;                     // repository root for the refusal rules (default: current folder)
};

// The default run-specific field names (FR-003).
const std::set<std::string>& defaultExclusions();

// Compares the run folders; returns the mg.evidence.equiv.compare/1 object. `oldLabel`/`newLabel` are written as the
// folders (as given). Throws EvidenceError: 3 missing folder, 5 malformed causes file, 7 refused folder or a class I
// folder that holds a statistic.
mg::Json compareRunFolders(const fs::path& oldDir, const fs::path& newDir, const std::string& oldLabel,
                           const std::string& newLabel, const CompareOptions& opt);

}  // namespace mgevidence
