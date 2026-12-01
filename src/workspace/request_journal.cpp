// Request journal (MG-339). See include/midigenesis/workspace/request_journal.h and
// specs/339-mg-339-durable-proposal-receipt/contracts/request-journal.md.
#include "midigenesis/workspace/request_journal.h"

#include <algorithm>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/state.h"

namespace mg::ws {

namespace {

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}

Status jsonObject(const std::string& text, std::size_t maxBytes, const char* what) {
    if (text.size() > maxBytes) return Status::fail("ws.journal.invalid", std::string(what) + " exceeds " + std::to_string(maxBytes) + " bytes");
    auto j = Json::parse(text);
    if (!j.ok() || !j.value().isObject()) return Status::fail("ws.journal.invalid", std::string(what) + " must be a JSON object");
    return okStatus();
}

bool validCode(const std::string& code) {
    return !code.empty() && code.size() <= kMaxDiagnosticCode &&
           std::all_of(code.begin(), code.end(), [](char c) {
               return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
           });
}

Result<RevisionEnvelope> loadVersion(StoreReader& rd, const RevisionRecord& r) {
    const BlobStore& blobs = rd.blobs();
    auto bytes = blobs.get(r.envelopeHash, BlobKind::Envelope);
    if (!bytes.ok()) return bytes.error();
    return decodeEnvelope(bytes.value(), [&](const std::string& h) -> std::optional<std::string> {
        auto g = blobs.get(h);
        if (g.ok()) return g.value();
        return std::nullopt;
    });
}

struct Checked {
    AttemptRecord attempt;
    TaskRecord task;
};

// Attempt and task exist and the attempt is dispatched.
Result<Checked> checkDispatched(StoreReader& rd, const AttemptId& id) {
    auto a = rd.attempt(id);
    if (!a.ok()) return a.error();
    if (!a.value()) return fail<Checked>("ws.journal.not_found", "no attempt " + id.str());
    if (a.value()->state != DispatchState::Dispatched)
        return fail<Checked>("ws.journal.state", "attempt " + id.str() + " is " + std::string(dispatchStateName(a.value()->state)) +
                                                     ", not dispatched");
    auto t = rd.task(a.value()->task);
    if (!t.ok()) return t.error();
    if (!t.value()) return fail<Checked>("ws.journal.not_found", "no task " + a.value()->task.str());
    return Checked{*a.value(), *t.value()};
}

std::string payload(std::initializer_list<std::pair<const char*, Json>> fields) {
    Json j = Json::object();
    j["actor"] = "system";
    for (const auto& [k, v] : fields) j[k] = v;
    return j.dump();
}

}  // namespace

std::string candidateDocument(const RevisionId& base, const TaskId& task, const std::string& envelopeHash) {
    Json j = Json::object();
    j["base"] = base.str();
    j["envelope"] = envelopeHash;
    j["schema"] = "mg.candidate/1";
    j["task"] = task.str();
    return j.dump();
}

RequestJournal::RequestJournal(WorkspaceStore& store, IdGenerator& ids, Clock clock) : store_(&store), ids_(&ids), clock_(std::move(clock)) {}

UtcTime RequestJournal::now() const { return clock_ ? clock_() : utcNow(); }

Result<Receipt> RequestJournal::recordReceipt(const ReceiptInput& in) {
    using R = Result<Receipt>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    // 1. Validation before any write transaction.
    if (auto s = jsonObject(in.provenance, kMaxProvenanceBytes, "provenance"); !s.ok()) return s.error();
    if (auto s = jsonObject(in.metrics, kMaxMetricsBytes, "metrics"); !s.ok()) return s.error();
    auto enc = encodeEnvelope(in.proposed);
    if (!enc.ok()) return R::fail("ws.journal.invalid", "proposed version is invalid: " + enc.error().code + ": " + enc.error().message);
    {
        auto rd = store_->read();
        if (!rd.ok()) return rd.error();
        auto chk = checkDispatched(*rd.value(), in.attempt);
        if (!chk.ok()) return chk.error();
        auto base = rd.value()->revision(chk->task.baseRevision);
        if (!base.ok()) return base.error();
        if (!base.value()) return R::fail("ws.journal.not_found", "task base revision is missing");
        auto baseEnv = loadVersion(*rd.value(), *base.value());
        if (!baseEnv.ok()) return baseEnv.error();
        // A role never locks or unlocks, and never changes locked material of its base.
        if (enc->locks.hash != base.value()->lockHash)
            return R::fail("ws.journal.invalid", "the proposed version changes the locks of its base version");
        if (auto v = orch::lockViolations(baseEnv->score, in.proposed.score, {}); !v.empty())
            return R::fail("ws.journal.invalid", "the proposed version alters locked material (" + v.front() + ")");
    }
    auto candId = ids_->next<IdKind::Candidate>();
    auto propId = ids_->next<IdKind::Proposal>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!candId.ok()) return candId.error();
    if (!propId.ok()) return propId.error();
    if (!evtId.ok()) return evtId.error();
    // 2. One transaction; the attempt state is re-checked inside it.
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto chk = checkDispatched(w, in.attempt);
    if (!chk.ok()) return chk.error();
    for (const auto& b : enc->all())
        if (auto p = w.writeBlobs().put(b.kind, b.bytes); !p.ok()) return p.error();
    const std::string doc = candidateDocument(chk->task.baseRevision, chk->task.id, enc->envelope.hash);
    auto docRef = w.writeBlobs().put(BlobKind::Candidate, doc);
    if (!docRef.ok()) return docRef.error();
    std::optional<std::string> patchHash, responseHash;
    if (in.patch) {
        auto p = w.writeBlobs().put(BlobKind::Patch, *in.patch);
        if (!p.ok()) return p.error();
        patchHash = p->ref.hash;
    }
    if (in.rawResponse) {
        auto p = w.writeBlobs().put(BlobKind::Response, *in.rawResponse);
        if (!p.ok()) return p.error();
        responseHash = p->ref.hash;
    }
    const UtcTime t = now();
    CandidateRecord cand{candId.value(), chk->task.id, in.attempt, chk->task.baseRevision, docRef->ref.hash, patchHash,
                         CandidateValidation::Valid, in.metrics, in.provenance, t};
    ProposalRecord prop{propId.value(), cand.id, ProposalStatus::Pending, t, t};
    if (auto s = w.insertCandidate(cand); !s.ok()) return s.error();
    if (auto s = w.insertProposal(prop); !s.ok()) return s.error();
    if (auto s = w.transitionAttempt(in.attempt, DispatchState::Dispatched, DispatchState::Completed, in.usage, responseHash, t); !s.ok())
        return s.error();
    if (auto s = w.setTaskStatus(chk->task.id, TaskStatus::WaitingReview, chk->task.reason, t); !s.ok()) return s.error();
    EventRecord ev{evtId.value(), "candidate.received", cand.id.str(),
                   payload({{"attempt", Json(in.attempt.str())}, {"candidate", Json(cand.id.str())}, {"proposal", Json(prop.id.str())},
                            {"task", Json(chk->task.id.str())}}),
                   t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return Receipt{cand.id, prop.id, docRef->ref.hash, enc->envelope.hash, ev.id};
}

