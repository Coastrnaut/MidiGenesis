// Inline correction (MG-456). See include/midigenesis/orchestration/inline_correction.h.
#include "midigenesis/orchestration/inline_correction.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/orchestration/revision_request.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

std::string issuesText(const std::vector<IngestIssue>& is) {
    std::string s;
    for (const auto& i : is) {
        if (!s.empty()) s += "; ";
        s += i.code + " " + i.path + ": " + i.message;
    }
    return s;
}

Result<std::vector<CorrectionRequest>> readRequests(ws::StoreReader& rd, const ws::TaskId& task) {
    using L = Result<std::vector<CorrectionRequest>>;
    auto evs = rd.events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    std::vector<CorrectionRequest> out;
    const std::string subject = task.str();
    const auto& list = evs.value();
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (it->kind != kCorrectionEvent || it->subject.value_or("") != subject) continue;
        auto p = Json::parse(it->payload);
        if (!p.ok() || !p->isObject()) return L::fail("orch.correction.record", "a correction request is unreadable");
        const std::string ih = p.value()["instruction"].asString();
        auto bytes = rd.blobs().get(ih, ws::BlobKind::Brief);
        if (!bytes.ok()) return bytes.error();
        auto j = Json::parse(bytes.value());
        if (!j.ok()) return L::fail("orch.correction.record", "a correction instruction is not JSON");
        auto in = regionInstructionFromJson(j.value());
        if (!in.ok()) return in.error();
        out.push_back({it->id.str(), p.value()["parent"].asString(), task, std::move(in).take(), ih, it->createdAt});
    }
    return out;
}

Result<std::vector<LineageLink>> readLineage(ws::StoreReader& rd, const ws::TaskId& task) {
    using L = Result<std::vector<LineageLink>>;
    auto evs = rd.events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    std::vector<LineageLink> out;
    const std::string subject = task.str();
    const auto& list = evs.value();
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (it->kind != kLineageEvent || it->subject.value_or("") != subject) continue;
        auto p = Json::parse(it->payload);
        if (!p.ok() || !p->isObject()) return L::fail("orch.correction.record", "a lineage record is unreadable");
        out.push_back({p.value()["parent"].asString(), p.value()["child"].asString(), p.value()["request"].asString(), it->createdAt});
    }
    return out;
}

// The scope of the candidate's task: the MG-360 assignment of its durable row, or the whole song for its role.
Result<IngestScope> taskScopeOf(ws::WorkspaceService& song, const ws::TaskId& task, const std::string& role) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto row = rd.value()->task(task);
    if (!row.ok()) return row.error();
    if (!row.value()) return IngestScope::song(role);
    auto view = loadSessionFrom(*rd.value(), row.value()->session);
    if (!view.ok()) return view.error();
    const auto* t = view.value().task(task);
    if (!t) return IngestScope::song(role);
    return ingestScopeOf(t->assignment);
}

// MG-5278: the oldest request of the same original and instruction that is still open: no link names it, and it isn't the
// request of a saved revision (each revision has its own).
Result<std::optional<CorrectionRequest>> openRequest(ws::StoreReader& rd, const ws::TaskId& task, const std::string& parent,
                                                     const RegionInstruction& instruction, const std::string& instructionHash) {
    auto evs = rd.events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    std::optional<CorrectionRequest> open;
    std::set<std::string> taken;
    for (const auto& e : evs.value()) {  // newest first, so a request comes after everything that names it
        if (e.subject.value_or("") != task.str()) continue;
        const bool request = e.kind == kCorrectionEvent, link = e.kind == kLineageEvent, revision = e.kind == kRevisionRequestEvent;
        if (!request && !link && !revision) continue;
        const auto p = Json::parse(e.payload);
        if (!p.ok() || !p->isObject()) continue;
        if (link) taken.insert(p.value()["request"].asString());
        if (revision) taken.insert(p.value()["correction"].asString());
        if (request && !taken.count(e.id.str()) && p.value()["parent"].asString() == parent && p.value()["instruction"].asString() == instructionHash)
            open = CorrectionRequest{e.id.str(), parent, task, instruction, instructionHash, e.createdAt};
    }
    return open;
}

Status appendLink(ws::StoreTransaction& tx, ws::IdGenerator& ids, const ws::TaskId& task, const LineageLink& link) {
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kLineageEventSchema);
    p["parent"] = Json(link.parent);
    p["child"] = Json(link.child);
    p["request"] = Json(link.request);
    return tx.appendEvent(ws::EventRecord{eid.value(), kLineageEvent, task.str(), p.dump(), link.at});
}

