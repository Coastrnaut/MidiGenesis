// Qt-free atomic revision commit check (MG-338): links only mg_core and runs in every preset including core-only.
// On the memory reference store: the orchestration records (session, task, candidate, proposal, decision) round-trip
// with referential checks; an approval commit stores version, head move, approve decision (base, result, actor) and
// proposal approval together; every refusal (reject on the commit path, proposal on a non-approve decision or a
// non-approval kind, missing or non-pending proposal, agent approval, oversized rationale, stale token, lock violation)
// stores nothing; an injected commit failure leaves no decision and the proposal pending; commits without a decision
// are unchanged.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition score(int offset, bool lockFirst = false) {
    mg::Composition c;
    c.title = "Atomic";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60 + i + offset;
        n.locked = lockFirst && i == 0;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest change(const Snapshot& s, mg::Composition c, ChangeKind k = ChangeKind::ManualEdit) {
    ChangeRequest r;
    r.branch = s.branch.name;
    r.baseToken = s.token.str();
    r.proposed = envelopeFromScore(std::move(c)).value();
    r.kind = k;
    r.reason = "atomic";
    return r;
}

struct Fixture {
    ProposalId proposal;
    CandidateId candidate;
};

// Session, task, candidate and pending proposal written through the storage port (as MG-339 will do).
mg::Result<Fixture> seed(MemoryWorkspaceStore& store, const Snapshot& head, IdGenerator& ids) {
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{ids.next<IdKind::Task>().value(), s.id, "arranger", "bars 1-4", head.revision.id, "[]", "[]", "native", 7, 1,
                    TaskStatus::WaitingReview, "", t, t};
    auto blob = w.writeBlobs().put(BlobKind::Candidate, "{\"candidate\":1}");
    if (!blob.ok()) return blob.error();
    CandidateRecord c{ids.next<IdKind::Candidate>().value(), task.id, std::nullopt, head.revision.id, blob->ref.hash, std::nullopt,
                      CandidateValidation::Valid, "{}", "{\"provider\":\"native\"}", t};
    ProposalRecord p{ids.next<IdKind::Proposal>().value(), c.id, ProposalStatus::Pending, t, t};
    for (auto st : {w.insertSession(s), w.insertTask(task), w.insertCandidate(c), w.insertProposal(p)})
        if (!st.ok()) return st.error();
    if (auto st = w.commit(); !st.ok()) return st.error();
    return Fixture{p.id, c.id};
}

std::size_t decisionCount(WorkspaceStore& store) {
    auto rd = store.read();
    return rd.ok() && rd.value()->decisions(100).ok() ? rd.value()->decisions(100).value().size() : 999;
}
ProposalStatus proposalStatus(WorkspaceStore& store, const ProposalId& id) {
    auto rd = store.read();
    auto p = rd.value()->proposal(id);
    return p.ok() && p.value() ? p.value()->status : ProposalStatus::Superseded;
}

