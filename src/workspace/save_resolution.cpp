// MG-2447: lost save acknowledgement resolution (see save_resolution.h).
#include "midigenesis/workspace/save_resolution.h"

#include "midigenesis/workspace/service.h"

namespace mg::ws {

std::string_view lostSaveOutcomeName(LostSaveOutcome o) {
    switch (o) {
        case LostSaveOutcome::NothingToResolve: return "nothing_to_resolve";
        case LostSaveOutcome::Persisted: return "persisted";
        case LostSaveOutcome::NotPersisted: return "not_persisted";
        case LostSaveOutcome::Diverged: return "diverged";
    }
    return "diverged";
}

Result<LostSaveResolution> resolveLostSave(WorkspaceService& service, const LostSaveQuery& query, SaveTracker& tracker) {
    LostSaveResolution out;
    if (tracker.view().state != SaveState::Failed) return out;
    auto head = service.snapshot(query.branch);
    if (!head.ok()) return head.error();
    out.head = head->token;
    if (head->token == query.baseToken) {
        out.outcome = LostSaveOutcome::NotPersisted;
        return out;
    }
    out.outcome = LostSaveOutcome::Diverged;
    if (head->token.contentHash != query.intendedEnvelopeHash || head->token.sequence <= query.baseToken.sequence ||
        head->revision.parents.empty())
        return out;
    auto parent = service.snapshotAt(head->revision.parents.front().str());
    if (!parent.ok() || !(parent->token == query.baseToken)) return out;
    out.outcome = LostSaveOutcome::Persisted;
    out.statusChanged = true;
    tracker.confirmedFromReadBack(head->token);
    if (query.nowMs) tracker.confirmedAt(*query.nowMs, *query.nowMs);  // MG-1835
    return out;
}

}  // namespace mg::ws
