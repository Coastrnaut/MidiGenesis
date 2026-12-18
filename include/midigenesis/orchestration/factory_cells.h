#pragma once
// MG-3661: one pool reader for the factory commands and the studio's Song factory panel. The pool file is the runner's
// own cell list (mg.factory.cells/1) or an MG-3653 brief pool (mg.factory.pool/1, checked; each brief becomes a cell
// whose Create sentence is MG-3654's brief block). It lives in orchestration because it joins the brief pool
// (orchestration) to the runner's cells (ai), an edge that already exists in that direction.
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/result.h"

namespace mg::factory {

// sha and schema receive the file's sha256 and schema (pinned in run.json). Any other schema is refused
// (factory.pool_schema); a shape is never guessed.
Result<std::vector<ai::factory::Cell>> readCellsOrBriefPool(const std::filesystem::path& file, std::string& sha,
                                                            std::string& schema);

}  // namespace mg::factory
