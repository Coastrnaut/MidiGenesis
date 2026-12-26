// Reject and retain (MG-509). Contract: specs/509-mg-509-reject-and-retain/contracts/candidate-rejection.md.
#include "midigenesis/orchestration/candidate_rejection.h"

#include <algorithm>
#include <map>

#include "midigenesis/core/json.h"

namespace mg::orch {
namespace {

constexpr const char* kStudioProposalSchema = "mg.studio.proposal/1";  // src/cli/studio/studio_proposal_records.h

// The payload of a record, or an empty object when it is damaged. A damaged rejection still counts, without its reason (MG-4888):
// the promotion check goes by the kind too, so the person sees why a version is refused and can withdraw the rejection.
Json readable(const std::string& payload, const char* schema) {
    auto j = Json::parse(payload);
    return j.ok() && j->isObject() && j.value()["schema"].asString() == schema ? j.value() : Json::object();
}

Result<CandidateDisposition> foldFor(ws::StoreReader& rd, const ws::RevisionId& candidate) {
    auto evs = rd.eventsFor(candidate.str());  // oldest first
    if (!evs.ok()) return evs.error();
    CandidateDisposition d;
    d.candidate = candidate;
    for (const auto& e : evs.value()) {
        if (e.kind == ws::kStudioProposalRejectedEvent) {  // MG-4888: the command line's record, alone in older songs
            if (d.rejected) continue;                          // beside the candidate.rejected record of the same decision
            const Json j = readable(e.payload, kStudioProposalSchema);
            if (d.candidateHash.empty()) d.candidateHash = j["candidate_hash"].asString();
            d.history.push_back(RejectionEntry{"rejected", e.id, ws::Actor::user().label(), j["reason"].asString(), e.createdAt});
            d.rejected = true;
            continue;
        }
        const bool rej = e.kind == ws::kCandidateRejectedEvent, re = e.kind == ws::kCandidateReinstatedEvent;
        if (!rej && !re) continue;
        const Json j = readable(e.payload, kRejectionSchema);
        if (re && j["schema"].isNull()) continue;  // a damaged withdrawal opens nothing here
        if (d.candidateHash.empty()) d.candidateHash = j["candidate_hash"].asString();
        d.history.push_back(RejectionEntry{rej ? "rejected" : "reinstated", e.id, j["actor"].asString(), j["rationale"].asString(), e.createdAt});
        d.rejected = rej;
    }
    return d;
}

Status checkCaller(ws::WorkspaceService& service, const ws::Actor& caller, const std::string& rationale) {
    if (service.readOnly()) return Status::fail("ws.service.read_only", "the workspace is read-only");
    if (caller.kind != ws::ActorKind::User) return Status::fail("ws.service.not_permitted", "only the person decides on candidates");
    if (rationale.size() > ws::kMaxReasonBytes) return Status::fail("cand.reject.text", "the reason is limited to 2000 bytes");
    return okStatus();
}

Result<CandidateDisposition> record(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::RevisionId& candidate,
                                    const std::string& hash, const std::string& recordHash, bool reject, const std::string& rationale,
                                    const ws::Actor& caller, ws::UtcTime at) {
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = service.store().write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return Result<CandidateDisposition>::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    // The current disposition is re-read inside the single write transaction.
    auto now = foldFor(*tx.value(), candidate);
    if (!now.ok()) return now.error();
    if (reject && now->rejected) return Result<CandidateDisposition>::fail("cand.reject.already", "this candidate is already rejected");
    if (!reject && !now->rejected) return Result<CandidateDisposition>::fail("cand.reject.not_rejected", "this candidate is not rejected");
    const std::string p = rejectionPayload(candidate, hash, recordHash, caller, rationale);
    const char* kind = reject ? ws::kCandidateRejectedEvent : ws::kCandidateReinstatedEvent;
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, candidate.str(), p, at}); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    tx.value().reset();  // end the write transaction before reading (file stores allow one open transaction per handle)
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    return foldFor(*rd.value(), candidate);
}

}  // namespace

std::string rejectionPayload(const ws::RevisionId& candidate, const std::string& candidateHash, const std::string& recordHash,
                             const ws::Actor& caller, const std::string& rationale) {
    Json p = Json::object();
    p["schema"] = Json(kRejectionSchema);
    p["candidate"] = Json(candidate.str());
    p["candidate_hash"] = Json(candidateHash);
    if (!recordHash.empty()) p["record"] = Json(recordHash);
    p["actor"] = Json(caller.label());
    p["rationale"] = Json(rationale);
    return p.dump();
}

