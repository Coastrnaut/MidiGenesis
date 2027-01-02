// Request journal (MG-339). See include/midigenesis/workspace/request_journal.h and
// specs/339-mg-339-durable-proposal-receipt/contracts/request-journal.md.
#include "midigenesis/workspace/request_journal.h"

#include <algorithm>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/provider_budget.h"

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

// The checks every proposed version of a landing passes against its task's base (MG-339, MG-3561; MG-2986 runs them
// for the provider alternate too).
Status checkAgainstBase(const RevisionEnvelope& baseEnv, const RevisionRecord& base, const EncodedEnvelope& enc,
                        const RevisionEnvelope& proposed, const char* what) {
    const std::string w(what);
    if (enc.locks.hash != base.lockHash) return Status::fail("ws.journal.invalid", "the " + w + " changes the locks of its base version");
    if (auto v = orch::lockViolations(baseEnv.score, proposed.score, {}); !v.empty())
        return Status::fail("ws.journal.invalid", "the " + w + " alters locked material (" + orch::lockKeyInWords(baseEnv.score, proposed.score, v.front()) + ")");
    if (auto st = orch::checkHeardAsBefore(baseEnv.score, proposed.score); !st.ok()) return Status::fail("ws.journal.invalid", st.error().message);
    return okStatus();
}

// MG-2986: the link keys are written by the journal only; a caller-written one is refused.
constexpr const char* kLinkKeys[] = {"source", "alternate", "alternate_of"};

Status noLinkKeys(const std::string& provenance, const char* what) {
    auto j = Json::parse(provenance);
    for (const char* k : kLinkKeys)
        if (j.value().contains(k)) return Status::fail("ws.journal.invalid", std::string(what) + " must not set the journal's link key '" + k + "'");
    return okStatus();
}