// MG-5278: the request that the unlinked candidate `c` was stored for, "" when it is no correction of this original. A
// correction names its maker, is stored no earlier than its request, and is no edit of the person.
Result<std::string> requestOfUnlinked(ws::StoreReader& rd, const std::vector<LineageLink>& links, const CorrectionRequest& req,
                                      const CandidateRecord& c, const CandidateProvenance& provenance) {
    if (c.provenance != provenance || c.editedFrom) return std::string();
    auto requests = readRequests(rd, req.task);
    if (!requests.ok()) return requests.error();
    std::string found;
    for (const auto& r : requests.value()) {  // oldest first
        const bool linked = std::any_of(links.begin(), links.end(), [&](const LineageLink& l) { return l.request == r.id; });
        if (linked || r.parent != req.parent || r.at.ms > c.createdAt.ms) continue;
        found = r.id;
        if (r.id == req.id) break;
    }
    return found;
}

// The task's candidate with the corrected music, if there is one: the child of this original (a repeat), or an unlinked
// child, which gets its link here. Any other one is refused (orch.correction.noop).
Result<std::optional<ChildCandidate>> existingChild(ws::WorkspaceService& song, ws::IdGenerator& ids, const CorrectionRequest& req,
                                                    const CandidateRecord& parent, const std::string& resultHash,
                                                    const CandidateProvenance& provenance, ws::UtcTime at) {
    auto existing = listCandidates(song, req.task);
    if (!existing.ok()) return existing.error();
    for (const auto& c : existing.value()) {
        if (c.record.baseRevision != parent.baseRevision || c.record.resultHash != resultHash) continue;
        auto tx = song.store().write();  // looked at and linked in one step: another window may store the same child
        if (!tx.ok()) return tx.error();
        auto links = readLineage(*tx.value(), req.task);
        if (!links.ok()) return links.error();
        bool linked = false;
        for (const auto& l : links.value()) {
            if (l.child != c.recordHash) continue;
            if (l.parent == req.parent) return std::optional<ChildCandidate>(ChildCandidate{c, l.parent, l.request});
            linked = true;
        }
        auto request = linked ? Result<std::string>(std::string()) : requestOfUnlinked(*tx.value(), links.value(), req, c.record, provenance);
        if (!request.ok()) return request.error();
        if (request.value().empty()) return fail("orch.correction.noop", "the corrected music equals an existing candidate of this task");
        if (auto s = appendLink(*tx.value(), ids, req.task, {req.parent, c.recordHash, request.value(), at}); !s.ok()) return s.error();
        if (auto s = tx.value()->commit(); !s.ok()) return s.error();
        return std::optional<ChildCandidate>(ChildCandidate{c, req.parent, request.value()});
    }
    return std::optional<ChildCandidate>();
}

}  // namespace

std::string_view nativeCorrectionName(NativeCorrectionKind k) {
    switch (k) {
        case NativeCorrectionKind::Transpose: return "transpose";
        case NativeCorrectionKind::Velocity: return "velocity";
        case NativeCorrectionKind::Remove: return "remove";
        case NativeCorrectionKind::Lengthen: return "lengthen";
    }
    return "transpose";
}

Result<CorrectionRequest> requestCorrection(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view parentRecordHash,
                                            const RegionInstruction& instruction, const TaskActor& actor, ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.correction.not_permitted", "only the person asks for a correction");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; nothing was saved");
    auto parent = loadCandidate(song, parentRecordHash);
    if (!parent.ok()) return parent.error();
    auto scope = resolveInstruction(parent.value().envelope.score, instruction);
    if (!scope.ok())
        return fail("orch.correction.instruction", scope.diagnostics.front().field + ": " + scope.diagnostics.front().message);
    const std::string bytes = regionInstructionToJson(instruction).dump();
    const std::string ih = ws::contentHash(ws::BlobKind::Brief, bytes);
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kCorrectionEventSchema);
    p["parent"] = Json(std::string(parentRecordHash));
    p["instruction"] = Json(ih);
    p["baseRevision"] = Json(parent.value().record.baseRevision.str());
    p["actor"] = Json("user");
    const ws::TaskId task = parent.value().record.task;
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    auto open = openRequest(*tx.value(), task, std::string(parentRecordHash), instruction, ih);
    if (!open.ok()) return open.error();
    if (open.value()) return *open.value();
    if (auto put = tx.value()->writeBlobs().put(ws::BlobKind::Brief, bytes); !put.ok()) return put.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kCorrectionEvent, task.str(), p.dump(), at}); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return CorrectionRequest{eid.value().str(), std::string(parentRecordHash), task, instruction, ih, at};
}

