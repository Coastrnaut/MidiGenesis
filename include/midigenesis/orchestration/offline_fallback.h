#pragma once
// Offline fallback choice (MG-462). Contract: specs/462-mg-462-offline-fallback-choice/contracts/offline-fallback.md.
// After a provider failure the composer offers - never performs on its own - continuation of the unfinished work with
// the built-in offline (native algorithms) provider profile:
// - offlineFallbackOffers: read-only. One offer per unfinished task (queued, ready, failed, interrupted, uncertain; session not
//   completed or cancelled) whose provider profile is not "offline" and that failed, was interrupted, is uncertain, or is
//   matched by a pending MG-493 pause (same role and provider profile as the pause's ledger attempt); plus one offer per
//   pending pause matched to no such task. The target of every offer is "offline"; no offer can name a remote provider.
//   An offer is blocked while the task has a request or tool-loop turn whose outcome is unknown (it may already have been
//   charged; the person decides it first through the MG-494 resume overview) or the task is uncertain.
// - OfflineFallback::chooseOffline: the person's decision only. Re-derives the offers (the caller passes a key, never a
//   target), reassigns the task through MG-494 ResumeRouter::switchProvider (MG-360 history, reason "resume: continue
//   offline"), then resolves each matched pause as continue_offline through MG-493 ProviderPauseLog. It never sends,
//   retries or starts generation, and never touches candidates, proposals, decisions, revisions or budgets.
// Offers and records hold ids, codes and fixed text only. Part of mg_core: no Qt, no network.
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

enum class FallbackSource { TaskFailed, TaskInterrupted, TaskUncertain, ProviderPaused };
std::string_view fallbackSourceName(FallbackSource s);  // task_failed | task_interrupted | task_uncertain | provider_paused

inline constexpr const char* kOfflineFallbackLabel = "Continue offline with native algorithms";

struct OfflineFallbackOffer {
    std::string key;  // task id text, or the pause's provider attempt id text for a pause-only offer
    std::optional<ws::TaskId> task;
    std::optional<ws::SessionId> session;
    std::string role;
    std::string providerProfile;  // current profile, never "offline"
    std::vector<FallbackSource> sources;
    std::vector<ws::ProviderAttemptId> pauses;  // pending pauses this choice resolves
    std::string label = kOfflineFallbackLabel;
    std::string failure;      // fixed text naming what happened
    std::string consequence;  // fixed text: no request is sent; earlier candidates are kept
    bool blocked = false;
    std::string blockedReason;
    std::string target() const { return kOfflineProfile; }  // always offline
};

// Read-only. Errors: ws.store.*, ws.toolloop.integrity.
Result<std::vector<OfflineFallbackOffer>> offlineFallbackOffers(ws::WorkspaceStore& store);

struct OfflineChoiceOutcome {
    std::optional<AssignmentRecord> assignment;  // task offers
    std::vector<ws::ProviderAttemptId> resolvedPauses;
    std::vector<ws::ProviderAttemptId> skippedPauses;  // resolved elsewhere meanwhile
};

// MG-1289: the handoff an offer opens from the failure notice: the offer's session, every role ("" role), every task
// of it (the MG-461 preview then sorts what moves and what stays). nullopt for an offer without a session (a paused
// request only). Pure: reads nothing.
std::optional<HandoffScope> handoffScopeForOffer(const OfflineFallbackOffer& offer);

class OfflineFallback {
public:
    using Clock = std::function<ws::UtcTime()>;
    explicit OfflineFallback(ws::WorkspaceStore& store, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Errors: orch.fallback.not_permitted (agent or system), orch.fallback.missing (no current offer has this key),
    // orch.fallback.blocked (unknown outcome or uncertain task), MG-494/MG-360 errors (orch.resume.*, orch.assign.*,
    // orch.session.*), MG-493 errors (ws.pause.*), ws.store.* (including ws.store.read_only).
    Result<OfflineChoiceOutcome> chooseOffline(std::string_view key, const ws::Actor& actor);

private:
    ws::WorkspaceStore* store_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
