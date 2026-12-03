// Qt-free durable proposal receipt check (MG-339): links only mg_core, runs in every preset including core-only.
// On the memory reference store: a receipt stores the proposed version, candidate (with its attempt), pending proposal,
// attempt outcome, task status and event as one unit and is returned only after commit; the stored candidate restores
// exactly (envelope hash, provenance); every refusal stores nothing; an injected commit failure leaves no candidate and
// the attempt dispatched; recordFailure stores only a code; unknown usage stays unknown; recovery marks dispatched
// attempts without a candidate uncertain, is idempotent and never touches completed attempts.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition score(int offset, bool lockFirst = false) {
    mg::Composition c;
    c.title = "Receipt";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60 + i + (i > 0 ? offset : 0);  // the first note (locked in some tests) never moves
        n.locked = lockFirst && i == 0;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct World {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    TaskId task;
    IdGenerator ids;
};

// A workspace whose head is `base`, one session and task on it, and `n` dispatched attempts.
std::vector<AttemptId> setup(World& w, mg::Composition base, int n) {
    w.svc.emplace(WorkspaceService::create(w.store, "receipt").value());
    auto head = w.svc->snapshot("main").value();
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head.token.str();
    r.proposed = envelopeFromScore(std::move(base)).value();
    r.kind = ChangeKind::LockChange;
    r.reason = "base";
    auto committed = w.svc->commit(r, Actor::user()).value();
    auto tx = std::move(w.store.write()).take();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{w.ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{w.ids.next<IdKind::Task>().value(), s.id, "harmony", "bars 1-2", committed.revision, "[]", "[]", "claude-default", 4, 2,
                    TaskStatus::Running, "", t, t};
    (void)tx->insertSession(s);
    (void)tx->insertTask(task);
    std::vector<AttemptId> out;
    for (int i = 0; i < n; ++i) {
        AttemptRecord a{w.ids.next<IdKind::Attempt>().value(), task.id, DispatchState::Dispatched, 5000, {}, std::nullopt, t, t};
        (void)tx->insertAttempt(a);
        out.push_back(a.id);
    }
    (void)tx->commit();
    w.task = task.id;
    return out;
}

ReceiptInput receipt(const AttemptId& a, int offset, bool lockFirst = true) {
    ReceiptInput in;
    in.attempt = a;
    in.proposed = envelopeFromScore(score(offset, lockFirst)).value();
    in.metrics = "{\"voice_leading\":0.8}";
    in.provenance = "{\"model\":\"test-native\",\"profile\":\"claude-default\",\"role\":\"harmony\",\"seed\":4}";
    in.usage = Usage{true, 120, 340, 2100};
    return in;
}

AttemptRecord attemptOf(WorkspaceStore& s, const AttemptId& a) { return *s.read().value()->attempt(a).value(); }

int checkReceiptIsOneUnit() {
    World w;
    auto at = setup(w, score(0, true), 1);
    RequestJournal j(w.store);
    auto in = receipt(at[0], 0);
    in.proposed.score.tracks[0].notes[2].pitch = 72;  // a real change to an unlocked note
    in.rawResponse = std::string("{\"content\":\"opt-in raw response\"}");
    auto r = j.recordReceipt(in);
    CHECK(r.ok());
    CHECK(r->envelopeHash == envelopeHash(in.proposed));
    auto rd = std::move(w.store.read()).take();
    auto cand = rd->candidate(r->candidate).value();
    CHECK(cand && cand->attempt == at[0] && cand->task == w.task && cand->resultHash == r->candidateHash);
    CHECK(cand->provenance == in.provenance && cand->metrics == in.metrics && cand->validation == CandidateValidation::Valid);
    auto prop = rd->proposal(r->proposal).value();
    CHECK(prop && prop->status == ProposalStatus::Pending && prop->candidate == r->candidate);
    auto att = rd->attempt(at[0]).value();
    CHECK(att && att->state == DispatchState::Completed && att->usage.known && att->usage.costMicros == 2100 && att->responseHash);
    CHECK(rd->task(w.task).value()->status == TaskStatus::WaitingReview);
    CHECK(rd->candidateForAttempt(at[0]).value()->id == r->candidate);
    auto ev = rd->events(1).value();
    CHECK(ev.size() == 1 && ev[0].kind == "candidate.received" && ev[0].subject == r->candidate.str());
    // Exact restore through the journal.
    auto ap = j.proposal(r->proposal);
    CHECK(ap.ok() && ap->envelopeHash == r->envelopeHash && envelopeHash(ap->proposed) == r->envelopeHash);
    CHECK(ap->candidate.provenance == in.provenance);
    auto avail = j.availableProposals(10);
    CHECK(avail.ok() && avail->size() == 1 && avail->front().id == r->proposal);
    // Duplicate receipt for the same attempt: refused, nothing more stored.
    CHECK(CODE(j.recordReceipt(receipt(at[0], 1)), "ws.journal.state"));
    CHECK(j.availableProposals(10)->size() == 1);
    return 0;
}

int checkRefusalsStoreNothing() {
    World w;
    auto at = setup(w, score(0, true), 2);
    RequestJournal j(w.store);
    auto nothing = [&]() {
        auto rd = std::move(w.store.read()).take();
        return !rd->candidateForAttempt(at[0]).value() && rd->attempt(at[0]).value()->state == DispatchState::Dispatched &&
               rd->proposals(std::nullopt, 10).value().empty();
    };
    ReceiptInput missing = receipt(w.ids.next<IdKind::Attempt>().value(), 1);
    CHECK(CODE(j.recordReceipt(missing), "ws.journal.not_found"));
    // Lock violation against the task's base (locked first note changed).
    auto locked = receipt(at[0], 0);
    locked.proposed.score.tracks[0].notes[0].pitch = 99;
    locked.proposed = envelopeFromScore(locked.proposed.score).value();
    CHECK(CODE(j.recordReceipt(locked), "ws.journal.invalid"));
    auto bigProv = receipt(at[0], 1);
    bigProv.provenance = "{\"x\":\"" + std::string(kMaxProvenanceBytes, 'p') + "\"}";
    CHECK(CODE(j.recordReceipt(bigProv), "ws.journal.invalid"));
    auto badMetrics = receipt(at[0], 1);
    badMetrics.metrics = "not json";
    CHECK(CODE(j.recordReceipt(badMetrics), "ws.journal.invalid"));
    CHECK(nothing());
    // Injected commit failure after every write was staged.
    w.store.failNextCommitForTest();
    CHECK(CODE(j.recordReceipt(receipt(at[0], 1)), "ws.store.io"));
    CHECK(nothing());
    // Read-only store.
    w.store.setReadOnly(true);
    CHECK(CODE(j.recordReceipt(receipt(at[0], 1)), "ws.service.read_only"));
    w.store.setReadOnly(false);
    // Failure outcome: code only, unknown usage stays unknown.
    CHECK(CODE(j.recordFailure(at[1], "Bad Code!", {}), "ws.journal.invalid"));
    CHECK(j.recordFailure(at[1], "response.schema_mismatch", {}).ok());
    auto a1 = attemptOf(w.store, at[1]);
    CHECK(a1.state == DispatchState::Failed && !a1.usage.known && !a1.usage.costMicros && !a1.responseHash);
    auto ev = w.store.read().value()->events(1).value();
    CHECK(ev[0].kind == "attempt.failed" && ev[0].payload.find("response.schema_mismatch") != std::string::npos);
    CHECK(CODE(j.recordFailure(at[1], "again", {}), "ws.journal.state"));
    // The first attempt still accepts its receipt.
    CHECK(j.recordReceipt(receipt(at[0], 2)).ok());
    return 0;
}

int checkRecovery() {
    World w;
    auto at = setup(w, score(0), 3);
    RequestJournal j(w.store);
    CHECK(j.recordReceipt(receipt(at[0], 3, false)).ok());
    auto rep = j.recover();
    CHECK(rep.ok() && rep->markedUncertain.size() == 2);
    CHECK(attemptOf(w.store, at[0]).state == DispatchState::Completed);
    CHECK(attemptOf(w.store, at[1]).state == DispatchState::Uncertain && attemptOf(w.store, at[2]).state == DispatchState::Uncertain);
    CHECK(w.store.read().value()->task(w.task).value()->status == TaskStatus::Uncertain);
    std::size_t uncertainEvents = 0;
    const auto events = w.store.read().value()->events(50).value();  // copy: no dangling temporaries
    for (const auto& e : events)
        if (e.kind == "attempt.uncertain") ++uncertainEvents;
    CHECK(uncertainEvents == 2);
    auto again = j.recover();
    CHECK(again.ok() && again->markedUncertain.empty());  // idempotent
    // A receipt that arrives after recovery is refused (the attempt is no longer dispatched).
    CHECK(CODE(j.recordReceipt(receipt(at[1], 4, false)), "ws.journal.state"));
    w.store.setReadOnly(true);
    CHECK(CODE(j.recover(), "ws.service.read_only"));
    CHECK(dispatchStateName(DispatchState::Uncertain) == "uncertain" && dispatchStateFromName("intent") == DispatchState::Intent);
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_receipt_core_check) {
    try {
        if (checkReceiptIsOneUnit()) return 1;
        if (checkRefusalsStoreNothing()) return 1;
        if (checkRecovery()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "workspace_receipt_check: exception: %s\n", e.what());
        return 1;
    }
    std::printf("workspace_receipt_check: OK\n");
    return 0;
}
