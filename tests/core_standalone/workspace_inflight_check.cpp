// Qt-free in-flight uncertainty check (MG-341): links only mg_core, runs in every preset including core-only.
// On the memory reference store: the outcome classification matrix; recordIncomplete; response-state updates on
// receipt and failure; pendingDecisions lists only unresolved never_sent / unknown / response_incomplete attempts with
// their choices and a possible-charge explanation and never writes; resolve is person-only, refuses unoffered choices
// and second resolutions, requires an acknowledgement to retry a billable request, creates a linked intent for a retry
// in the same transaction, abandons without hiding possible spend; the song itself is never changed.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <exception>
#include <string>
#include <vector>

#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

struct World {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    TaskId task;
    SessionId session;
};

void setup(World& w) {
    w.svc.emplace(WorkspaceService::create(w.store, "inflight").value());
    auto head = w.svc->snapshot("main").value();
    IdGenerator& ids = processIdGenerator();
    auto tx = std::move(w.store.write()).take();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{ids.next<IdKind::Task>().value(), s.id, "melody", "", head.revision.id, "[]", "[]", "claude-default", 1, 3,
                    TaskStatus::Queued, "", t, t};
    (void)tx->insertSession(s);
    (void)tx->insertTask(task);
    (void)tx->commit();
    w.task = task.id;
    w.session = s.id;
}

AttemptId intent(RequestJournal& j, const World& w, bool billable = true, char digest = 'd') {
    IntentInput in;
    in.task = w.task;
    in.reserveMicros = 1000;
    in.billable = billable;
    in.requestDigest = std::string(64, digest);
    return j.recordIntent(in).value().attempt;
}

mg::Status noop(const DispatchPermit&) { return mg::okStatus(); }

