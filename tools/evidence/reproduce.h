// `mg_evidence reproduce` (MG-954): the pieces of reproduce.cpp the reproduction-rules track layer
// (reproduce_track.cpp, MG-954 Part 2) reuses. See reproduce.cpp.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <string>
#include <vector>

namespace mgevidence {

inline constexpr const char* kReproduceResults = "docs/lab/engineering/rounds/round6/results";

// evidence.py reproduce: the report (midigenesis.r6.reproduce.v1). passThrough goes to the run-all child.
mg::Json reproduceRun(const fs::path& root, const fs::path& build, const fs::path& out,
                      const std::vector<std::string>& passThrough);

// The entry ids in the experiments file's order (freeze.load's dict order: first appearance).
std::vector<std::string> reproduceEntryOrder(const fs::path& root);

// The exact differences of evidence.py's Compare walker between two JSON values at `where` (timing and volatile
// values are left out, as in the report).
mg::Json reproduceJsonDiffs(const std::string& where, const mg::Json& committed, const mg::Json& rebuilt);

}  // namespace mgevidence
