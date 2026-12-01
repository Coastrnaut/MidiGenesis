// Inline correction (MG-456). See include/midigenesis/orchestration/inline_correction.h.
#include "midigenesis/orchestration/inline_correction.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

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
    for (const auto& t : music.tracks)
        for (const auto& n : t.notes) {
            if (!want.count(n.id)) continue;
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
    // 3. A result equal to an existing candidate of the task is not a new child (unless it is this parent's child
    //    already: an idempotent repeat).
    {
        auto existing = listCandidates(song, prec.task);
        if (!existing.ok()) return existing.error();
        std::vector<LineageLink> links;
        {
            auto rd = song.store().read();
            if (!rd.ok()) return rd.error();
            auto l = readLineage(*rd.value(), prec.task);
            if (!l.ok()) return l.error();
            links = std::move(l).take();
        }
        for (const auto& c : existing.value()) {
            if (c.record.baseRevision != prec.baseRevision || c.record.resultHash != full.resultHash) continue;
            for (const auto& l : links)
                if (l.child == c.recordHash && l.parent == req->parent) return ChildCandidate{c, l.parent, l.request};
            return fail("orch.correction.noop", "the corrected music equals an existing candidate of this task");
        }
    }
    // 4. Store the child as a new candidate of the same task and base, then the lineage link.
    auto stored = storeIngestedCandidate(song, ids, prec.task, provenance, base.value(), full, at);
    if (!stored.ok()) return stored.error();
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kLineageEventSchema);
    p["parent"] = Json(req->parent);
    p["child"] = Json(stored.value().recordHash);
    p["request"] = Json(req->id);
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kLineageEvent, prec.task.str(), p.dump(), at}); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return ChildCandidate{std::move(stored).take(), req->parent, req->id};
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
