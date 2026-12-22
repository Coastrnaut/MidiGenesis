// MG-1225: derives the opt-in AI provenance mark of an exported version from the stored workspace history. Reads only
// stored version records (no provider contact). Qt-free.
#pragma once

#include <optional>

#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/workspace/approval_author.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

// The mark for `snap`, or nothing when neither the version nor any version it descends from (first and merge parents)
// is model-written: authored by an assistant role, or recorded with a provider model (a person's approval of a
// model's proposal). PG-01: a song with no model-written version is never marked.
// MG-4146: `lookup` (optional) reads approvals stored without a provider; a Model answer counts as model-written, Unknown
// adds nothing. The label kUnknownModel is listed as "unknown model".
std::optional<exporter::AiProvenanceMark> aiProvenanceMark(WorkspaceService& service, const Snapshot& snap,
                                                           const ApprovalAuthorLookup& lookup = {});

}  // namespace mg::ws
