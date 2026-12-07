// The Round 6 results registry (MG-912, Round 7 G2): evidence.py results_build / results_md / results_write /
// results_check in C++, byte-identical registry.json and registry.md. MG-911's claim and paper tables read the rows.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <string>
#include <vector>

namespace mgevidence {

inline constexpr const char* kResultsSchema = "mg.r6.results_registry/1";

mg::Json resultsBuild(const fs::path& root);   // {schema, experiments, entries, problems}
std::string resultsMd(const mg::Json& reg);
std::string resultsDump(const mg::Json& reg);  // registry.json bytes
std::vector<std::string> resultsCheck(const fs::path& root);
mg::Json resultsWrite(const fs::path& root);   // writes both files; {outcome, problems, written, entries}
std::optional<std::string> fileSha256(const fs::path& p);  // evidence.sha256_file (None when not a file)

}  // namespace mgevidence