Result<std::vector<CorrectionRequest>> correctionRequests(ws::WorkspaceService& song, const ws::TaskId& task) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    return readRequests(*rd.value(), task);
}

Result<NativeCorrectionResult> nativeCorrectionPatch(const Composition& music, const RegionInstruction& instruction, const NativeCorrection& c) {
    auto scope = resolveInstruction(music, instruction);
    if (!scope.ok()) return fail("orch.correction.instruction", scope.diagnostics.front().field + ": " + scope.diagnostics.front().message);
    const bool removing = c.kind == NativeCorrectionKind::Remove;
    if (!removing) {
        const bool okAmount = c.amount != 0 &&
                              ((c.kind == NativeCorrectionKind::Transpose && c.amount >= -24 && c.amount <= 24) ||
                               (c.kind == NativeCorrectionKind::Velocity && c.amount >= -126 && c.amount <= 126) ||
                               (c.kind == NativeCorrectionKind::Lengthen && c.amount >= -90 && c.amount <= 300));
        if (!okAmount) return fail("orch.correction.amount", "choose a non-zero amount in range for this correction");
    }
    const std::vector<StableId>& targets = scope.chosen.empty() ? scope.inScope : scope.chosen;
    std::set<StableId> want(targets.begin(), targets.end());
    NativeCorrectionResult out;
    const OwnedBars bars = ownedBars(music, scope.fromTick, scope.toTick);
    for (const auto& t : music.tracks)
        for (const auto& n : t.notes) {
            if (!want.count(n.id)) continue;
            if (scope.chosen.empty() && bars.earlyForNext(n)) continue;  // MG-5404: the next bar's early first note; the check refuses it
            if (n.locked || t.locked) {
                out.skipped.push_back(n.id);
                continue;
            }
            switch (c.kind) {
                case NativeCorrectionKind::Remove: out.patch.remove.push_back(n.id); break;
                case NativeCorrectionKind::Transpose: {
                    const int p = std::clamp(n.pitch + c.amount, 0, 127);
                    if (p != n.pitch) out.patch.modify.push_back(NoteModify{n.id, p, std::nullopt, std::nullopt, std::nullopt});
                    break;
                }
                case NativeCorrectionKind::Velocity: {
                    const int v = std::clamp(n.velocity + c.amount, 1, 127);
                    if (v != n.velocity) out.patch.modify.push_back(NoteModify{n.id, std::nullopt, std::nullopt, std::nullopt, v});
                    break;
                }
                case NativeCorrectionKind::Lengthen: {
                    Tick len = std::max<Tick>(1, n.duration + n.duration * c.amount / 100);
                    const Tick room = scope.toTick - n.start;  // keep the note inside the instruction's bars
                    len = std::min(len, room);
                    if (len != n.duration) out.patch.modify.push_back(NoteModify{n.id, std::nullopt, std::nullopt, len, std::nullopt});
                    break;
                }
            }
        }
    std::sort(out.patch.remove.begin(), out.patch.remove.end());
    std::sort(out.patch.modify.begin(), out.patch.modify.end(), [](const NoteModify& a, const NoteModify& b) { return a.id < b.id; });
    return out;
}

