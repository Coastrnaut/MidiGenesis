#pragma once
// MG-2447 (extends MG-338): resolve a save whose acknowledgement was lost. MG-338 reports a fault after the final COMMIT
// as a failure (ws.store.io) although the file holds the new version; the save status (MG-337) then stays failed and
// billable work stays paused. resolveLostSave reads the branch's stored head back through the Song Workspace Service
// and moves the status to saved, marked as confirmed by read-back, only when the head is exactly one step after the
// save's base (its first parent has the base token) and carries the envelope hash the save intended. Otherwise the
// outcome is not_persisted (the head is still the base) or diverged (anything else) and the status stays failed.
// It never writes, retries or resends. Contract: specs/2447-mg-2447-extends-mg-338-atomic-revision-commit/contracts/.
// Part of mg_core: no Qt, no network, no filesystem.
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/envelope.h"

namespace mg::ws {

class WorkspaceService;

struct LostSaveQuery {
    std::string branch;                // branch name or id the save targeted
    RevisionToken baseToken;           // the version the save started from
    std::string intendedEnvelopeHash;  // envelope hash of the change the save submitted (envelopeHash)
    // MG-1835: the caller's clock (ms) at the read-back; when given, a persisted outcome also records it as the confirmed
    // time (delay 0; SaveView::confirmedByReadBack names the source).
    std::optional<std::int64_t> nowMs;
};

enum class LostSaveOutcome { NothingToResolve, Persisted, NotPersisted, Diverged };
std::string_view lostSaveOutcomeName(LostSaveOutcome o);  // nothing_to_resolve | persisted | not_persisted | diverged

struct LostSaveResolution {
    LostSaveOutcome outcome = LostSaveOutcome::NothingToResolve;
    std::optional<RevisionToken> head;  // the stored head that was read; absent for nothing_to_resolve
    bool statusChanged = false;         // true only for persisted
};

// Errors (status unchanged): the head read's own errors (ws.service.branch, ws.blob.*, ws.envelope.*, ws.store.*).
// A failed read of the head's first parent counts as diverged, never as persisted.
Result<LostSaveResolution> resolveLostSave(WorkspaceService& service, const LostSaveQuery& query, SaveTracker& tracker);

}  // namespace mg::ws