std::size_t eventCount(WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

const PendingDecision* find(const std::vector<PendingDecision>& v, const AttemptId& a) {
    for (const auto& p : v)
        if (p.attempt.id == a) return &p;
    return nullptr;
}

int checkClassification() {
    AttemptRecord a;
    JournalEntry e;
    a.state = DispatchState::Intent;
    CHECK(classifyOutcome(a, e, false) == Outcome::NeverSent);
    a.state = DispatchState::Dispatched;
    CHECK(classifyOutcome(a, e, false) == Outcome::InFlight);
    a.state = DispatchState::Uncertain;
    CHECK(classifyOutcome(a, e, false) == Outcome::Unknown);
    a.state = DispatchState::Failed;
    e.responseState = ResponseState::Incomplete;
    CHECK(classifyOutcome(a, e, false) == Outcome::ResponseIncomplete);
    e.responseState = ResponseState::Complete;
    CHECK(classifyOutcome(a, e, false) == Outcome::Failed);
    CHECK(classifyOutcome(a, std::nullopt, false) == Outcome::Failed);
    a.state = DispatchState::Completed;
    CHECK(classifyOutcome(a, e, true) == Outcome::Committed);
    CHECK(classifyOutcome(a, e, false) == Outcome::Failed);  // inconsistent: never shown as saved
    a.state = DispatchState::Cancelled;
    CHECK(classifyOutcome(a, e, false) == Outcome::Cancelled);
    CHECK(outcomeName(Outcome::NeverSent) == "never_sent" && outcomeName(Outcome::InFlight) == "in_flight" &&
          outcomeName(Outcome::Unknown) == "unknown" && outcomeName(Outcome::ResponseIncomplete) == "response_incomplete" &&
          outcomeName(Outcome::Committed) == "committed" && outcomeName(Outcome::Failed) == "failed" &&
          outcomeName(Outcome::Cancelled) == "cancelled");
    return 0;
}

int checkOutcomesAndListing() {
    World w;
    setup(w);
    RequestJournal j(w.store);
    const std::string head0 = w.svc->snapshot("main").value().token.str();
    const AttemptId never = intent(j, w);
    const AttemptId unknown = intent(j, w);
    const AttemptId incomplete = intent(j, w);
    const AttemptId committed = intent(j, w);
    const AttemptId invalid = intent(j, w);
    const AttemptId local = intent(j, w, false);
    for (const auto& a : {unknown, incomplete, committed, invalid, local}) CHECK(j.dispatch(a, noop).ok());
    // recordIncomplete: only dispatched attempts; bounded code.
    CHECK(CODE(j.recordIncomplete(never, "stream.cut", {}), "ws.journal.state"));
    CHECK(CODE(j.recordIncomplete(incomplete, "Stream Cut", {}), "ws.journal.invalid"));
    CHECK(j.recordIncomplete(incomplete, "stream.no_message_stop", {}).ok());
    {
        auto rd = std::move(w.store.read()).take();
        CHECK(rd->attempt(incomplete).value()->state == DispatchState::Failed);
        CHECK(rd->journalEntry(incomplete).value()->responseState == ResponseState::Incomplete);
        CHECK(rd->events(1).value()[0].kind == "attempt.incomplete");
    }
    // A committed receipt and a validation failure mark the response complete.
    ReceiptInput in;
    in.attempt = committed;
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    c.tracks.push_back(t);
    in.proposed = envelopeFromScore(c).value();
    CHECK(j.recordReceipt(in).ok());
    CHECK(j.recordFailure(invalid, "response.schema", {}).ok());
    {
        auto rd = std::move(w.store.read()).take();
        CHECK(rd->journalEntry(committed).value()->responseState == ResponseState::Complete);
        CHECK(rd->journalEntry(invalid).value()->responseState == ResponseState::Complete);
    }
    // Restart: recovery turns the remaining dispatched attempts (unknown, local) into uncertain.
    auto rec = j.recover();
    CHECK(rec.ok() && rec->markedUncertain.size() == 2);
    const std::size_t events = eventCount(w.store);
    auto pend = j.pendingDecisions(100);
    CHECK(pend.ok());
    CHECK(eventCount(w.store) == events);  // listing never writes
    CHECK(pend->size() == 4);              // never, unknown, incomplete, local
    CHECK(!find(pend.value(), committed) && !find(pend.value(), invalid));
    const auto* pn = find(pend.value(), never);
    const auto* pu = find(pend.value(), unknown);
    const auto* pi = find(pend.value(), incomplete);
    const auto* pl = find(pend.value(), local);
    CHECK(pn && pu && pi && pl);
    CHECK(pn->outcome == Outcome::NeverSent && pn->choices == (std::vector<Resolution>{Resolution::Send, Resolution::Abandon}));
    CHECK(pu->outcome == Outcome::Unknown && pu->choices == (std::vector<Resolution>{Resolution::Retry, Resolution::Abandon}));
    CHECK(pi->outcome == Outcome::ResponseIncomplete && pi->choices == pu->choices);
    CHECK(pn->explanation.find("never sent") != std::string::npos && pn->explanation.find("Nothing was charged") != std::string::npos);
    CHECK(pu->billable && pu->explanation.find("may already have been charged") != std::string::npos &&
          pu->explanation.find("retrying may charge again") != std::string::npos);
    CHECK(pi->explanation.find("Only part of the answer arrived") != std::string::npos);
    CHECK(!pl->billable && pl->explanation.find("No charge applies") != std::string::npos);
    CHECK(w.svc->snapshot("main").value().token.str() == head0);  // FR-011
    return 0;
}

int checkResolutions() {
    World w;
    setup(w);
    RequestJournal j(w.store);
    const std::string head0 = w.svc->snapshot("main").value().token.str();
    const AttemptId never = intent(j, w);
    const AttemptId unknown = intent(j, w);
    const AttemptId unknown2 = intent(j, w);
    const AttemptId local = intent(j, w, false);
    const AttemptId incomplete = intent(j, w);
    for (const auto& a : {unknown, unknown2, local, incomplete}) CHECK(j.dispatch(a, noop).ok());
    CHECK(j.recordIncomplete(incomplete, "stream.cut", {}).ok());
    CHECK(j.recover().ok());
    const std::size_t eventsBefore = eventCount(w.store);
    // Person only.
    CHECK(CODE(j.resolve(unknown, Resolution::Retry, Actor::agent("melody"), {true}), "ws.journal.not_permitted"));
    CHECK(CODE(j.resolve(unknown, Resolution::Abandon, Actor::system()), "ws.journal.not_permitted"));
    // Offered choices only.
    CHECK(CODE(j.resolve(unknown, Resolution::Send, Actor::user()), "ws.journal.choice"));
    CHECK(CODE(j.resolve(never, Resolution::Retry, Actor::user(), {true}), "ws.journal.choice"));
    // Billable retry needs the acknowledgement; nothing stored without it.
    CHECK(CODE(j.resolve(unknown, Resolution::Retry, Actor::user()), "ws.journal.confirmation"));
    CHECK(eventCount(w.store) == eventsBefore);
    // Retry over budget is refused.
    ResolveOptions over{true, std::nullopt, std::nullopt, 1};
    CHECK(CODE(j.resolve(unknown, Resolution::Retry, Actor::user(), over), "ws.journal.budget"));
    // Acknowledged retry: linked new intent + resolution, one transaction.
    ResolveOptions ack;
    ack.acknowledgePossibleDuplicateCharge = true;
    ack.newRequestDigest = std::string(64, 'e');
    auto r = j.resolve(unknown, Resolution::Retry, Actor::user(), ack);
    CHECK(r.ok() && r->retryAttempt && r->resolution == Resolution::Retry);
    {
        auto rd = std::move(w.store.read()).take();
        auto old = rd->journalEntry(unknown).value();
        CHECK(old->resolution == Resolution::Retry && old->resolvedBy == std::string("user"));
        CHECK(rd->attempt(unknown).value()->state == DispatchState::Uncertain);  // unchanged; keeps counting
        auto nu = rd->journalEntry(*r->retryAttempt).value();
        CHECK(nu && nu->retryOf == unknown && nu->requestDigest == std::string(64, 'e'));
        CHECK(rd->attempt(*r->retryAttempt).value()->state == DispatchState::Intent);
        auto ev = rd->events(2).value();
        CHECK(ev[0].kind == "attempt.resolved" && ev[1].kind == "attempt.intent");
    }
    int sends = 0;
    auto count = [&](const DispatchPermit&) { ++sends; return mg::okStatus(); };
    CHECK(j.dispatch(*r->retryAttempt, count).ok() && sends == 1);
    CHECK(CODE(j.dispatch(unknown, count), "ws.journal.state") && sends == 1);  // old one never again
    // Second resolution refused.
    CHECK(CODE(j.resolve(unknown, Resolution::Abandon, Actor::user()), "ws.journal.state"));
    // Retry with the default digest copies the old one.
    auto r2 = j.resolve(unknown2, Resolution::Retry, Actor::user(), ack.acknowledgePossibleDuplicateCharge ? ResolveOptions{true} : ResolveOptions{});
    CHECK(r2.ok());
    CHECK(w.store.read().value()->journalEntry(*r2->retryAttempt).value()->requestDigest == std::string(64, 'd'));
    // Non-billable retry needs no acknowledgement.
    CHECK(j.resolve(local, Resolution::Retry, Actor::user()).ok());
    // Abandon: never-sent counts nothing; incomplete stays failed and keeps counting.
    const auto before = j.budgetUsage(w.session).value().countedMicros;
    auto ab = j.resolve(never, Resolution::Abandon, Actor::user());
    CHECK(ab.ok() && !ab->retryAttempt);
    CHECK(w.store.read().value()->attempt(never).value()->state == DispatchState::Cancelled);
    CHECK(j.budgetUsage(w.session).value().countedMicros == before - 1000);
    CHECK(j.resolve(incomplete, Resolution::Abandon, Actor::user()).ok());
    CHECK(w.store.read().value()->attempt(incomplete).value()->state == DispatchState::Failed);
    CHECK(j.budgetUsage(w.session).value().countedMicros == before - 1000);
    // Abandoning an unknown (dispatched) request keeps its possible cost counted, and a late answer is refused.
    const AttemptId lost = intent(j, w);
    CHECK(j.dispatch(lost, noop).ok());
    CHECK(j.recover().ok());
    const auto withLost = j.budgetUsage(w.session).value().countedMicros;
    CHECK(j.resolve(lost, Resolution::Abandon, Actor::user()).ok());
    CHECK(w.store.read().value()->attempt(lost).value()->state == DispatchState::Cancelled);
    CHECK(j.budgetUsage(w.session).value().countedMicros == withLost);  // not hidden
    ReceiptInput late;
    late.attempt = lost;
    late.proposed = envelopeFromScore(mg::Composition{}).value();
    CHECK(CODE(j.recordReceipt(late), "ws.journal.state"));
    CHECK(!w.store.read().value()->candidateForAttempt(lost).value());
    // Send of a never-sent request records the choice; the caller dispatches it once.
    const AttemptId later = intent(j, w);
    auto sent = j.resolve(later, Resolution::Send, Actor::user());
    CHECK(sent.ok() && sent->attempt == later);
    CHECK(j.dispatch(later, count).ok() && sends == 2);
    // Pending list is now only the retry intents that were not dispatched yet.
    auto pend = j.pendingDecisions(100).value();
    // (the dispatched retry became unknown at the second recovery above; nothing else is pending)
    for (const auto& p : pend) CHECK(p.outcome == Outcome::NeverSent || (p.outcome == Outcome::Unknown && p.attempt.id == *r->retryAttempt));
    CHECK(w.svc->snapshot("main").value().token.str() == head0);  // FR-011
    // Read-only workspace.
    w.store.setReadOnly(true);
    CHECK(CODE(j.resolve(pend.front().attempt.id, Resolution::Abandon, Actor::user()), "ws.service.read_only"));
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_inflight_core_check) {
    try {
        if (checkClassification()) return 1;
        if (checkOutcomesAndListing()) return 1;
        if (checkResolutions()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "workspace_inflight_check: exception: %s\n", e.what());
        return 1;
    }
    std::printf("workspace_inflight_check: OK\n");
    return 0;
}
