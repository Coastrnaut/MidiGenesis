#pragma once
// MG-1637 (CAP-0229 AC-2): record a reference licence declaration as one validated version of the song, made by the
// person. Only the song's metadata changes: notes, locks and the plan state are kept. A stale base is refused by the
// service (ws.service.stale); an agent is refused (ws.licence.not_permitted); nothing is stored on any refusal.
#include <string>
#include <string_view>

#include "midigenesis/core/reference_licence.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

Result<CommitResult> declareReferenceLicence(WorkspaceService& svc, std::string_view branch, const std::string& baseToken,
                                             const LicenceDeclaration& declaration, const Actor& person);

}  // namespace mg::ws