Result<std::string> withLinks(const std::string& provenance, std::initializer_list<std::pair<const char*, std::string>> keys, const char* what) {
    Json j = Json::parse(provenance).value();
    for (const auto& [k, v] : keys) j[std::string(k)] = Json(v);
    std::string out = j.dump();
    if (out.size() > kMaxProvenanceBytes)
        return Result<std::string>::fail("ws.journal.invalid", std::string(what) + " exceeds " + std::to_string(kMaxProvenanceBytes) + " bytes with the journal's link keys");
    return out;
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

// MG-341: record how much of the response arrived (only when the attempt has an MG-340 journal entry).
Status markResponse(StoreTransaction& w, const AttemptId& attempt, ResponseState state, UtcTime t) {
    auto e = w.journalEntry(attempt);
    if (!e.ok()) return e.error();
    if (!e.value()) return okStatus();
    JournalEntry entry = *e.value();
    entry.responseState = state;
    entry.updatedAt = t;
    return w.updateJournalEntry(entry);
}

std::string payload(std::initializer_list<std::pair<const char*, Json>> fields) {
    Json j = Json::object();
    j["actor"] = "system";
    for (const auto& [k, v] : fields) j[k] = v;
    return j.dump();
}

// ---- Integration with the MG-357 task lifecycle and the MG-359 session service ----
// A task of an orchestration session (session policy mg.session/1) has exactly one authority for its state: the replay
// of its append-only task.transition events, with tasks.status as the projection. The journal therefore never writes
// such a task's status directly: it appends the lifecycle move (permitted actor per the MG-357 table, next sequence)
// and the projection in the caller's transaction, or, when no legal move exists, leaves the task alone and records the
// outcome as a journal fact only. Tasks outside orchestration sessions (ad-hoc journal tasks with no lifecycle history)
// keep the MG-339..341 projection.
enum class TaskEffect { Legacy, Moved, Unchanged, NoLegalMove, KeptByCaller };

std::string_view taskEffectName(TaskEffect e) {
    switch (e) {
        case TaskEffect::Legacy: return "legacy";
        case TaskEffect::Moved: return "moved";
        case TaskEffect::Unchanged: return "unchanged";
        case TaskEffect::NoLegalMove: return "no_legal_move";
        case TaskEffect::KeptByCaller: return "kept_by_caller";
    }
    return "legacy";
}

Result<bool> lifecycleManaged(StoreReader& rd, const SessionId& session) {
    auto s = rd.session(session);
    if (!s.ok()) return s.error();
    if (!s.value()) return false;
    auto policy = Json::parse(s.value()->policy);
    return policy.ok() && policy.value().isObject() && policy.value()["schema"].asString() == orch::kSessionPolicySchema;
}

bool sessionClosed(SessionStatus s) { return s == SessionStatus::Completed || s == SessionStatus::Cancelled; }

struct TaskMove {
    orch::TaskState to = orch::TaskState::Queued;
    orch::TaskActor actor = orch::TaskActor::systemActor();
    std::string reason;
    TaskStatus legacyStatus = TaskStatus::Queued;  // ad-hoc tasks only
    std::string legacyReason;
};

// Applies `m` inside the open transaction. Errors: orch.session.corrupt (an orchestration session that does not replay:
// nothing is written), ws.store.*.
Result<TaskEffect> driveTask(StoreTransaction& w, IdGenerator& ids, const TaskRecord& task, const TaskMove& m, UtcTime t) {
    auto managed = lifecycleManaged(w, task.session);
    if (!managed.ok()) return managed.error();
    if (!managed.value()) {
        if (auto s = w.setTaskStatus(task.id, m.legacyStatus, m.legacyReason, t); !s.ok()) return s.error();
        return TaskEffect::Legacy;
    }
    auto view = orch::loadSessionFrom(w, task.session);
    if (!view.ok()) return view.error();
    const orch::SessionTaskView* tv = view.value().task(task.id);
    if (!tv) return fail<TaskEffect>("orch.session.corrupt", "task is missing from its session");
    if (tv->state == m.to) return TaskEffect::Unchanged;
    const SessionStatus st = view.value().record.status;
    if (sessionClosed(st)) return TaskEffect::NoLegalMove;
    if ((st == SessionStatus::Paused || st == SessionStatus::Interrupted) && m.actor.kind != orch::TaskActorKind::User &&
        !(m.actor.kind == orch::TaskActorKind::System && m.to == orch::TaskState::Cancelled))
        return TaskEffect::NoLegalMove;  // the same rule as SessionService::transition
    if (!orch::checkTaskTransition(tv->state, m.to, m.actor).ok()) return TaskEffect::NoLegalMove;
    auto tr = orch::makeTaskTransition(task.id, tv->transitionCount() + 1, tv->state, m.to, m.actor, m.reason);
    if (!tr.ok()) return tr.error();
    auto evtId = ids.next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    const TaskStatus projected = taskStatusFromName(orch::workspaceStatusOf(m.to)).value_or(TaskStatus::Failed);
    if (auto s = w.setTaskStatus(task.id, projected, tr.value().reason, t); !s.ok()) return s.error();
    EventRecord ev{evtId.value(), "task.transition", task.id.str(), orch::taskTransitionToJson(tr.value()).dump(), t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    return TaskEffect::Moved;
}

// Adds the lifecycle effect to a journal event payload (orchestration tasks only: ad-hoc payloads stay as they were).
std::string withEffect(std::string payloadText, TaskEffect e) {
    if (e == TaskEffect::Legacy) return payloadText;
    auto j = Json::parse(payloadText);
    if (!j.ok()) return payloadText;
    Json out = j.value();
    out["task_lifecycle"] = Json(std::string(taskEffectName(e)));
    return out.dump();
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
    // MG-2986: an alternate exists only beside a native fallback; link keys belong to the journal.
    std::optional<Result<EncodedEnvelope>> altEnc;
    if (in.alternate) {
        if (!in.nativeFallback) return R::fail("ws.journal.invalid", "a provider alternate is kept only beside a native fallback result");
        if (auto s = jsonObject(in.alternate->provenance, kMaxProvenanceBytes, "alternate provenance"); !s.ok()) return s.error();
        if (auto s = noLinkKeys(in.alternate->provenance, "alternate provenance"); !s.ok()) return s.error();
        altEnc = encodeEnvelope(in.alternate->proposed);
        if (!altEnc->ok())
            return R::fail("ws.journal.invalid", "alternate version is invalid: " + altEnc->error().code + ": " + altEnc->error().message);
    }
    if (in.nativeFallback)
        if (auto s = noLinkKeys(in.provenance, "provenance"); !s.ok()) return s.error();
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
        // A role never locks or unlocks, and never changes locked material of its base (MG-3561: heard as before).
        if (auto st = checkAgainstBase(baseEnv.value(), *base.value(), enc.value(), in.proposed, "proposed version"); !st.ok()) return st.error();
        if (altEnc)
            if (auto st = checkAgainstBase(baseEnv.value(), *base.value(), altEnc->value(), in.alternate->proposed, "alternate version"); !st.ok()) return st.error();
    }
    auto candId = ids_->next<IdKind::Candidate>();
    auto propId = ids_->next<IdKind::Proposal>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!candId.ok()) return candId.error();
    if (!propId.ok()) return propId.error();
    if (!evtId.ok()) return evtId.error();
    std::optional<CandidateId> altCandId;
    std::optional<ProposalId> altPropId;
    if (in.alternate) {
        auto c = ids_->next<IdKind::Candidate>();
        auto p = ids_->next<IdKind::Proposal>();
        if (!c.ok()) return c.error();
        if (!p.ok()) return p.error();
        altCandId = c.value();
        altPropId = p.value();
    }
    // MG-2986: provenance links (only when the landing is a native fallback; otherwise stored exactly as given).
    std::string mainProv = in.provenance, altProv;
    if (in.nativeFallback) {
        auto m = in.alternate ? withLinks(in.provenance, {{"source", "native_fallback"}, {"alternate", altCandId->str()}}, "provenance")
                              : withLinks(in.provenance, {{"source", "native_fallback"}}, "provenance");
        if (!m.ok()) return m.error();
        mainProv = m.value();
    }
    if (in.alternate) {
        auto a = withLinks(in.alternate->provenance, {{"source", "provider"}, {"alternate_of", candId.value().str()}}, "alternate provenance");
        if (!a.ok()) return a.error();
        altProv = a.value();
    }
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
                         CandidateValidation::Valid, in.metrics, mainProv, t};
    ProposalRecord prop{propId.value(), cand.id, ProposalStatus::Pending, t, t};
    if (auto s = w.insertCandidate(cand); !s.ok()) return s.error();
    if (auto s = w.insertProposal(prop); !s.ok()) return s.error();
    std::optional<std::string> altDocHash;
    if (in.alternate) {  // MG-2986: the provider alternate, same task and attempt, its own pending proposal
        for (const auto& b : (*altEnc)->all())
            if (auto p = w.writeBlobs().put(b.kind, b.bytes); !p.ok()) return p.error();
        auto altDoc = w.writeBlobs().put(BlobKind::Candidate, candidateDocument(chk->task.baseRevision, chk->task.id, (*altEnc)->envelope.hash));
        if (!altDoc.ok()) return altDoc.error();
        altDocHash = altDoc->ref.hash;
        CandidateRecord altCand{*altCandId, chk->task.id, in.attempt, chk->task.baseRevision, *altDocHash, std::nullopt,
                                CandidateValidation::Valid, "{}", altProv, t};
        ProposalRecord altProp{*altPropId, altCand.id, ProposalStatus::Pending, t, t};
        if (auto s = w.insertCandidate(altCand); !s.ok()) return s.error();
        if (auto s = w.insertProposal(altProp); !s.ok()) return s.error();
    }
    if (auto s = w.transitionAttempt(in.attempt, DispatchState::Dispatched, DispatchState::Completed, in.usage, responseHash, t); !s.ok())
        return s.error();
    // Lifecycle: running -> waiting_approval (submit_for_review) or uncertain -> waiting_approval (reconcile), by the system.
    auto effect = driveTask(w, *ids_, chk->task,
                            {orch::TaskState::WaitingApproval, orch::TaskActor::systemActor(), "result received (" + in.attempt.str() + ")",
                             TaskStatus::WaitingReview, chk->task.reason},
                            t);
    if (!effect.ok()) return effect.error();
    if (auto s = markResponse(w, in.attempt, ResponseState::Complete, t); !s.ok()) return s.error();  // MG-341
    std::string evPayload = in.alternate ? payload({{"alternate_candidate", Json(altCandId->str())}, {"alternate_proposal", Json(altPropId->str())},
                                                    {"attempt", Json(in.attempt.str())}, {"candidate", Json(cand.id.str())},
                                                    {"proposal", Json(prop.id.str())}, {"task", Json(chk->task.id.str())}})
                                         : payload({{"attempt", Json(in.attempt.str())}, {"candidate", Json(cand.id.str())}, {"proposal", Json(prop.id.str())},
                                                    {"task", Json(chk->task.id.str())}});
    EventRecord ev{evtId.value(), "candidate.received", cand.id.str(), withEffect(std::move(evPayload), effect.value()), t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return Receipt{cand.id, prop.id, docRef->ref.hash, enc->envelope.hash, ev.id, altCandId, altPropId};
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
    const std::string why = "response failed validation: " + code;
    auto effect = driveTask(w, *ids_, chk->task, {orch::TaskState::Failed, orch::TaskActor::systemActor(), why, TaskStatus::Failed, why}, t);
    if (!effect.ok()) return effect.error();
    if (auto s = markResponse(w, attempt, ResponseState::Complete, t); !s.ok()) return s;  // MG-341
    EventRecord ev{evtId.value(), "attempt.failed", attempt.str(),
                   withEffect(payload({{"attempt", Json(attempt.str())}, {"code", Json(code)}, {"task", Json(chk->task.id.str())}}), effect.value()), t};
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
        auto task = w.task(a.task);
        if (!task.ok()) return task.error();
        if (!task.value()) return R::fail("ws.journal.not_found", "no task " + a.task.str());
        const std::string why = "request outcome unknown after restart";
        // Lifecycle: running -> uncertain (mark_uncertain, system); a task the session service already moved stays.
        auto effect = driveTask(w, *ids_, *task.value(), {orch::TaskState::Uncertain, orch::TaskActor::systemActor(), why, TaskStatus::Uncertain, why}, t);
        if (!effect.ok()) return effect.error();
        EventRecord ev{evtId.value(), "attempt.uncertain", a.id.str(),
                       withEffect(payload({{"attempt", Json(a.id.str())}, {"reason", Json("dispatched without a committed result")},
                                           {"task", Json(a.task.str())}}),
                                  effect.value()),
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

// ---------------- MG-340 request intent ----------------

namespace {
bool isDigest(const std::string& d) {
    return d.size() == 64 && std::all_of(d.begin(), d.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

// The ledger row a journal entry links (migration 0006), or none.
Result<std::optional<ProviderAttemptRecord>> linkedProviderAttempt(StoreReader& rd, const std::optional<JournalEntry>& e) {
    if (!e || !e->providerAttempt) return std::optional<ProviderAttemptRecord>{};
    auto pa = rd.providerAttempt(*e->providerAttempt);
    if (!pa.ok()) return pa.error();
    if (!pa.value()) return Result<std::optional<ProviderAttemptRecord>>::fail("ws.journal.not_found", "linked provider attempt is missing");
    return pa.value();
}

Result<JournalBudgetUsage> usageOf(StoreReader& rd, const SessionId& session) {
    auto attempts = rd.attemptsForSession(session);
    if (!attempts.ok()) return attempts.error();
    JournalBudgetUsage u;
    for (const auto& a : attempts.value()) {
        auto e = rd.journalEntry(a.id);
        if (!e.ok()) return e.error();
        auto linked = linkedProviderAttempt(rd, e.value());
        if (!linked.ok()) return linked.error();
        if (linked.value()) {
            // One accounting truth: the money of a linked request lives in the provider ledger row only.
            const ProviderAttemptRecord& pa = *linked.value();
            u.countedMicros += attemptCharge(pa).costMicros.value_or(0);
            if (attemptStateOpen(pa.state) || pa.state == AttemptState::Uncertain) u.reservedOpenMicros += pa.reservedCostMicros.value_or(0);
            if (pa.usageKnown && pa.costMicros) u.knownSpentMicros += *pa.costMicros;
            ++u.attempts;
            continue;
        }
        u.countedMicros += countedMicros(a, e.value());
        if (a.state == DispatchState::Intent || a.state == DispatchState::Dispatched || a.state == DispatchState::Uncertain)
            u.reservedOpenMicros += a.reservedBudgetMicros;
        if (a.usage.known && a.usage.costMicros) u.knownSpentMicros += *a.usage.costMicros;
        ++u.attempts;
    }
    return u;
}
}  // namespace

std::int64_t countedMicros(const AttemptRecord& a, const std::optional<JournalEntry>& e) {
    switch (a.state) {
        case DispatchState::Intent:
        case DispatchState::Dispatched:
        case DispatchState::Uncertain: return a.reservedBudgetMicros;
        case DispatchState::Completed:
        case DispatchState::Failed:
            return a.usage.known && a.usage.costMicros ? *a.usage.costMicros : a.reservedBudgetMicros;
        case DispatchState::Cancelled:
            // A request that was ever dispatched may have been billed: it keeps counting its reservation.
            return e && e->dispatchedAt ? (a.usage.known && a.usage.costMicros ? *a.usage.costMicros : a.reservedBudgetMicros) : 0;
    }
    return a.reservedBudgetMicros;
}

Result<Intent> RequestJournal::recordIntent(const IntentInput& in) {
    using R = Result<Intent>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (tracker_ && !tracker_->criticalPersistenceAvailable())
        return R::fail("ws.journal.persistence", "saving is failing; no paid request is started until a save succeeds");
    if (!isDigest(in.requestDigest)) return R::fail("ws.journal.invalid", "request digest must be 64 lowercase hex characters");
    if (in.reserveMicros < 0) return R::fail("ws.journal.invalid", "a reservation cannot be negative");
    if (in.budgetLimitMicros && *in.budgetLimitMicros < 0) return R::fail("ws.journal.invalid", "a budget limit cannot be negative");
    auto attemptId = ids_->next<IdKind::Attempt>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!attemptId.ok()) return attemptId.error();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto task = w.task(in.task);
    if (!task.ok()) return task.error();
    if (!task.value()) return R::fail("ws.journal.not_found", "no task " + in.task.str());
    if (in.retryOf) {
        auto prev = w.attempt(*in.retryOf);
        if (!prev.ok()) return prev.error();
        if (!prev.value()) return R::fail("ws.journal.not_found", "no attempt " + in.retryOf->str() + " to retry");
    }
    std::int64_t linkedReserve = 0;
    if (in.providerAttempt) {
        if (in.reserveMicros != 0)
            return R::fail("ws.journal.invalid", "a request linked to a provider ledger attempt keeps no reservation of its own");
        auto pa = w.providerAttempt(*in.providerAttempt);
        if (!pa.ok()) return pa.error();
        if (!pa.value()) return R::fail("ws.journal.not_found", "no provider attempt " + in.providerAttempt->str());
        if (pa.value()->state != AttemptState::Reserved)
            return R::fail("ws.journal.state", "provider attempt " + in.providerAttempt->str() + " is " +
                                                   std::string(attemptStateName(pa.value()->state)) + "; only a fresh reservation can be linked");
        linkedReserve = attemptCharge(*pa.value()).costMicros.value_or(0);
    }
    auto usage = usageOf(w, task.value()->session);
    if (!usage.ok()) return usage.error();
    const std::int64_t counted = usage->countedMicros + in.reserveMicros + linkedReserve;
    if (in.budgetLimitMicros && counted > *in.budgetLimitMicros)
        return R::fail("ws.journal.budget", "the reservation of " + std::to_string(in.reserveMicros) + " would raise the session's usage to " +
                                                std::to_string(counted) + " above its limit of " + std::to_string(*in.budgetLimitMicros));
    if (in.budgetLimitMicros)
        if (auto s = w.whole(); !s.ok()) return s.error();  // MG-5313: what can't be read counts against the limit too
    const UtcTime t = now();
    AttemptRecord a{attemptId.value(), in.task, DispatchState::Intent, in.reserveMicros, {}, std::nullopt, t, t};
    JournalEntry e{a.id, in.billable, in.requestDigest, in.retryOf, std::nullopt, ResponseState::None, std::nullopt, std::nullopt, t, t,
                   in.providerAttempt};
    if (auto s = w.insertAttempt(a); !s.ok()) return s.error();
    if (auto s = w.insertJournalEntry(e); !s.ok()) return s.error();
    EventRecord ev{evtId.value(), "attempt.intent", a.id.str(),
                   payload({{"billable", Json(in.billable)}, {"provider_attempt", in.providerAttempt ? Json(in.providerAttempt->str()) : Json()},
                            {"reserved_micros", Json(in.reserveMicros)},
                            {"retry_of", in.retryOf ? Json(in.retryOf->str()) : Json()}, {"task", Json(in.task.str())}}),
                   t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return Intent{a.id, ev.id, counted};
}

Result<DispatchPermit> RequestJournal::beginDispatch(const AttemptId& attempt) {
    using R = Result<DispatchPermit>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto a = w.attempt(attempt);
    if (!a.ok()) return a.error();
    if (!a.value()) return R::fail("ws.journal.not_found", "no attempt " + attempt.str());
    if (a.value()->state != DispatchState::Intent)
        return R::fail("ws.journal.state", "attempt " + attempt.str() + " is " + std::string(dispatchStateName(a.value()->state)) +
                                               "; only a recorded, never-sent intent can be dispatched (once)");
    auto e = w.journalEntry(attempt);
    if (!e.ok()) return e.error();
    if (!e.value()) return R::fail("ws.journal.not_found", "attempt " + attempt.str() + " has no recorded intent");
    const UtcTime t = now();
    JournalEntry entry = *e.value();
    entry.dispatchedAt = t;
    entry.updatedAt = t;
    if (auto s = w.transitionAttempt(attempt, DispatchState::Intent, DispatchState::Dispatched, a.value()->usage, std::nullopt, t); !s.ok())
        return s.error();
    if (auto s = w.updateJournalEntry(entry); !s.ok()) return s.error();
    auto task = w.task(a.value()->task);
    if (!task.ok()) return task.error();
    if (!task.value()) return R::fail("ws.journal.not_found", "no task " + a.value()->task.str());
    auto managed = lifecycleManaged(w, task.value()->session);
    if (!managed.ok()) return managed.error();
    std::string dispatchedPayload = payload({{"attempt", Json(attempt.str())}});
    if (!managed.value()) {
        if (auto s = w.setTaskStatus(task.value()->id, TaskStatus::Running, "", t); !s.ok()) return s.error();
    } else {
        // An orchestration task is sent only while it is running (or ready: the system starts it here) in an active
        // session; nothing is sent for a queued, waiting, finished, paused or interrupted task.
        auto view = orch::loadSessionFrom(w, task.value()->session);
        if (!view.ok()) return view.error();
        const orch::SessionTaskView* tv = view.value().task(task.value()->id);
        if (!tv) return R::fail("orch.session.corrupt", "task is missing from its session");
        if (view.value().record.status != SessionStatus::Active)
            return R::fail("ws.journal.task_state", "the orchestration session is " + std::string(sessionStatusName(view.value().record.status)) +
                                                        "; nothing is sent until it is active");
        std::uint32_t count = tv->transitionCount();
        TaskEffect effect = TaskEffect::Unchanged;
        if (tv->state == orch::TaskState::Ready) {
            auto moved = driveTask(w, *ids_, *task.value(),
                                   {orch::TaskState::Running, orch::TaskActor::systemActor(), "request dispatched (" + attempt.str() + ")",
                                    TaskStatus::Running, ""},
                                   t);
            if (!moved.ok()) return moved.error();
            effect = moved.value();
            if (effect == TaskEffect::Moved) ++count;
        }
        if (tv->state != orch::TaskState::Running && effect != TaskEffect::Moved)
            return R::fail("ws.journal.task_state", "the task is " + std::string(orch::taskStateName(tv->state)) +
                                                        "; a request is sent only for a running task");
        // MG-359 dispatch intent after the current transition count: the restart rule then marks the task uncertain.
        auto intentEvt = ids_->next<IdKind::Event>();
        if (!intentEvt.ok()) return intentEvt.error();
        Json ip = Json::object();
        ip["afterSequence"] = Json(static_cast<std::int64_t>(count));
        ip["attempt"] = Json(attempt.str());
        if (auto s = w.appendEvent(EventRecord{intentEvt.value(), "task.dispatch_intent", task.value()->id.str(), ip.dump(), t}); !s.ok())
            return s.error();
        dispatchedPayload = withEffect(dispatchedPayload, effect);
    }
    EventRecord ev{evtId.value(), "attempt.dispatched", attempt.str(), dispatchedPayload, t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return DispatchPermit(attempt, entry.requestDigest);
}

Status RequestJournal::dispatch(const AttemptId& attempt, const std::function<Status(DispatchPermit)>& send) {
    if (!send) return Status::fail("ws.journal.invalid", "no sender");  // checked first: a mark is never left without a sender
    auto permit = beginDispatch(attempt);
    if (!permit.ok()) return permit.error();  // nothing was sent
    return send(std::move(permit).take());    // the sender owns the only permit
}

Result<JournalBudgetUsage> RequestJournal::budgetUsage(const SessionId& session, Status* whole) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto usage = usageOf(*rd.value(), session);
    if (whole) *whole = rd.value()->whole();
    return usage;
}

Result<std::int64_t> RequestJournal::accountedMicros(const SessionId& session, std::string_view budgetLabel) {
    using R = Result<std::int64_t>;
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    StoreReader& r = *rd.value();
    auto budget = r.sessionBudget(budgetLabel);
    if (!budget.ok()) return budget.error();
    if (!budget.value()) return R::fail("ws.budget.no_session", "no session budget '" + std::string(budgetLabel) + "'");
    auto ledgerAttempts = r.providerAttempts(budget.value()->id);
    if (!ledgerAttempts.ok()) return ledgerAttempts.error();
    // Ledger rows: each counted once by the ledger's own rule (sumUsage is what ProviderBudgetLedger::usage reports).
    std::int64_t total = sumUsage(ledgerAttempts.value()).knownCostMicros;
    auto attempts = r.attemptsForSession(session);
    if (!attempts.ok()) return attempts.error();
    for (const auto& a : attempts.value()) {
        auto e = r.journalEntry(a.id);
        if (!e.ok()) return e.error();
        if (e.value() && e.value()->providerAttempt) {
            // Linked to a ledger row: already in `total` when it belongs to this budget; a link into another budget is
            // charged there, never here.
            continue;
        }
        total += countedMicros(a, e.value());
    }
    return total;
}

// ---------------- MG-341 in-flight uncertainty ----------------

std::string_view outcomeName(Outcome o) {
    switch (o) {
        case Outcome::NeverSent: return "never_sent";
        case Outcome::InFlight: return "in_flight";
        case Outcome::Unknown: return "unknown";
        case Outcome::ResponseIncomplete: return "response_incomplete";
        case Outcome::Committed: return "committed";
        case Outcome::Failed: return "failed";
        case Outcome::Cancelled: return "cancelled";
    }
    return "unknown";
}

Outcome classifyOutcome(const AttemptRecord& a, const std::optional<JournalEntry>& e, bool hasCandidate) {
    switch (a.state) {
        case DispatchState::Intent: return Outcome::NeverSent;
        case DispatchState::Dispatched: return Outcome::InFlight;
        case DispatchState::Uncertain: return Outcome::Unknown;
        case DispatchState::Failed:
            return e && e->responseState == ResponseState::Incomplete ? Outcome::ResponseIncomplete : Outcome::Failed;
        case DispatchState::Completed: return hasCandidate ? Outcome::Committed : Outcome::Failed;  // never "saved" without a candidate
        case DispatchState::Cancelled: return Outcome::Cancelled;
    }
    return Outcome::Unknown;
}

namespace {
std::vector<Resolution> choicesFor(Outcome o) {
    if (o == Outcome::NeverSent) return {Resolution::Send, Resolution::Abandon};
    if (o == Outcome::Unknown || o == Outcome::ResponseIncomplete) return {Resolution::Retry, Resolution::Abandon};
    return {};
}

std::string explain(Outcome o, bool billable) {
    switch (o) {
        case Outcome::NeverSent: return "This request was never sent. Nothing was charged.";
        case Outcome::Unknown:
            return billable ? "The request was sent but no answer was saved. It may already have been charged; retrying may charge again."
                            : "The request was sent but no answer was saved. No charge applies (non-billable endpoint).";
        case Outcome::ResponseIncomplete:
            return billable ? "Only part of the answer arrived. It may have been charged; retrying may charge again."
                            : "Only part of the answer arrived. No charge applies (non-billable endpoint).";
        default: return {};
    }
}

struct Classified {
    AttemptRecord attempt;
    std::optional<JournalEntry> entry;
    Outcome outcome = Outcome::Unknown;
};

Result<Classified> classify(StoreReader& rd, const AttemptRecord& a) {
    auto e = rd.journalEntry(a.id);
    if (!e.ok()) return e.error();
    auto c = rd.candidateForAttempt(a.id);
    if (!c.ok()) return c.error();
    return Classified{a, e.value(), classifyOutcome(a, e.value(), c.value().has_value())};
}
}  // namespace

Status RequestJournal::recordIncomplete(const AttemptId& attempt, const std::string& code, const Usage& usage) {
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
    const std::string why = "incomplete response: " + code;
    auto effect = driveTask(w, *ids_, chk->task, {orch::TaskState::Failed, orch::TaskActor::systemActor(), why, TaskStatus::Failed, why}, t);
    if (!effect.ok()) return effect.error();
    if (auto s = markResponse(w, attempt, ResponseState::Incomplete, t); !s.ok()) return s;
    EventRecord ev{evtId.value(), "attempt.incomplete", attempt.str(),
                   withEffect(payload({{"attempt", Json(attempt.str())}, {"code", Json(code)}, {"task", Json(chk->task.id.str())}}), effect.value()), t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s;
    return w.commit();
}

Result<std::vector<PendingDecision>> RequestJournal::pendingDecisions(std::size_t limit) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto all = rd.value()->attempts(std::nullopt, 100000);
    if (!all.ok()) return all.error();
    std::vector<PendingDecision> out;
    for (const auto& a : all.value()) {
        if (out.size() >= limit) break;
        auto c = classify(*rd.value(), a);
        if (!c.ok()) return c.error();
        auto choices = choicesFor(c->outcome);
        if (choices.empty()) continue;
        if (c->entry && c->entry->resolution) continue;  // already decided by the person
        const bool billable = c->entry ? c->entry->billable : true;  // unknown provenance is treated as billable
        out.push_back({a, c->outcome, billable, std::move(choices), explain(c->outcome, billable)});
    }
    return out;
}

Result<ResolveResult> RequestJournal::resolve(const AttemptId& attempt, Resolution choice, const Actor& actor, const ResolveOptions& options) {
    using R = Result<ResolveResult>;
    if (actor.kind != ActorKind::User) return R::fail("ws.journal.not_permitted", "only the person can decide about an uncertain request");
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    auto evtId = ids_->next<IdKind::Event>();
    auto newAttempt = ids_->next<IdKind::Attempt>();
    auto intentEvt = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    if (!newAttempt.ok()) return newAttempt.error();
    if (!intentEvt.ok()) return intentEvt.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto a = w.attempt(attempt);
    if (!a.ok()) return a.error();
    if (!a.value()) return R::fail("ws.journal.not_found", "no attempt " + attempt.str());
    auto c = classify(w, *a.value());
    if (!c.ok()) return c.error();
    if (!c->entry) return R::fail("ws.journal.not_found", "attempt " + attempt.str() + " has no recorded intent");
    if (c->entry->resolution) {
        // MG-2451: a request already retried names its retry, so one decision never makes two new requests.
        std::string child;
        if (*c->entry->resolution == Resolution::Retry) {
            auto all = w.attempts(std::nullopt, 100000);
            if (all.ok())
                for (const auto& other : all.value()) {
                    auto je = w.journalEntry(other.id);
                    if (je.ok() && je.value() && je.value()->retryOf && *je.value()->retryOf == attempt) child = other.id.str();
                }
        }
        return R::fail("ws.journal.state", "attempt " + attempt.str() + " was already resolved" +
                                               (child.empty() ? std::string() : "; a retry already exists: " + child));
    }
    const auto offered = choicesFor(c->outcome);
    if (offered.empty())
        return R::fail("ws.journal.state", "attempt " + attempt.str() + " is " + std::string(outcomeName(c->outcome)) + "; nothing to decide");
    if (std::find(offered.begin(), offered.end(), choice) == offered.end())
        return R::fail("ws.journal.choice", std::string(resolutionName(choice)) + " is not offered for a " +
                                                std::string(outcomeName(c->outcome)) + " request");
    const UtcTime t = now();
    ResolveResult result{choice, attempt, std::nullopt, evtId.value()};
    TaskEffect taskEffect = TaskEffect::Legacy;  // Send moves no task
    if (choice == Resolution::Retry) {
        if (c->entry->billable && !options.acknowledgePossibleDuplicateCharge)
            return R::fail("ws.journal.confirmation", "retrying may charge again; the person must acknowledge the possible duplicate charge");
        const std::string digest = options.newRequestDigest.value_or(c->entry->requestDigest);
        const std::int64_t reserve = options.reserveMicros.value_or(a.value()->reservedBudgetMicros);
        if (!isDigest(digest) || reserve < 0) return R::fail("ws.journal.invalid", "retry digest or reservation is invalid");
        auto task = w.task(a.value()->task);
        if (!task.ok()) return task.error();
        if (!task.value()) return R::fail("ws.journal.not_found", "no task " + a.value()->task.str());
        auto usage = usageOf(w, task.value()->session);
        if (!usage.ok()) return usage.error();
        if (options.budgetLimitMicros && usage->countedMicros + reserve > *options.budgetLimitMicros)
            return R::fail("ws.journal.budget", "the retry's reservation would exceed the session's budget limit");
        if (options.budgetLimitMicros)
            if (auto s = w.whole(); !s.ok()) return s.error();  // MG-5313
        AttemptRecord na{newAttempt.value(), a.value()->task, DispatchState::Intent, reserve, {}, std::nullopt, t, t};
        JournalEntry ne{na.id, c->entry->billable, digest, attempt, std::nullopt, ResponseState::None, std::nullopt, std::nullopt, t, t};
        if (auto s = w.insertAttempt(na); !s.ok()) return s.error();
        if (auto s = w.insertJournalEntry(ne); !s.ok()) return s.error();
        // Lifecycle (the person's move): uncertain -> queued (retry_uncertain), failed -> queued (retry),
        // interrupted -> queued (resume). keepTaskStatus: the caller (MG-370/371 pause, cancel) moves the task itself.
        if (options.keepTaskStatus) {
            taskEffect = TaskEffect::KeptByCaller;
        } else {
            const std::string why = "explicit retry of " + attempt.str();
            auto effect = driveTask(w, *ids_, *task.value(), {orch::TaskState::Queued, orch::TaskActor::user(), why, TaskStatus::Queued, why}, t);
            if (!effect.ok()) return effect.error();
            taskEffect = effect.value();
        }
        EventRecord iev{intentEvt.value(), "attempt.intent", na.id.str(),
                        payload({{"billable", Json(ne.billable)}, {"reserved_micros", Json(reserve)}, {"retry_of", Json(attempt.str())},
                                 {"task", Json(na.task.str())}}),
                        t};
        if (auto s = w.appendEvent(iev); !s.ok()) return s.error();
        result.retryAttempt = na.id;
    } else if (choice == Resolution::Abandon) {
        if (a.value()->state == DispatchState::Intent || a.value()->state == DispatchState::Uncertain)
            if (auto s = w.transitionAttempt(attempt, a.value()->state, DispatchState::Cancelled, a.value()->usage, std::nullopt, t); !s.ok())
                return s.error();
        if (options.keepTaskStatus) {
            taskEffect = TaskEffect::KeptByCaller;  // the caller moves the task through its session (MG-370/371)
        } else {
            auto task = w.task(a.value()->task);
            if (!task.ok()) return task.error();
            if (!task.value()) return R::fail("ws.journal.not_found", "no task " + a.value()->task.str());
            const std::string why = "abandoned by the person";
            auto effect = driveTask(w, *ids_, *task.value(), {orch::TaskState::Cancelled, orch::TaskActor::user(), why, TaskStatus::Cancelled, why}, t);
            if (!effect.ok()) return effect.error();
            taskEffect = effect.value();
        }
    }
    JournalEntry entry = *c->entry;
    entry.resolution = choice;
    entry.resolvedBy = actor.label();
    entry.updatedAt = t;
    if (auto s = w.updateJournalEntry(entry); !s.ok()) return s.error();
    EventRecord ev{evtId.value(), "attempt.resolved", attempt.str(),
                   withEffect(payload({{"attempt", Json(attempt.str())}, {"by", Json(actor.label())},
                                       {"outcome", Json(std::string(outcomeName(c->outcome)))},
                                       {"resolution", Json(std::string(resolutionName(choice)))},
                                       {"retry_attempt", result.retryAttempt ? Json(result.retryAttempt->str()) : Json()}}),
                              taskEffect),
                   t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return result;
}

}  // namespace mg::ws
