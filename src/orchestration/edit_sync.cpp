// Manual edit synchronization (MG-366). See include/midigenesis/orchestration/edit_sync.h.
#include "midigenesis/orchestration/edit_sync.h"

#include <algorithm>
#include <set>

namespace mg::orch {

std::vector<SyncTask> syncTasksFor(const SessionView& session) {
    std::vector<SyncTask> out;
    for (const auto& t : session.tasks) out.push_back(SyncTask{t.record.id, readSetFor(t), ingestScopeOf(t.assignment), isFinalTaskState(t.state)});
    return out;
}

Result<SyncReport> synchronize(ws::WorkspaceService& service, ws::IdGenerator& ids, const std::vector<SyncTask>& tasks,
                               const ws::Snapshot& previousHead, const ws::Snapshot& head, ws::UtcTime at) {
    SyncReport rep;
    rep.previousToken = previousHead.token.str();
    rep.headToken = head.token.str();
    rep.head = head.revision.id;
    if (rep.previousToken == rep.headToken) return rep;  // no new version: nothing to do
    rep.ran = true;
    rep.stored = !service.readOnly();
    // Tasks: MG-364 labels for every non-final task whose reads intersect the change.
    const UpstreamChange change = upstreamChange(previousHead.envelope, head.envelope);
    std::vector<InvalidationSubject> subjects;
    for (const auto& t : tasks) {
        InvalidationSubject s;
        s.task = t.task;
        s.reads = t.reads;
        s.final = t.final;
        subjects.push_back(std::move(s));
    }
    const InvalidationReport tasksReport = evaluateInvalidation(subjects, change);
    for (const auto& v : tasksReport.verdicts)
        if (v.stale) rep.staleTasks.push_back(v.subject.task);
    if (rep.stored) {
        auto written = recordStaleLabels(service.store(), ids, head.revision.id, tasksReport, at);
        if (!written.ok()) return written.error();
    }
    // Candidates: MG-365 rebase or conflict for every pending candidate.
    for (const auto& t : tasks) {
        auto offered = offerableCandidates(service, t.task);
        if (!offered.ok()) return offered.error();
        auto superseded = supersededRecords(service.store(), t.task);
        if (!superseded.ok()) return superseded.error();
        const std::set<std::string> skip(superseded.value().begin(), superseded.value().end());
        for (const auto& c : offered.value()) {
            if (skip.count(c.recordHash)) continue;
            if (c.record.baseRevision == head.revision.id) {
                rep.unchanged.push_back(c.recordHash);
                continue;
            }
            auto out = rebaseCandidate(service, ids, t.task, t.reads, t.scope, c, head, at);
            if (!out.ok()) return out.error();
            switch (out.value().kind) {
                case RebaseKind::Unchanged: rep.unchanged.push_back(c.recordHash); break;
                case RebaseKind::Rebased:
                    rep.rebased.emplace_back(c.recordHash, out.value().rebased ? out.value().rebased->recordHash : std::string());
                    break;
                case RebaseKind::Conflict: rep.conflicts.push_back(ConflictRecord{c.recordHash, head.revision.id, out.value().reasons}); break;
            }
        }
    }
    return rep;
}

// GCC 15 reports -Wmaybe-uninitialized for the empty lastHome_ (std::optional<ws::Snapshot>) when the new document is
// moved into the Result: a false positive through the inlined Snapshot move, seen since Snapshot, TimeMap and the MGL
// document grew (linux-ci run 49373159559 at f52ec5600). GCC only; MSVC and Clang compile the same code as before.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
Result<SyncedDocument> SyncedDocument::attach(ws::WorkspaceService& service, std::string branch, std::vector<SyncTask> tasks,
                                              ws::IdGenerator& ids, Clock clock) {
    auto bridge = ws::DocumentBridge::attach(service, std::move(branch));
    if (!bridge.ok()) return bridge.error();
    return SyncedDocument(service, std::move(bridge).take(), std::move(tasks), ids, std::move(clock));
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif

Result<SyncReport> SyncedDocument::after(const ws::Snapshot& previous) {
    if (!(bridge_->head().branch.id == home_)) {  // MG-382: the session's work stays on its own branch
        SyncReport rep;
        rep.previousToken = previous.token.str();
        rep.headToken = bridge_->head().token.str();
        rep.head = bridge_->head().revision.id;
        last_ = rep;
        return rep;
    }
    const ws::UtcTime at = clock_ ? clock_() : ws::utcNow();
    auto rep = synchronize(*service_, *ids_, tasks_, previous, bridge_->head(), at);
    if (rep.ok()) last_ = rep.value();
    return rep;
}

Result<SyncReport> SyncedDocument::edit(Composition edited, std::string label) {
    const ws::Snapshot previous = bridge_->head();
    if (auto r = bridge_->edit(std::move(edited), std::move(label)); !r.ok()) return r.error();
    return after(previous);
}

Result<SyncReport> SyncedDocument::undo() {
    const ws::Snapshot previous = bridge_->head();
    if (auto r = bridge_->undo(); !r.ok()) return r.error();
    return after(previous);
}

Result<SyncReport> SyncedDocument::redo() {
    const ws::Snapshot previous = bridge_->head();
    if (auto r = bridge_->redo(); !r.ok()) return r.error();
    return after(previous);
}

Result<SyncReport> SyncedDocument::switchBranch(std::string branch) {
    ws::Snapshot previous = bridge_->head();
    const bool leavingHome = previous.branch.id == home_;
    auto next = ws::DocumentBridge::attach(*service_, std::move(branch));
    if (!next.ok()) return next.error();
    const bool arrivingHome = next.value().head().branch.id == home_;
    if (leavingHome && !arrivingHome) lastHome_ = previous;
    if (arrivingHome && !leavingHome && lastHome_) previous = *lastHome_;  // pass from the last home head seen
    bridge_.emplace(std::move(next).take());
    return after(previous);
}

}  // namespace mg::orch
