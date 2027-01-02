// Conflict resolution (MG-365). See include/midigenesis/orchestration/conflict_resolution.h.
#include "midigenesis/orchestration/conflict_resolution.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/footprint.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/moved_section.h"
#include "midigenesis/workspace/stale_edit.h"

namespace mg::orch {

namespace {

Footprint footprintOf(const Composition& before, const Composition& after) {
    mgl::Project a, b;
    a.score = before;
    b.score = after;
    return footprintBetween(a, b);
}

void addUnique(std::vector<ConflictReason>& out, ConflictReason r) {
    if (std::find(out.begin(), out.end(), r) == out.end()) out.push_back(std::move(r));
}

// MG-364 reasons mapped to conflict kinds.
void addReadReasons(std::vector<ConflictReason>& out, const std::vector<StaleReason>& rs) {
    for (const auto& r : rs) {
        if (r.kind == "lock" || r.kind == "constraint" || r.kind == "plan")
            addUnique(out, {r.kind, r.detail});
        else
            addUnique(out, {"read", r.kind + " " + r.detail});
    }
}

std::set<StableId> touchedIds(const NotePatch& p) {
    std::set<StableId> ids(p.remove.begin(), p.remove.end());
    for (const auto& m : p.modify) ids.insert(m.id);
    return ids;
}

ws::RevisionEnvelope withScore(const ws::RevisionEnvelope& base, const Composition& score) {
    ws::RevisionEnvelope e = base;
    e.score = score;
    e.locks = lockSummaryOf(score);
    return e;
}

Json reasonsJson(const std::vector<ConflictReason>& rs) {
    Json a = Json::array();
    for (const auto& r : rs) {
        Json j = Json::object();
        j["kind"] = Json(r.kind);
        j["detail"] = Json(r.detail.size() > 200 ? r.detail.substr(0, 200) : r.detail);
        a.push(std::move(j));
    }
    return a;
}

struct OutcomeRecord {
    std::string kind;  // conflict | rebased
    std::string record, rebasedRecord;
    ws::RevisionId checked;
    std::vector<ConflictReason> reasons;
};

Result<std::vector<OutcomeRecord>> outcomesOf(ws::StoreReader& rd, const ws::TaskId& task) {
    using L = Result<std::vector<OutcomeRecord>>;
    auto events = rd.events(kMaxCandidateEventsScanned);
    if (!events.ok()) return events.error();
    std::vector<OutcomeRecord> out;
    const std::string subject = task.str();
    for (auto it = events.value().rbegin(); it != events.value().rend(); ++it) {
        const bool conflict = it->kind == kCandidateConflictEvent, rebased = it->kind == kCandidateRebasedEvent;
        if ((!conflict && !rebased) || it->subject.value_or("") != subject) continue;
        auto p = Json::parse(it->payload);
        if (!p.ok() || p.value()["schema"].asString() != kConflictSchema) return L::fail("orch.conflict.json", "a conflict record is malformed");
        auto rev = ws::RevisionId::parse(p.value()["checkedRevision"].asString());
        if (!rev.ok()) return L::fail("orch.conflict.json", "a conflict record names no revision");
        OutcomeRecord o{conflict ? "conflict" : "rebased", p.value()["record"].asString(), p.value()["rebasedRecord"].asString(), rev.value(), {}};
        for (const auto& r : p.value()["reasons"].asArray()) o.reasons.push_back({r["kind"].asString(), r["detail"].asString()});
        out.push_back(std::move(o));
    }
    return out;
}

Status appendOutcome(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::TaskId& task, const OutcomeRecord& o, ws::UtcTime at) {
    Json p = Json::object();
    p["schema"] = Json(kConflictSchema);
    p["record"] = Json(o.record);
    p["checkedRevision"] = Json(o.checked.str());
    if (o.kind == "rebased") p["rebasedRecord"] = Json(o.rebasedRecord);
    p["reasons"] = reasonsJson(o.reasons);
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto existing = outcomesOf(*tx.value(), task);
    if (!existing.ok()) return existing.error();
    for (const auto& e : existing.value())
        if (e.record == o.record && e.checked == o.checked) return okStatus();  // idempotent
    const char* kind = o.kind == "rebased" ? kCandidateRebasedEvent : kCandidateConflictEvent;
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, task.str(), p.dump(), at}); !s.ok()) return s;
    return tx.value()->commit();
}

}  // namespace

