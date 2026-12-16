// Registered-input refusals shared by the mg_evidence commands that read run folders or start runners (MG-907; MG-908
// selfcheck and later G2 commands reuse them). Equivalence-checklist 1.3 and 5.5: inputs are development, synthetic,
// planted or mock only. A path is refused by its components alone (lexically, after making it absolute): nothing at
// or below a refused location is ever listed, opened or stat'ed here.
#pragma once

#include "files.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence {

struct Refusal {
    std::string code;     // evidence.refused.<rule>
    std::string message;  // names the rule and the argument position, never the refused location's contents
};

// The refusal for `p` (given as argument `position`, e.g. "--input 2"), or nullopt. Refused: any component
// `r6-holdout` (out/r6-holdout), any component `MidiGenesis-holdout-backup`, tests/fixtures/r6/holdout (sealed hash)
// and tests/fixtures/r6/main (the registered R6-004 set); also a folder that contains one of those under `root`
// (walking it would reach them). Components compare case-insensitively.
std::optional<Refusal> refusedPath(const fs::path& p, const fs::path& root, const std::string& position);

// True when a directory entry name must never be descended into by a walk (the same component rules).
bool refusedComponent(const std::string& name);

// True when "holdout" stands anywhere in the path, in any letter case (MG-1506). Wider than the rules above: commands that
// walk folders given by a person leave every such file and folder alone.
bool hasSealedName(const std::string& path);

// The fixture manifest's registered run seeds (tests/fixtures/r6/manifest.json `run_seeds`). `source` receives
// "manifest" or "missing" (no file: empty list) or "unreadable".
std::vector<std::int64_t> registeredSeeds(const fs::path& root, std::string* source);

}  // namespace mgevidence