int checkRecordsRoundTrip() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "records");
    CHECK(svc.ok());
    IdGenerator ids;
    auto head = svc->snapshot("main").value();
    auto f = seed(store, head, ids);
    CHECK(f.ok());
    auto rd = store.read();
    auto p = rd.value()->proposal(f->proposal);
    CHECK(p.ok() && p.value() && p.value()->status == ProposalStatus::Pending && p.value()->candidate == f->candidate);
    auto c = rd.value()->candidate(f->candidate);
    CHECK(c.ok() && c.value() && c.value()->validation == CandidateValidation::Valid);
    auto task = rd.value()->task(c.value()->task);
    CHECK(task.ok() && task.value() && task.value()->role == "arranger" && task.value()->status == TaskStatus::WaitingReview);
    auto ses = rd.value()->session(task.value()->session);
    CHECK(ses.ok() && ses.value() && ses.value()->mode == SessionMode::Guided);
    CHECK(rd.value()->proposal(ids.next<IdKind::Proposal>().value()).value() == std::nullopt);
    // Referential checks.
    auto tx = store.write();
    CHECK(tx.ok());
    ProposalRecord orphan{ids.next<IdKind::Proposal>().value(), ids.next<IdKind::Candidate>().value(), ProposalStatus::Pending, utcNow(), utcNow()};
    CHECK(CODE(tx.value()->insertProposal(orphan), "ws.store.constraint"));
    CHECK(CODE(tx.value()->setProposalStatus(f->proposal, ProposalStatus::Approved, ProposalStatus::Rejected, utcNow()), "ws.store.constraint"));
    DecisionRecord badDec{ids.next<IdKind::Decision>().value(), DecisionKind::Approve, std::nullopt,
                          ids.next<IdKind::Revision>().value(), std::nullopt, "user", "", utcNow()};
    CHECK(CODE(tx.value()->insertDecision(badDec), "ws.store.constraint"));
    // Names.
    CHECK(decisionKindName(DecisionKind::DetachPlan) == "detach_plan" && decisionKindFromName("detach_plan") == DecisionKind::DetachPlan);
    CHECK(taskStatusName(TaskStatus::WaitingReview) == "waiting_review" && taskStatusFromName("waiting_review") == TaskStatus::WaitingReview);
    CHECK(proposalStatusName(ProposalStatus::Superseded) == "superseded" && !proposalStatusFromName("bogus"));
    CHECK(sessionModeName(SessionMode::Autonomous) == "autonomous" && sessionStatusName(SessionStatus::Interrupted) == "interrupted");
    CHECK(candidateValidationName(CandidateValidation::Invalid) == "invalid");
    return 0;
}

int checkApprovalIsOneUnit() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "approve");
    CHECK(svc.ok());
    IdGenerator ids;
    auto head = svc->snapshot("main").value();
    auto f = seed(store, head, ids);
    CHECK(f.ok());
    auto req = change(head, score(3), ChangeKind::Approval);
    req.decision = DecisionInput{DecisionKind::Approve, f->proposal, "sounds right"};
    auto r = svc->commit(req, Actor::user());
    CHECK(r.ok() && r->decision);
    auto rd = store.read();
    auto decs = rd.value()->decisions(10).value();
    CHECK(decs.size() == 1);
    const DecisionRecord& d = decs[0];
    CHECK(d.id == *r->decision && d.kind == DecisionKind::Approve && d.proposal == f->proposal);
    CHECK(d.baseRevision == head.revision.id && d.resultRevision == r->revision && d.actor == "user" && d.rationale == "sounds right");
    CHECK(proposalStatus(store, f->proposal) == ProposalStatus::Approved);
    auto ev = rd.value()->events(1).value();
    CHECK(ev.size() == 1 && ev[0].kind == "revision.committed");
    CHECK(mg::Json::parse(ev[0].payload).value()["decision"].asString() == r->decision->str());
    CHECK(svc->snapshot("main").value().revision.id == r->revision);
    // A second approval of the same proposal is refused, nothing stored.
    auto again = change(svc->snapshot("main").value(), score(4), ChangeKind::Approval);
    again.decision = DecisionInput{DecisionKind::Approve, f->proposal, ""};
    CHECK(CODE(svc->commit(again, Actor::user()), "ws.service.proposal"));
    CHECK(decisionCount(store) == 1);
    // A decision without a proposal on another kind (lock change) is stored with its version.
    auto lock = change(svc->snapshot("main").value(), score(3, true), ChangeKind::LockChange);
    lock.decision = DecisionInput{DecisionKind::Lock, std::nullopt, "keep the opening"};
    auto lr = svc->commit(lock, Actor::user());
    CHECK(lr.ok() && lr->decision && decisionCount(store) == 2);
    // No decision: unchanged behaviour.
    auto edited = score(3, true);
    edited.tracks[0].notes[2].pitch += 1;  // the locked first note is unchanged
    auto plain = svc->commit(change(svc->snapshot("main").value(), edited), Actor::user());
    CHECK(plain.ok() && !plain->decision && decisionCount(store) == 2);
    return 0;
}

