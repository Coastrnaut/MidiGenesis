// MG-3494: note difference after an undo, a redo or a reject. Contract:
// specs/3494-mg-3494-undo-note-difference/contracts/restore-difference.md.
#include "midigenesis/orchestration/restore_difference.h"

#include <algorithm>

#include "midigenesis/orchestration/candidate_note_diff.h"

namespace mg::orch {

namespace {

Status fill(RestoreDifference& d, const Composition& before, const Composition& after) {
    auto diff = diffNotes(before, after);
    if (!diff.ok()) return diff.error();
    for (const auto& c : diff->changes) {
        switch (c.kind) {
            case roll::ChangeKind::Added: d.added.push_back(c.note); break;
            case roll::ChangeKind::Removed: d.removed.push_back(c.note); break;
            case roll::ChangeKind::Changed: d.changed.push_back(c.note); break;
        }
    }
    for (auto* v : {&d.added, &d.removed, &d.changed}) {
        std::sort(v->begin(), v->end());
        v->erase(std::unique(v->begin(), v->end()), v->end());
    }
    return okStatus();
}

}  // namespace

std::string_view restoreActionName(RestoreAction a) {
    switch (a) {
        case RestoreAction::Undo: return "undo";
        case RestoreAction::Redo: return "redo";
        case RestoreAction::Reject: return "reject";
    }
    return "undo";
}

Result<RestoreDifference> undoDifference(ws::WorkspaceService& service, std::string_view revision, RestoreAction action) {
    auto after = service.snapshotAt(revision);
    if (!after.ok()) return after.error();
    if (after->revision.parents.empty())
        return Error{"orch.restore_diff.parent", "this is the song's first version: there is no earlier version to compare it with"};
    auto before = service.snapshotAt(after->revision.parents.front().str());
    if (!before.ok()) return before.error();
    RestoreDifference d;
    d.action = action;
    d.before = before->revision.id.str();
    d.after = after->revision.id.str();
    d.applied = true;
    if (auto s = fill(d, before->envelope.score, after->envelope.score); !s.ok()) return s.error();
    return d;
}

Result<RestoreDifference> rejectDifference(const edit::ProposalSet& set, edit::ProposalId id) {
    const auto state = set.state(id);
    const edit::ScopedProposal* p = set.get(id);
    if (!state || !p) return Error{"orch.restore_diff.unknown", "no proposal " + std::to_string(id) + " in this set"};
    if (*state != edit::ProposalState::Rejected)
        return Error{"orch.restore_diff.state", std::string("proposal ") + std::to_string(id) + " is " +
                                                    edit::proposalStateName(*state) + ", not rejected"};
    RestoreDifference d;
    d.action = RestoreAction::Reject;
    d.before = "base";
    d.after = "result";
    d.applied = false;
    if (auto s = fill(d, p->base, p->result); !s.ok()) return s.error();
    return d;
}

}  // namespace mg::orch
