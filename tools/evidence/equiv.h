// `mg_evidence equiv` (MG-907): compare (equiv_compare.h), export, run and report. Shared pieces for the command
// registrations in equiv_commands.cpp.
#pragma once

#include "cli.h"
#include "equiv_compare.h"
#include "files.h"

#include <string>
#include <vector>

namespace mgevidence {

bool folderNonEmpty(const fs::path& dir);
// Full commit of REV^{commit}; EvidenceError 5 evidence.validation.unknown_revision otherwise.
std::string resolveCommit(const fs::path& root, const std::string& rev);
// Writes the export into `out` (repository-relative layout) and returns the mg.evidence.export/1 manifest.
mg::Json exportTree(const fs::path& root, const std::string& rev, std::vector<std::string> paths, const fs::path& out);
// The per-entry Markdown log of a comparison (or of a run record holding one); withheld values (FR-010).
std::string reportMarkdown(const mg::Json& comparisonOrRun);

std::vector<Command> equivCommands();

}  // namespace mgevidence