Result<CandidateDisposition> rejectCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const CandidateSelection& selection,
                                             std::string rationale, const ws::Actor& caller, ws::UtcTime at) {
    if (auto s = checkCaller(service, caller, rationale); !s.ok()) return s.error();
    // MG-2468: the person's own edit of a candidate is discarded the same way. Its version is written by the person, so
    // resolveSelection, which wants an assistant's version, refuses it; its record names it, with the same content checks.
    if (selection.candidate.rfind("rev_", 0) != 0) {
        if (auto l = loadCandidate(service, selection.candidate); l.ok() && l->record.editedFrom) {
            if (l->record.candidateHash != selection.expectedHash)
                return Result<CandidateDisposition>::fail("cand.integrity", "the candidate record names other content than the one selected");
            return record(service, ids, l->record.candidateRevision, l->record.candidateHash, selection.candidate, true, rationale, caller, at);
        }
    }
    auto sel = resolveSelection(service, selection);
    if (!sel.ok()) return sel.error();
    return record(service, ids, sel->revision, sel->hash, sel->recordHash, true, rationale, caller, at);
}

// MG-1072: one write transaction, one candidate.rejected event per target, one commit (all or none).
Status rejectCandidatesAtomically(ws::WorkspaceService& service, ws::IdGenerator& ids, const std::vector<RejectionTarget>& targets,
                                  const std::string& rationale, const ws::Actor& caller, ws::UtcTime at) {
    if (auto s = checkCaller(service, caller, rationale); !s.ok()) return s;
    if (targets.empty()) return okStatus();
    std::vector<ws::EventId> eids;
    for (std::size_t i = 0; i < targets.size(); ++i) {
        auto eid = ids.next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        eids.push_back(eid.value());
    }
    auto tx = service.store().write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return Status::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    for (std::size_t i = 0; i < targets.size(); ++i) {
        const auto& t = targets[i];
        auto now = foldFor(*tx.value(), t.candidate);
        if (!now.ok()) return now.error();
        if (now->rejected) return Status::fail("cand.reject.already", "candidate " + t.candidate.str() + " is already rejected");
        const std::string p = rejectionPayload(t.candidate, t.candidateHash, t.recordHash, caller, rationale);
        if (auto s = tx.value()->appendEvent(ws::EventRecord{eids[i], ws::kCandidateRejectedEvent, t.candidate.str(), p, at}); !s.ok())
            return s;
    }
    return tx.value()->commit();
}

Result<CandidateDisposition> reinstateCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::RevisionId& candidate,
                                                std::string rationale, const ws::Actor& caller, ws::UtcTime at) {
    if (auto s = checkCaller(service, caller, rationale); !s.ok()) return s.error();
    auto snap = service.snapshotAt(candidate.str());  // the material must still be there to be reinstated
    if (!snap.ok()) return snap.error();
    return record(service, ids, candidate, snap->revision.envelopeHash, std::string(), false, rationale, caller, at);
}

Result<CandidateDisposition> candidateDisposition(ws::WorkspaceService& service, const ws::RevisionId& candidate) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    return foldFor(*rd.value(), candidate);
}

Result<std::vector<CandidateDisposition>> rejectedCandidates(ws::WorkspaceService& service) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto ids = ws::currentlyRejectedCandidates(*rd.value());
    if (!ids.ok()) return ids.error();
    std::vector<CandidateDisposition> out;
    for (const auto& id : ids.value()) {
        auto d = foldFor(*rd.value(), id);
        if (!d.ok()) return d.error();
        out.push_back(std::move(d).take());
    }
    std::sort(out.begin(), out.end(), [](const CandidateDisposition& a, const CandidateDisposition& b) {
        return a.history.back().at.ms > b.history.back().at.ms;
    });
    return out;
}

Result<RejectionOptions> rejectionOptions(ws::WorkspaceService& service, const ws::RevisionId& candidate) {
    RejectionOptions o;
    auto d = candidateDisposition(service, candidate);
    if (!d.ok()) return d.error();
    o.canReinstate = d->rejected;
    auto snap = service.snapshotAt(candidate.str());
    o.materialRetained = snap.ok();
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto list = ws::cleanupCandidates(*rd.value());
    if (!list.ok()) return list.error();
    bool listed = false;
    for (const auto& c : list.value()) {
        if (c.revision != candidate) continue;
        listed = true;
        o.cleanupEligible = c.eligible;
        o.cleanupReasons = c.reasons;
    }
    if (!listed && o.materialRetained) o.cleanupReasons = {"not_a_candidate_head"};
    if (o.cleanupEligible) {
        auto plan = ws::previewCleanup(*rd.value(), {candidate});
        if (plan.ok()) o.cleanupPreview = plan.value();
    }
    return o;
}

}  // namespace mg::orch