int checkRefusalsStoreNothing() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "refusals");
    CHECK(svc.ok());
    IdGenerator ids;
    auto head = svc->snapshot("main").value();
    auto f = seed(store, head, ids);
    CHECK(f.ok());
    auto tokenBefore = head.token.str();
    auto expectNothing = [&]() { return svc->snapshot("main").value().token.str() == tokenBefore && decisionCount(store) == 0 &&
                                        proposalStatus(store, f->proposal) == ProposalStatus::Pending; };
    auto with = [&](ChangeKind k, DecisionInput d) {
        auto r = change(svc->snapshot("main").value(), score(5), k);
        r.decision = std::move(d);
        return r;
    };
    CHECK(CODE(svc->commit(with(ChangeKind::Approval, {DecisionKind::Reject, f->proposal, ""}), Actor::user()), "ws.service.decision"));
    CHECK(CODE(svc->commit(with(ChangeKind::Approval, {DecisionKind::Revise, f->proposal, ""}), Actor::user()), "ws.service.decision"));
    CHECK(CODE(svc->commit(with(ChangeKind::ManualEdit, {DecisionKind::Approve, f->proposal, ""}), Actor::user()), "ws.service.decision"));
    CHECK(CODE(svc->commit(with(ChangeKind::Approval, {DecisionKind::Approve, ids.next<IdKind::Proposal>().value(), ""}), Actor::user()),
               "ws.service.proposal"));
    CHECK(CODE(svc->commit(with(ChangeKind::Approval, {DecisionKind::Approve, f->proposal, std::string(2001, 'x')}), Actor::user()),
               "ws.service.decision"));
    CHECK(CODE(svc->commit(with(ChangeKind::Approval, {DecisionKind::Approve, f->proposal, ""}), Actor::system()), "ws.service.not_permitted"));
    // Agents may record a revise decision on their own draft but never approve/promote/lock.
    auto draft = svc->createBranch("agent-draft", BranchKind::Draft, "main", Actor::agent("arranger"));
    CHECK(draft.ok());
    auto agentReq = change(svc->snapshot("agent-draft").value(), score(6), ChangeKind::AgentPatch);
    agentReq.decision = DecisionInput{DecisionKind::Promote, std::nullopt, ""};
    CHECK(CODE(svc->commit(agentReq, Actor::agent("arranger")), "ws.service.not_permitted"));
    // Stale token with a decision.
    auto stale = with(ChangeKind::Approval, {DecisionKind::Approve, f->proposal, ""});
    stale.baseToken = "w1-1-" + std::string(64, '0');
    CHECK(CODE(svc->commit(stale, Actor::user()), "ws.service.stale"));
    CHECK(expectNothing());
    // Injected commit failure after every write was staged.
    store.failNextCommitForTest();
    CHECK(CODE(svc->commit(with(ChangeKind::Approval, {DecisionKind::Approve, f->proposal, "x"}), Actor::user()), "ws.store.io"));
    CHECK(expectNothing());
    // And the same approval then succeeds.
    CHECK(svc->commit(with(ChangeKind::Approval, {DecisionKind::Approve, f->proposal, "x"}), Actor::user()).ok());
    CHECK(proposalStatus(store, f->proposal) == ProposalStatus::Approved && decisionCount(store) == 1);
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_atomic_core_check) {
    try {
        if (checkRecordsRoundTrip()) return 1;
        if (checkApprovalIsOneUnit()) return 1;
        if (checkRefusalsStoreNothing()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "workspace_atomic_check: exception: %s\n", e.what());
        return 1;
    }
    std::printf("workspace_atomic_check: OK\n");
    return 0;
}