Status RequestJournal::recordFailure(const AttemptId& attempt, const std::string& code, const Usage& usage) {
    if (store_->readOnly()) return Status::fail("ws.service.read_only", "workspace is open read-only");
    if (!validCode(code)) return Status::fail("ws.journal.invalid", "diagnostic code must be 1..64 characters [a-z0-9._-]");
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto chk = checkDispatched(w, attempt);
    if (!chk.ok()) return chk.error();
    const UtcTime t = now();
    if (auto s = w.transitionAttempt(attempt, DispatchState::Dispatched, DispatchState::Failed, usage, std::nullopt, t); !s.ok()) return s;
    if (auto s = w.setTaskStatus(chk->task.id, TaskStatus::Failed, "response failed validation: " + code, t); !s.ok()) return s;
    EventRecord ev{evtId.value(), "attempt.failed", attempt.str(),
                   payload({{"attempt", Json(attempt.str())}, {"code", Json(code)}, {"task", Json(chk->task.id.str())}}), t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s;
    return w.commit();
}

Result<RecoveryReport> RequestJournal::recover() {
    using R = Result<RecoveryReport>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only; recovery needs a writable workspace");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto dispatched = w.attempts(DispatchState::Dispatched, 100000);
    if (!dispatched.ok()) return dispatched.error();
    RecoveryReport report;
    const UtcTime t = now();
    for (const auto& a : dispatched.value()) {
        auto c = w.candidateForAttempt(a.id);
        if (!c.ok()) return c.error();
        if (c.value()) continue;  // a committed candidate exists: nothing is uncertain
        auto evtId = ids_->next<IdKind::Event>();
        if (!evtId.ok()) return evtId.error();
        if (auto s = w.transitionAttempt(a.id, DispatchState::Dispatched, DispatchState::Uncertain, a.usage, std::nullopt, t); !s.ok())
            return s.error();
        if (auto s = w.setTaskStatus(a.task, TaskStatus::Uncertain, "request outcome unknown after restart", t); !s.ok()) return s.error();
        EventRecord ev{evtId.value(), "attempt.uncertain", a.id.str(),
                       payload({{"attempt", Json(a.id.str())}, {"reason", Json("dispatched without a committed result")},
                                {"task", Json(a.task.str())}}),
                       t};
        if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
        report.markedUncertain.push_back(a.id);
    }
    if (report.markedUncertain.empty()) return report;  // nothing written; the transaction rolls back
    if (auto s = w.commit(); !s.ok()) return s.error();
    return report;
}

Result<std::vector<ProposalRecord>> RequestJournal::availableProposals(std::size_t limit) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->proposals(ProposalStatus::Pending, limit);
}

Result<AvailableProposal> RequestJournal::proposal(const ProposalId& id) {
    using R = Result<AvailableProposal>;
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto p = rd.value()->proposal(id);
    if (!p.ok()) return p.error();
    if (!p.value()) return R::fail("ws.journal.not_found", "no proposal " + id.str());
    auto c = rd.value()->candidate(p.value()->candidate);
    if (!c.ok()) return c.error();
    if (!c.value()) return R::fail("ws.journal.not_found", "no candidate " + p.value()->candidate.str());
    const BlobStore& blobs = rd.value()->blobs();
    auto doc = blobs.get(c.value()->resultHash, BlobKind::Candidate);
    if (!doc.ok()) return doc.error();
    auto j = Json::parse(doc.value());
    if (!j.ok() || j.value()["schema"].asString() != "mg.candidate/1") return R::fail("ws.journal.invalid", "candidate document is malformed");
    const std::string envHash = j.value()["envelope"].asString();
    auto envBytes = blobs.get(envHash, BlobKind::Envelope);
    if (!envBytes.ok()) return envBytes.error();
    auto env = decodeEnvelope(envBytes.value(), [&](const std::string& h) -> std::optional<std::string> {
        auto g = blobs.get(h);
        if (g.ok()) return g.value();
        return std::nullopt;
    });
    if (!env.ok()) return env.error();
    return AvailableProposal{*p.value(), *c.value(), std::move(env).take(), envHash};
}

}  // namespace mg::ws