std::string_view rebaseKindName(RebaseKind k) {
    switch (k) {
        case RebaseKind::Unchanged: return "unchanged";
        case RebaseKind::Rebased: return "rebased";
        case RebaseKind::Conflict: return "conflict";
    }
    return "conflict";
}

std::vector<ConflictReason> conflictsBetween(const ws::RevisionEnvelope& base, const ws::RevisionEnvelope& candidate, const ReadSet& reads,
                                             const ws::RevisionEnvelope& head) {
    std::vector<ConflictReason> out;
    const Footprint proposal = footprintOf(base.score, candidate.score);
    const Footprint intervening = footprintOf(base.score, head.score);
    for (const auto& cell : overlapCells(proposal, intervening)) addUnique(out, {"write", cell});
    // Stable ids: touched by both, or gone from the current version.
    const NotePatch patch = patchBetween(base.score, candidate.score);
    mgl::Project a, b;
    a.score = base.score;
    b.score = head.score;
    const auto diff = mgl::diffProjects(a, b);
    std::set<StableId> theirs(diff.notesModified.begin(), diff.notesModified.end());
    theirs.insert(diff.notesRemoved.begin(), diff.notesRemoved.end());
    std::set<StableId> present;
    for (const auto& t : head.score.tracks)
        for (const auto& n : t.notes) present.insert(n.id);
    for (StableId id : touchedIds(patch)) {
        if (!present.count(id))
            addUnique(out, {"id", "note:" + std::to_string(id) + " missing"});
        else if (theirs.count(id))
            addUnique(out, {"id", "note:" + std::to_string(id)});
    }
    // Read dependencies, locks, constraints and plan (MG-364), with the proposal's own cells as reads.
    ReadSet r = reads;
    r.noteCells.insert(proposal.cells.begin(), proposal.cells.end());
    addReadReasons(out, staleReasons(r, upstreamChange(base, head)));
    // MG-4967: the candidate was made for the section that stood in its bars.
    if (const auto range = ws::changedRange(base.score, candidate.score)) {
        std::set<int> bars;
        const int last = base.score.timeMap.tickToBar(std::max(range->first, range->second - 1)).bar;
        for (int bar = base.score.timeMap.tickToBar(range->first).bar; bar <= last; ++bar) bars.insert(bar);
        for (const auto& m : ws::movedSections(base.score, head.score, bars)) addUnique(out, {"section", ws::describeMovedSection(m)});
    }
    // Additions by track name must still find exactly one track.
    for (const auto& add : patch.add) {
        const auto n = std::count_if(head.score.tracks.begin(), head.score.tracks.end(), [&](const Track& t) { return t.name == add.track; });
        if (n != 1) addUnique(out, {"track", add.track});
    }
    return out;
}

Result<RebaseOutcome> rebaseCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task, const ReadSet& reads,
                                      const IngestScope& scope, const StoredCandidate& stored, const ws::Snapshot& head, ws::UtcTime at) {
    RebaseOutcome out;
    auto base = service.snapshotAt(stored.record.baseRevision.str());
    if (!base.ok()) return base.error();
    // Unchanged only when the candidate already sits on the checked version; equal content under another revision (an
    // undo back to the base content) still needs a rebase so the candidate carries the current base token.
    if (base.value().revision.id == head.revision.id) {
        out.kind = RebaseKind::Unchanged;
        return out;
    }
    // An earlier outcome for this candidate and version is returned as recorded.
    {
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        auto earlier = outcomesOf(*rd.value(), task);
        if (!earlier.ok()) return earlier.error();
        for (const auto& e : earlier.value()) {
            if (e.record != stored.recordHash || e.checked != head.revision.id) continue;
            out.recorded = true;
            if (e.kind == "conflict") {
                out.kind = RebaseKind::Conflict;
                out.reasons = e.reasons;
                return out;
            }
            rd.value().reset();
            auto list = listCandidates(service, task);
            if (!list.ok()) return list.error();
            for (auto& c : list.value())
                if (c.recordHash == e.rebasedRecord) out.rebased = c;
            out.kind = RebaseKind::Rebased;
            return out;
        }
    }
    auto loaded = loadCandidate(service, stored.recordHash);
    if (!loaded.ok()) return loaded.error();
    out.reasons = conflictsBetween(base.value().envelope, loaded.value().envelope, reads, head.envelope);
    std::optional<IngestResult> recheck;
    if (out.reasons.empty()) {
        recheck = checkNotePatch(head.envelope.score, scope, loaded.value().patch);
        if (!recheck->ok() || recheck->outcome != IngestOutcome::Accepted)
            for (const auto& i : recheck->issues) addUnique(out.reasons, {"recheck", i.code + " " + i.path});
    }
    if (!out.reasons.empty()) {
        out.kind = RebaseKind::Conflict;
        if (!service.readOnly()) {
            if (auto s = appendOutcome(service.store(), ids, task, OutcomeRecord{"conflict", stored.recordHash, {}, head.revision.id, out.reasons}, at);
                !s.ok())
                return s.error();
            out.recorded = true;
        }
        return out;
    }
    if (service.readOnly()) {
        out.kind = RebaseKind::Rebased;  // rebasable, but nothing can be stored
        return out;
    }
    auto saved = storeIngestedCandidate(service, ids, task, stored.record.provenance, head, *recheck, at);
    if (!saved.ok()) return saved.error();
    if (auto s = appendOutcome(service.store(), ids, task, OutcomeRecord{"rebased", stored.recordHash, saved.value().recordHash, head.revision.id, {}}, at);
        !s.ok())
        return s.error();
    out.kind = RebaseKind::Rebased;
    out.rebased = saved.value();
    out.recorded = true;
    return out;
}

