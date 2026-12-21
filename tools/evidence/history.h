// MG-2082: `mg_evidence history verify` and `mg_evidence history prov`
// (specs/2082-mg-2082-evidence-checks-mg-evidence-system-create).
//
// Read-only checks over the immutable revision store of MG-3632 (include/midigenesis/workspace/revision_store.h). A
// stored revision's id is the SHA-256 digest of its record without the id, and the record holds the parent's id, so
// every id commits to the whole ancestry. `history verify` checks each record and walks its parent links to the
// original, so an edited ancestor (in place, or renamed to its new digest) breaks every descendant. `history prov`
// exports one verified title as PROV-JSON (entity, wasDerivedFrom, hadMember).
#pragma once

#include "cli.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence::history {

inline constexpr const char* kVerifySchema = "mg.evidence.history_verify/1";

// The verification result (mg.evidence.history_verify/1) of every revision of the store, or of one title.
mg::Json verifyHistory(const std::filesystem::path& store, const std::optional<std::string>& title);

// The PROV-JSON document of one title; throws EvidenceError (exit 5) when the title has no revisions or any of them is
// not intact.
mg::Json provDocument(const std::filesystem::path& store, const std::string& title);

std::vector<Command> historyCommands();

}  // namespace mgevidence::history
