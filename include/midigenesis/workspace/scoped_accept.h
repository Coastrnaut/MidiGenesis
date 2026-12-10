#pragma once
// MG-1059 (Round 8 F14-a) FR-006/FR-013: acceptance of a scoped regeneration proposal (a core value, edit::ScopedProposal)
// through the workspace's single compare-and-commit path: the proposal's base token and its declared scope (selected
// tracks, [begin, end)). A moved head is refused with ws.service.stale (the message offers regenerating on the current
// version), a change outside the scope with ws.service.out_of_scope; nothing is retried, rebased or merged.
// Qt-free. Contract: specs/1059-mg-1059-scoped-regeneration-locks-crossing-notes/contracts/regen-scope.md.
#include <string>
#include <string_view>

#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

// baseToken = proposal token; proposed = `head` with the proposal's result score (locks summary recomputed);
// declaredScope = {tracks, begin, end}; scope text = edit::regenScopeText; kind manual_edit.
Result<ChangeRequest> scopedChangeRequest(const edit::ScopedProposal& proposal, std::string branch,
                                          const RevisionEnvelope& head, std::string reason);

// Reads the branch head, builds the request and commits it as `caller`. Stale refusals keep ws.service.stale and append
// "; regenerate on the current version".
Result<CommitResult> acceptScopedProposal(WorkspaceService& service, const edit::ScopedProposal& proposal,
                                          std::string_view branch, const Actor& caller);

}  // namespace mg::ws