Result<std::vector<std::string>> supersededRecords(ws::WorkspaceStore& store, const ws::TaskId& task) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto all = outcomesOf(*rd.value(), task);
    if (!all.ok()) return all.error();
    std::vector<std::string> out;
    for (const auto& o : all.value())
        if (o.kind == "rebased" && std::find(out.begin(), out.end(), o.record) == out.end()) out.push_back(o.record);
    return out;
}

Result<std::vector<std::pair<std::string, std::string>>> rebasedPairs(ws::WorkspaceStore& store, const ws::TaskId& task) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto all = outcomesOf(*rd.value(), task);
    if (!all.ok()) return all.error();
    std::vector<std::pair<std::string, std::string>> out;
    for (auto it = all.value().rbegin(); it != all.value().rend(); ++it)  // outcomesOf lists newest first
        if (it->kind == "rebased") out.emplace_back(it->record, it->rebasedRecord);
    return out;
}

Result<std::vector<ConflictRecord>> conflictRecords(ws::WorkspaceStore& store, const ws::TaskId& task) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto all = outcomesOf(*rd.value(), task);
    if (!all.ok()) return all.error();
    std::vector<ConflictRecord> out;
    for (const auto& o : all.value())
        if (o.kind == "conflict") out.push_back(ConflictRecord{o.record, o.checked, o.reasons});
    return out;
}

std::vector<ConcurrentDecision> mergeWithReads(const ws::RevisionEnvelope& base, const std::vector<ConcurrentProposal>& proposals,
                                               const IngestScope& scope) {
    struct Kept {
        std::string id;
        Footprint fp;
        std::set<StableId> ids;
        UpstreamChange change;
        ReadSet reads;
    };
    std::vector<Kept> kept;
    std::vector<ConcurrentDecision> out;
    for (const auto& p : proposals) {
        ConcurrentDecision d;
        d.id = p.id;
        const IngestResult r = checkNotePatch(base.score, scope, p.patch);
        if (!r.ok()) {
            d.invalid = r.issues;
            out.push_back(std::move(d));
            continue;
        }
        const Composition cand = r.candidate ? *r.candidate : base.score;
        Kept mine{p.id, footprintOf(base.score, cand), touchedIds(p.patch), upstreamChange(base, withScore(base, cand)), p.reads};
        for (const auto& k : kept) {
            std::vector<ConflictReason> reasons;
            for (const auto& cell : overlapCells(mine.fp, k.fp)) addUnique(reasons, {"write", cell});
            for (StableId id : mine.ids)
                if (k.ids.count(id)) addUnique(reasons, {"id", "note:" + std::to_string(id)});
            addReadReasons(reasons, staleReasons(mine.reads, k.change));  // the earlier change affects what this one read
            addReadReasons(reasons, staleReasons(k.reads, mine.change));  // this change affects what the earlier one read
            if (!reasons.empty()) {
                d.conflictsWith = k.id;
                d.reasons = std::move(reasons);
                break;
            }
        }
        d.kept = d.reasons.empty();
        if (d.kept) kept.push_back(std::move(mine));
        out.push_back(std::move(d));
    }
    return out;
}

}  // namespace mg::orch
