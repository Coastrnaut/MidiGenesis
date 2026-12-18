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
// (factory.pool_schema); a shape is never guessed. For a brief pool, dialect receives MG-3679's envelope label dialect
// from the briefs' profiles (funk, industrial, mixed or unknown); for a cell list it is left as the caller set it.
Result<std::vector<ai::factory::Cell>> readCellsOrBriefPool(const std::filesystem::path& file, std::string& sha,
                                                            std::string& schema, std::string& dialect);

// MG-3654 amendment 006: the cells of one factory arm. For create-v1 this is readCellsOrBriefPool. A sheet arm names a
// built-in, legacy or harness sheet (id@version) or a sheet file relative to armFile, pinned by sheet_sha256: a different
// hash is refused (factory.sheet_pin), a cell list is refused (factory.sheet_pool), and each brief is assembled with
// the sheet as `factory prompt` does; the cell carries the user and system texts, so the run pins and freezes them.
Result<std::vector<ai::factory::Cell>> readArmCells(const ai::factory::Arm& arm, const std::filesystem::path& armFile,
                                                    const std::filesystem::path& poolFile, std::string& sha, std::string& schema,
                                                    std::string& dialect);

}  // namespace mg::factory