Result<ChildCandidate> storeCorrectionCandidate(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId,
                                                const NotePatch& correction, const CandidateProvenance& provenance, ws::UtcTime at) {
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; the correction is not saved");
    // Find the request (any task): scan correction events.
    std::optional<CorrectionRequest> req;
    {
        auto rd = song.store().read();
        if (!rd.ok()) return rd.error();
        auto evs = rd.value()->events(kMaxCandidateEventsScanned);
        if (!evs.ok()) return evs.error();
        for (const auto& e : evs.value())
            if (e.kind == kCorrectionEvent && e.id.str() == requestId) {
                auto task = ws::TaskId::parse(e.subject.value_or(""));
                if (!task.ok()) return fail("orch.correction.record", "a correction request names no task");
                auto all = readRequests(*rd.value(), task.value());
                if (!all.ok()) return all.error();
                for (auto& r : all.value())
                    if (r.id == requestId) req = r;
                break;
            }
    }
    if (!req) return fail("orch.correction.unknown_request", "no correction request " + std::string(requestId));
    if (correction.empty()) return fail("orch.correction.noop", "the correction changes nothing");
    auto parent = loadCandidate(song, req->parent);
    if (!parent.ok()) return parent.error();
    const auto& prec = parent.value().record;
    if (provenance.role != prec.provenance.role)
        return fail("cand.provenance", "a correction is stored for the parent's role (" + prec.provenance.role + ")");
    // 1. Inside the instruction, on the parent's music (bars, tracks, chosen notes, locks).
    const Composition& parentMusic = parent.value().envelope.score;
    auto inside = checkInstructionPatch(parentMusic, req->instruction, correction);
    if (inside.outcome != IngestOutcome::Accepted) {
        const bool locked = std::any_of(inside.issues.begin(), inside.issues.end(), [](const IngestIssue& i) { return i.code == "ingest.lock"; });
        return fail(locked ? "orch.correction.locked" : "orch.correction.scope", issuesText(inside.issues));
    }
    const Composition child = *inside.candidate;
    // 2. The combined change against the base must pass the task's own scope and every lock.
    auto base = song.snapshotAt(prec.baseRevision.str());
    if (!base.ok()) return base.error();
    if (base.value().token.str() != prec.baseToken) return fail("cand.base", "the parent's base version does not match its token");
    const NotePatch combined = patchBetween(base.value().envelope.score, child);
    if (combined == parent.value().patch || notePatchHash(combined) == prec.resultHash)
        return fail("orch.correction.noop", "the corrected music equals the original candidate");
    auto taskScope = taskScopeOf(song, prec.task, prec.provenance.role);
    if (!taskScope.ok()) return taskScope.error();
    auto full = checkNotePatch(base.value().envelope.score, taskScope.value(), combined);
    if (full.outcome != IngestOutcome::Accepted) {
        const bool locked = std::any_of(full.issues.begin(), full.issues.end(), [](const IngestIssue& i) { return i.code == "ingest.lock"; });
        return fail(locked ? "orch.correction.locked" : "orch.correction.task_scope", issuesText(full.issues));
    }
    // 3. A result equal to an existing candidate of the task is not a new child: it is this parent's child already (a
    //    repeat, MG-5278 also without its link), or it is refused.
    auto known = existingChild(song, ids, *req, prec, full.resultHash, provenance, at);
    if (!known.ok()) return known.error();
    if (known.value()) return *known.value();
    // 4. Store the child as a new candidate of the same task and base, with its lineage link in the same commit (MG-5278).
    CandidateStoreOptions withLink;
    withLink.alsoInTransaction = [&](ws::StoreTransaction& tx, const std::string& child) {
        return appendLink(tx, ids, prec.task, {req->parent, child, req->id, at});
    };
    auto stored = storeIngestedCandidate(song, ids, prec.task, provenance, base.value(), full, at, withLink);
    if (!stored.ok()) return stored.error();
    if (stored.value().created) return ChildCandidate{std::move(stored).take(), req->parent, req->id};
    // Another window stored the same music since step 3.
    known = existingChild(song, ids, *req, prec, full.resultHash, provenance, at);
    if (!known.ok()) return known.error();
    if (!known.value()) return fail("orch.correction.record", "the stored correction is not listed");
    return *known.value();
}

Result<std::vector<LineageLink>> candidateLineage(ws::WorkspaceService& song, const ws::TaskId& task) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    return readLineage(*rd.value(), task);
}

Result<std::vector<std::string>> lineageChain(ws::WorkspaceService& song, const ws::TaskId& task, std::string_view recordHash) {
    auto links = candidateLineage(song, task);
    if (!links.ok()) return links.error();
    std::map<std::string, std::string> parentOf;
    for (const auto& l : links.value()) parentOf[l.child] = l.parent;
    std::vector<std::string> chain{std::string(recordHash)};
    std::set<std::string> seen{chain.front()};
    while (parentOf.count(chain.back())) {
        const std::string p = parentOf[chain.back()];
        if (!seen.insert(p).second) return fail("orch.correction.lineage", "the lineage records form a cycle");
        chain.push_back(p);
    }
    std::reverse(chain.begin(), chain.end());
    return chain;
}

}  // namespace mg::orch
