// MG-2518 (R8-245, extends MG-461): the one step that starts a session task on the route its current assignment names.
// Contract: specs/2518-mg-2518-extends-mg-461-provider-handoff-ui/contracts/handoff-launch.md.
//  - Order: load the task; refuse a done task (orch.launch.done: its result is kept and it is never sent again), one in
//    progress (orch.launch.in_progress: running or waiting for approval), one with an unknown request or tool-loop turn
//    (orch.launch.unresolved, the MG-494 checks) and one in another state (orch.launch.state: failed, cancelled or
//    interrupted work is moved back to the queue by the person first).
//  - The route comes only from the current assignment: offline runs with no provider and no consent; a provider route
//    needs the host's resolver to name a configured provider (orch.launch.not_configured, never a fallback) and the
//    host's consent check (orch.launch.consent).
//  - Approval match: a named approval must list this task with the current assignment version and the current profile
//    (orch.launch.stale_route); without a name the newest approval listing the task stamps the result only when it
//    matches. The stamp holds the approval id, the assignment version and the scope hash, never the old profile.
//  - Every refusal happens before `work` is called: nothing is sent. Then the task runs (system), `work` gets only the
//    resolved provider, the result is stored as an MG-363 candidate with the launcher's provenance, and the task waits
//    for the person's approval. A failure moves the task to failed: no retry, resend, fallback or switch.
// Qt-free; this feature sends nothing itself (the role work is the caller's).
#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

struct LaunchRequest {
    ws::SessionId session;
    std::string key;                      // the task's plan key
    std::optional<std::string> approval;  // the approval the caller continues ("ha_..."); must match
    bool consentConfirmed = false;        // the host's consent check for a provider route
};

struct LaunchResult {
    ws::TaskId task;
    StoredCandidate stored;
    std::string profile, model;  // the route used
    bool mock = false;
    std::optional<HandoffStamp> stamp;
};

using ProviderResolver = std::function<ai::ModelProvider*(std::string_view profile)>;  // null = not configured
using LaunchWork = std::function<Result<IngestResult>(const ws::Snapshot& base, ai::ModelProvider* provider)>;

// Errors: orch.launch.not_found, orch.launch.done, orch.launch.in_progress, orch.launch.unresolved, orch.launch.state,
// orch.launch.not_configured, orch.launch.consent, orch.launch.stale_route, orch.session.*, ws.*, cand.*, and the
// error `work` returns (the task is then failed).
Result<LaunchResult> launchAssignedTask(ws::WorkspaceService& song, SessionService& sessions, const LaunchRequest& request,
                                        const ProviderResolver& resolve, const LaunchWork& work,
                                        ws::IdGenerator& ids = ws::processIdGenerator());

}  // namespace mg::orch
