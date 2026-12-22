// Stale gesture reapply (MG-2440). See include/midigenesis/workspace/stale_reapply.h.
#include "midigenesis/workspace/stale_reapply.h"

#include <algorithm>
#include <utility>

#include "midigenesis/orchestration/state.h"

namespace mg::ws {

Result<InterveningChange> interveningChange(WorkspaceService& service, std::string_view branch, const Snapshot& base) {
    auto history = service.history(branch, kMaxHistoryLimit);
    if (!history.ok()) return history.error();
    InterveningChange out;
    bool found = false;
    for (const RevisionSummary& s : history.value()) {
        if (s.record.id == base.revision.id) {
            found = true;
            break;
        }
        InterveningVersion v;
        v.revision = s.record.id;
        v.sequence = s.record.sequence;
        v.author = s.record.author;
        v.scope = s.record.scope;
        auto meta = service.revisionMetadata(s.record.id.str());
        if (!meta.ok()) return meta.error();
        v.kind = meta->operation;
        out.versions.push_back(std::move(v));
    }
    if (!found) {
        if (history->size() < kMaxHistoryLimit)
            return Error{"ws.reapply.base", "the version the change started from is not part of branch '" + std::string(branch) + "'"};
        out.truncated = true;
    }
    std::reverse(out.versions.begin(), out.versions.end());
    return out;
}

Result<ReapplyOutcome> reapplyPreview(DocumentBridge& bridge, const Snapshot& base, const Composition& edited) {
    if (auto r = bridge.refresh(); !r.ok()) return r.error();
    auto listed = interveningChange(bridge.service(), bridge.branch(), base);
    if (!listed.ok()) return listed.error();
    // The person's side: the base version with only the edited song in place (plan and constraints of the base kept).
    RevisionEnvelope personal = base.envelope;
    personal.score = edited;
    personal.locks = orch::lockSummaryOf(personal.score);
    MergeScope whole;
    whole.chords = whole.sections = whole.constraints = true;
    ReapplyOutcome out;
    out.intervening = std::move(listed.value());
    auto staged = mergeEnvelopes(&base.envelope, bridge.head().envelope, personal, whole);
    if (!staged.ok()) {
        if (staged.error().code == "ws.merge.locked") return Error{"ws.reapply.conflicts", staged.error().message};
        return staged.error();
    }
    out.conflicts = staged->conflicts;
    out.applied = staged->applied;
    if (out.conflicts.empty()) {
        if (toJson(staged->proposed.score).dump() == toJson(bridge.score()).dump())
            return Error{"ws.bridge.noop", "the change is already part of the current version"};
        out.proposed = staged->proposed;
    }
    return out;
}

Result<ReapplyOutcome> reapplyGesture(DocumentBridge& bridge, const Snapshot& base, const Composition& edited, std::string label) {
    auto preview = reapplyPreview(bridge, base, edited);
    if (!preview.ok()) return preview.error();
    ReapplyOutcome out = std::move(preview.value());
    if (!out.conflicts.empty()) {
        std::string list;
        for (const MergeConflict& c : out.conflicts) {
            if (!list.empty()) list += ", ";
            list += std::string(mergeItemKindName(c.kind)) + ":" + c.identity + " (" + c.reason + ")";
        }
        return Error{"ws.reapply.conflicts", "the change clashes with what changed in between: " + list};
    }
    auto stored = bridge.edit(out.proposed->score, "reapply: " + label);
    if (!stored.ok()) return stored.error();
    out.commit = stored.value();
    return out;
}

}  // namespace mg::ws
