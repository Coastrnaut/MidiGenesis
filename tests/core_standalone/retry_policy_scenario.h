#pragma once
// MG-372 retry policy scenario, shared by the Qt-free memory-store check (core.retry_policy_standalone) and the SQLite
// file test (test_retry_policy_sqlite). Mock providers only: a scripted provider returns queued failures or a success
// and counts every send. Covers a host name that could not be looked up (proven unsent: bounded automatic retries with
// linked attempt ids and budget refusal), 500/502/503/408/timeout/504/stream cut (uncertain: one send, never resent
// automatically, MG-341 decision, acknowledged explicit retry), 429/529/spend
// (MG-493 pause, one send, wait-and-retry linked to the ledger attempt), permanent failures and cancellation, then a
// restart: chains, attempt numbers, states, pending decisions and journal budget totals must be identical and no send
// happens. Returns an empty string on success, else the failed check.
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/retry_policy.h"
#include "midigenesis/workspace/service.h"

namespace retry_scenario {

using namespace mg::ws;
namespace ai = mg::ai;

#define RP_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)
#define RP_CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

inline const std::string kSecret = "SECRET-PROMPT-TEXT-7f3";  // must never reach an event payload
inline const std::string kDigest(64, 'a');
inline const std::string kLedgerLabel = "retry-ledger";

// Scripted mock: each send pops the next scripted outcome (the last one repeats). Counts sends.
class ScriptedProvider final : public ai::ModelProvider {
public:
    explicit ScriptedProvider(std::vector<ai::ProviderFailure> script, bool succeedAtEnd = false)
        : script_(script.begin(), script.end()), succeedAtEnd_(succeedAtEnd) {}
    std::string name() const override { return "scripted-retry-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return {}; }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        ai::StructuredResponse r;
        r.providerName = name();
        r.isMock = true;
        if (script_.empty() && succeedAtEnd_) {
            r.ok = true;
            r.text = "{\"ok\":true}";
            return r;
        }
        if (script_.empty()) {
            r.failure = last_;
            return r;
        }
        last_ = script_.front();
        script_.pop_front();
        r.failure = last_;
        return r;
    }
    int sends = 0;

private:
    std::deque<ai::ProviderFailure> script_;
    bool succeedAtEnd_ = false;
    ai::ProviderFailure last_;
};

inline ai::ProviderFailure http(int status, int retryAfterMs = -1) {
    return ai::makeFailure(ai::failureKindForHttpStatus(status), "http." + std::to_string(status), "mock status", status, retryAfterMs);
}
inline ai::ProviderFailure kind(ai::FailureKind k, std::string code) { return ai::makeFailure(k, std::move(code), "mock failure"); }
// The only automatically retried failure: the host name could not be looked up, so nothing left this computer.
inline ai::ProviderFailure dns() { return kind(ai::FailureKind::PolicyRefused, "net.dns_failed"); }

inline ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.system = kSecret;
    r.turns.push_back({"user", kSecret, {}, {}});
    return r;
}

struct Task {
    SessionId session;
    TaskId task;
};

// A fresh session + task (journal budgets are per session).
inline Task newTask(WorkspaceStore& store, const std::string& role) {
    IdGenerator& g = processIdGenerator();
    auto svc = WorkspaceService::open(store);
    auto head = svc.value().snapshot("main").value();
    auto tx = std::move(store.write()).take();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{g.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task;
    task.id = g.next<IdKind::Task>().value();
    task.session = s.id;
    task.role = role;
    task.baseRevision = head.revision.id;
    task.providerProfile = "prof_claude_default";
    task.createdAt = task.updatedAt = t;
    (void)tx->insertSession(s);
    (void)tx->insertTask(task);
    (void)tx->commit();
    return {s.id, task.id};
}

inline IntentInput intentFor(const Task& t, std::int64_t reserve = 1000, std::optional<std::int64_t> limit = std::nullopt, bool billable = true) {
    IntentInput in;
    in.task = t.task;
    in.reserveMicros = reserve;
    in.requestDigest = kDigest;
    in.budgetLimitMicros = limit;
    in.billable = billable;
    return in;
}

inline RetryRequest nextOf(std::int64_t reserve = 1000, bool billable = true) {
    RetryRequest r;
    r.requestDigest = kDigest;
    r.reserveMicros = reserve;
    r.billable = billable;
    return r;
}

inline TaskStatus taskStatus(WorkspaceStore& s, const TaskId& t) { return s.read().value()->task(t).value()->status; }
inline DispatchState attemptState(WorkspaceStore& s, const AttemptId& a) { return s.read().value()->attempt(a).value()->state; }

// What must be identical after a restart.
struct Snapshot {
    std::map<std::string, std::vector<std::string>> chains;  // last attempt -> chain
    std::map<std::string, int> numbers;
    std::map<std::string, std::string> states;
    std::map<std::string, std::int64_t> counted;  // session -> journal counted micros
    std::size_t pending = 0;
};

inline std::string snapshot(WorkspaceStore& store, const std::vector<AttemptId>& tails, const std::vector<Task>& tasks, Snapshot& out) {
    RequestJournal journal(store);
    RetryPolicy policy(journal);
    for (const auto& a : tails) {
        auto c = policy.chain(a);
        RP_CHECK(c.ok());
        std::vector<std::string> ids;
        for (const auto& x : c.value()) {
            ids.push_back(x.str());
            out.states[x.str()] = std::string(dispatchStateName(attemptState(store, x)));
        }
        out.chains[a.str()] = ids;
        auto n = policy.attemptNumber(a);
        RP_CHECK(n.ok());
        out.numbers[a.str()] = n.value();
    }
    for (const auto& t : tasks) {
        auto u = journal.budgetUsage(t.session);
        RP_CHECK(u.ok());
        out.counted[t.session.str()] = u.value().countedMicros;
    }
    auto p = journal.pendingDecisions(1000);
    RP_CHECK(p.ok());
    out.pending = p.value().size();
    return {};
}

// `open()` returns the store; `restart()` drops it (a file store is reopened by the next open()).
inline std::string run(const std::function<WorkspaceStore&()>& open, const std::function<void()>& restart) {
    {
        WorkspaceStore& store = open();
        RP_CHECK(WorkspaceService::create(store, "retry policy").ok());
        BudgetLimitValues limits;
        limits.maxCostMicros = 1'000'000;
        RP_CHECK(ProviderBudgetLedger(store).openSession(kLedgerLabel, limits).ok());
    }
    std::vector<AttemptId> tails;
    std::vector<Task> tasks;
    int totalSends = 0;
    WorkspaceStore& store = open();
    RequestJournal journal(store);
    RetryPolicy policy(journal);

    // ---- US1: DNS, DNS, success -> three linked attempts, three sends.
    {
        Task t = newTask(store, "melody");
        tasks.push_back(t);
        ScriptedProvider p({dns(), dns()}, true);
        auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
        RP_CHECK(run.ok());
        RP_CHECK(p.sends == 3 && run->requestsSent == 3);
        RP_CHECK(run->attempts.size() == 3 && run->steps.size() == 2);
        RP_CHECK(run->steps[0].action == RetryAction::RetryNow && run->steps[0].attemptNumber == 1);
        RP_CHECK(run->steps[1].action == RetryAction::RetryNow && run->steps[1].attemptNumber == 2);
        RP_CHECK(run->steps[0].retryAttempt && *run->steps[0].retryAttempt == run->attempts[1]);
        RP_CHECK(run->response && run->response->ok && run->succeeded && *run->succeeded == run->attempts[2]);
        RP_CHECK(run->attempts[0] != run->attempts[1] && run->attempts[1] != run->attempts[2]);
        auto c = policy.chain(run->attempts[2]);
        RP_CHECK(c.ok() && c.value() == run->attempts);
        RP_CHECK(policy.attemptNumber(run->attempts[2]).value() == 3);
        auto e = store.read().value()->journalEntry(run->attempts[2]).value();
        RP_CHECK(e && e->retryOf && *e->retryOf == run->attempts[1]);
        RP_CHECK(attemptState(store, run->attempts[0]) == DispatchState::Failed);
        RP_CHECK(attemptState(store, run->attempts[2]) == DispatchState::Dispatched);  // receipt is the caller's
        // Two proven-unsent failures cost nothing; the in-flight success holds its own reservation.
        RP_CHECK(journal.budgetUsage(t.session).value().countedMicros == 1000);
        tails.push_back(run->attempts[2]);
        totalSends += p.sends;
    }
    // ---- US1: DNS forever -> exactly three tries, exhausted, task failed; explicit retries bounded by the maximum.
    AttemptId exhaustedTail;
    {
        Task t = newTask(store, "bass");
        tasks.push_back(t);
        ScriptedProvider p({dns()});
        auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
        RP_CHECK(run.ok());
        RP_CHECK(p.sends == 3 && run->attempts.size() == 3 && !run->response);
        RP_CHECK(run->steps.back().action == RetryAction::Exhausted && run->steps.back().attemptNumber == 3);
        RP_CHECK(taskStatus(store, t.task) == TaskStatus::Failed);
        RP_CHECK(RP_CODE(policy.explicitRetry(run->attempts[2], Actor::agent("bass"), nextOf()), "ws.retry.not_permitted"));
        RP_CHECK(RP_CODE(policy.explicitRetry(run->attempts[2], Actor::system(), nextOf()), "ws.retry.not_permitted"));
        RP_CHECK(RP_CODE(policy.explicitRetry(run->attempts[1], Actor::user(), nextOf()), "ws.retry.fork"));
        AttemptId last = run->attempts[2];
        for (int n = 4; n <= kDefaultMaxAttempts; ++n) {
            auto r = policy.explicitRetry(last, Actor::user(), nextOf());
            RP_CHECK(r.ok());
            RP_CHECK(policy.attemptNumber(r.value()).value() == n);
            RP_CHECK(RP_CODE(policy.explicitRetry(last, Actor::user(), nextOf()), "ws.retry.fork"));  // never forks
            RP_CHECK(journal.dispatch(r.value(), [&](DispatchPermit permit) {
                             if (auto s = permit.consume(); !s.ok()) return s;
                             (void)p.send(request());
                             return mg::okStatus();
                         }).ok());
            auto step = policy.onFailure(r.value(), dns(), {}, nextOf());
            RP_CHECK(step.ok());
            RP_CHECK(step->action == RetryAction::Exhausted && !step->retryAttempt);  // beyond the automatic maximum
            last = r.value();
        }
        RP_CHECK(RP_CODE(policy.explicitRetry(last, Actor::user(), nextOf()), "ws.retry.exhausted"));
        RP_CHECK(p.sends == kDefaultMaxAttempts);
        exhaustedTail = last;
        tails.push_back(last);
        totalSends += p.sends;
    }
    // ---- US1: the successor's reservation exceeds the budget -> the retry intent is refused, nothing more is sent.
    {
        Task t = newTask(store, "drums");
        tasks.push_back(t);
        ScriptedProvider p({dns()});
        auto in = journal.recordIntent(intentFor(t, 1000, 2000));
        RP_CHECK(in.ok());
        RP_CHECK(journal.dispatch(in->attempt, [&](DispatchPermit permit) {
                         if (auto s = permit.consume(); !s.ok()) return s;
                         (void)p.send(request());
                         return mg::okStatus();
                     }).ok());
        RetryRequest big = nextOf(3000);
        big.budgetLimitMicros = 2000;
        auto step = policy.onFailure(in->attempt, dns(), {}, big);
        RP_CHECK(step.ok());
        RP_CHECK(p.sends == 1 && step->action == RetryAction::BudgetRefused && !step->retryAttempt);
        RP_CHECK(taskStatus(store, t.task) == TaskStatus::Failed);
        RP_CHECK(journal.budgetUsage(t.session).value().countedMicros == 0);
        const auto events = store.read().value()->eventsFor(in->attempt.str()).value();
        bool refused = false;
        for (const auto& e : events) refused = refused || e.kind == "attempt.retry_refused";
        RP_CHECK(refused);
        tails.push_back(in->attempt);
        totalSends += p.sends;
    }
    // ---- Edge case: saving starts failing during the request -> the automatic retry is refused, nothing more is sent.
    {
        Task t = newTask(store, "melody");
        tasks.push_back(t);
        SaveTracker tracker;
        journal.setSaveTracker(&tracker);
        struct FailingSave final : ai::ModelProvider {
            SaveTracker* tracker = nullptr;
            int sends = 0;
            std::string name() const override { return "save-failure-mock"; }
            bool isMock() const override { return true; }
            ai::ProviderCapabilities capabilities() const override { return {}; }
            ai::StructuredResponse send(const ai::StructuredRequest&) override {
                ++sends;
                tracker->failed(mg::Error{"ws.store.io", "disk full (simulated)"});
                ai::StructuredResponse r;
                r.failure = dns();
                return r;
            }
        } p;
        p.tracker = &tracker;
        auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
        journal.setSaveTracker(nullptr);
        RP_CHECK(run.ok() && p.sends == 1 && run->attempts.size() == 1);
        RP_CHECK(run->steps.size() == 1 && run->steps[0].action == RetryAction::BudgetRefused && !run->steps[0].retryAttempt);
        RP_CHECK(taskStatus(store, t.task) == TaskStatus::Failed);
        const auto events = store.read().value()->eventsFor(run->attempts[0].str()).value();
        bool persistence = false;
        for (const auto& e : events) persistence = persistence || (e.kind == "attempt.retry_refused" && e.payload.find("ws.journal.persistence") != std::string::npos);
        RP_CHECK(persistence);
        tails.push_back(run->attempts[0]);
        totalSends += p.sends;
    }
    // ---- US1: a host name that could not be looked up costs nothing and is retried; a 408 after it is held.
    {
        Task t = newTask(store, "harmony");
        tasks.push_back(t);
        ScriptedProvider p({dns(), http(408)}, true);
        auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
        RP_CHECK(run.ok() && p.sends == 2 && !run->response);
        RP_CHECK(run->steps[0].classification.provenUnsent && run->steps[0].action == RetryAction::RetryNow);
        RP_CHECK(run->steps[1].classification.cls == FailureClass::Ambiguous && run->steps[1].action == RetryAction::AskPerson);
        RP_CHECK(attemptState(store, run->attempts[1]) == DispatchState::Uncertain);
        // DNS attempt 0 + held 408 attempt keeps its reservation 1000.
        RP_CHECK(journal.budgetUsage(t.session).value().countedMicros == 1000);
        tails.push_back(run->attempts.back());
        totalSends += p.sends;
    }
    // ---- Owner rule: 500/502/503 after sending are uncertain -> one send each, held for the person, never resent.
    for (int status : {500, 502, 503}) {
        Task t = newTask(store, "server-error");
        tasks.push_back(t);
        ScriptedProvider p({http(status)}, true);
        auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
        RP_CHECK(run.ok() && p.sends == 1 && run->requestsSent == 1 && run->attempts.size() == 1 && !run->response);
        RP_CHECK(run->steps.size() == 1 && run->steps[0].action == RetryAction::AskPerson && !run->steps[0].retryAttempt);
        RP_CHECK(run->steps[0].classification.cls == FailureClass::Ambiguous);
        RP_CHECK(attemptState(store, run->attempts[0]) == DispatchState::Uncertain);
        RP_CHECK(taskStatus(store, t.task) == TaskStatus::Uncertain);
        auto pend = journal.pendingDecisions(1000).value();
        bool listed = false;
        for (const auto& d : pend) listed = listed || (d.attempt.id == run->attempts[0] && d.outcome == Outcome::Unknown);
        RP_CHECK(listed);
        // Only the person resends it, after confirming the possible duplicate charge.
        RP_CHECK(RP_CODE(policy.explicitRetry(run->attempts[0], Actor::user(), nextOf()), "ws.journal.confirmation"));
        RP_CHECK(RP_CODE(policy.explicitRetry(run->attempts[0], Actor::agent("server-error"), nextOf(), true), "ws.retry.not_permitted"));
        tails.push_back(run->attempts[0]);
        totalSends += p.sends;
    }
    // ---- US2: timeout after sending -> one send, uncertain, MG-341 decision, acknowledged explicit retry.
    {
        Task t = newTask(store, "counterpoint");
        tasks.push_back(t);
        ScriptedProvider p({kind(ai::FailureKind::Timeout, "provider.timeout")});
        auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
        RP_CHECK(run.ok() && p.sends == 1 && run->attempts.size() == 1);
        RP_CHECK(run->steps[0].action == RetryAction::AskPerson && run->steps[0].classification.cls == FailureClass::Ambiguous);
        RP_CHECK(attemptState(store, run->attempts[0]) == DispatchState::Uncertain);
        RP_CHECK(taskStatus(store, t.task) == TaskStatus::Uncertain);
        auto pend = journal.pendingDecisions(1000).value();
        bool listed = false;
        for (const auto& d : pend) listed = listed || (d.attempt.id == run->attempts[0] && d.outcome == Outcome::Unknown);
        RP_CHECK(listed);
        RP_CHECK(RP_CODE(policy.explicitRetry(run->attempts[0], Actor::user(), nextOf()), "ws.journal.confirmation"));
        auto r = policy.explicitRetry(run->attempts[0], Actor::user(), nextOf(), true);
        RP_CHECK(r.ok());
        RP_CHECK(policy.attemptNumber(r.value()).value() == 2);
        RP_CHECK(RP_CODE(policy.explicitRetry(run->attempts[0], Actor::user(), nextOf(), true), "ws.retry.fork"));
        tails.push_back(r.value());
        totalSends += p.sends;
    }
    // ---- US2: 504 is ambiguous; a cut stream is response-incomplete; non-billable needs no acknowledgement.
    {
        Task t = newTask(store, "rhythm");
        tasks.push_back(t);
        ScriptedProvider p({http(504)});
        auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
        RP_CHECK(run.ok() && p.sends == 1 && run->steps[0].action == RetryAction::AskPerson);
        tails.push_back(run->attempts[0]);
        ScriptedProvider q({kind(ai::FailureKind::Timeout, "provider.stream_idle")});
        Task t2 = newTask(store, "form");
        tasks.push_back(t2);
        auto run2 = runWithRetryPolicy(policy, q, request(), intentFor(t2, 1000, std::nullopt, false));
        RP_CHECK(run2.ok() && q.sends == 1 && run2->steps[0].classification.incomplete);
        RP_CHECK(attemptState(store, run2->attempts[0]) == DispatchState::Failed);
        RP_CHECK(store.read().value()->journalEntry(run2->attempts[0]).value()->responseState == ResponseState::Incomplete);
        auto r = policy.explicitRetry(run2->attempts[0], Actor::user(), nextOf(1000, false));  // not billable: no acknowledgement
        RP_CHECK(r.ok());
        tails.push_back(r.value());
        totalSends += p.sends + q.sends;
    }
    // ---- US3: 429 (retry-after shown only), 529 and spend limit pause after exactly one send.
    {
        struct Case { ai::ProviderFailure f; ai::PauseReason reason; };
        const std::vector<Case> cases{{http(429, 1000), ai::PauseReason::RateLimited},
                                      {http(529), ai::PauseReason::Overloaded},
                                      {http(402), ai::PauseReason::SpendLimit},
                                      {kind(ai::FailureKind::SpendLimit, "http.400"), ai::PauseReason::SpendLimit}};
        for (const auto& c : cases) {
            Task t = newTask(store, "transition");
            tasks.push_back(t);
            ScriptedProvider p({c.f});
            auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
            RP_CHECK(run.ok() && p.sends == 1 && run->attempts.size() == 1);
            const RetryStep& s = run->steps[0];
            RP_CHECK(s.action == RetryAction::Pause && s.classification.pauseReason == c.reason);
            RP_CHECK(s.pause && !s.pause->automaticRetry && !s.pause->accountSwitchAllowed && !s.pause->remoteFallbackAllowed);
            RP_CHECK(s.pause->retryAfterMs == c.f.retryAfterMs);
            RP_CHECK(taskStatus(store, t.task) == TaskStatus::Interrupted);
            tails.push_back(run->attempts[0]);
            totalSends += p.sends;
        }
        // Wait and retry (MG-493 reserved the new ledger attempt) joins the chain, charged once through the ledger.
        const AttemptId paused = tails.back();
        ProviderBudgetLedger ledger(store);
        ReservationRequest rr;
        rr.sessionLabel = kLedgerLabel;
        rr.role = "transition";
        rr.providerProfile = "prof_claude_default";
        rr.model = "claude-model";
        rr.inputTokens = 100;
        rr.outputTokens = 100;
        rr.costMicros = 700;
        auto pa = ledger.reserve(rr);
        RP_CHECK(pa.ok());
        RP_CHECK(RP_CODE(policy.retryAfterPause(paused, pa->id, Actor::agent("transition"), kDigest), "ws.retry.not_permitted"));
        auto r = policy.retryAfterPause(paused, pa->id, Actor::user(), kDigest);
        RP_CHECK(r.ok());
        RP_CHECK(policy.attemptNumber(r.value()).value() == 2);
        auto e = store.read().value()->journalEntry(r.value()).value();
        RP_CHECK(e && e->providerAttempt && *e->providerAttempt == pa->id && e->retryOf && *e->retryOf == paused);
        RP_CHECK(store.read().value()->attempt(r.value()).value()->reservedBudgetMicros == 0);
        tails.back() = r.value();
    }
    // ---- US4: permanent failures fail after one send; cancellation stops; invalid calls change nothing.
    {
        const std::vector<ai::ProviderFailure> permanent{http(401), http(400), kind(ai::FailureKind::MalformedResponse, "provider.malformed"),
                                                         kind(ai::FailureKind::ContextExhausted, "provider.context_exhausted")};
        for (const auto& f : permanent) {
            Task t = newTask(store, "expression");
            tasks.push_back(t);
            ScriptedProvider p({f});
            auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
            RP_CHECK(run.ok() && p.sends == 1 && run->steps[0].action == RetryAction::Fail);
            RP_CHECK(taskStatus(store, t.task) == TaskStatus::Failed);
            tails.push_back(run->attempts[0]);
            totalSends += p.sends;
        }
        Task t = newTask(store, "genre");
        tasks.push_back(t);
        ScriptedProvider p({kind(ai::FailureKind::Cancelled, "provider.cancelled")});
        auto run = runWithRetryPolicy(policy, p, request(), intentFor(t));
        RP_CHECK(run.ok() && p.sends == 1 && run->steps[0].action == RetryAction::Stop);
        RP_CHECK(attemptState(store, run->attempts[0]) == DispatchState::Cancelled);
        RP_CHECK(taskStatus(store, t.task) == TaskStatus::Cancelled);
        RP_CHECK(RP_CODE(policy.explicitRetry(run->attempts[0], Actor::user(), nextOf()), "ws.retry.state"));
        tails.push_back(run->attempts[0]);
        totalSends += p.sends;
        // A failure for an attempt that was never dispatched is refused and changes nothing.
        auto in = journal.recordIntent(intentFor(t));
        RP_CHECK(in.ok());
        const std::size_t before = store.read().value()->events(100000).value().size();
        RP_CHECK(RP_CODE(policy.onFailure(in->attempt, http(503), {}, nextOf()), "ws.retry.state"));
        RP_CHECK(store.read().value()->events(100000).value().size() == before);
        RP_CHECK(attemptState(store, in->attempt) == DispatchState::Intent);
        RetryPolicy bad(journal, RetryLimits{4, 3});
        RP_CHECK(RP_CODE(bad.onFailure(run->attempts[0], http(503), {}, nextOf()), "ws.retry.limits"));
    }
    // Event payloads hold codes and ids only.
    {
        const auto allEvents = store.read().value()->events(100000).value();  // bound first: no range-for over a temporary Result
        for (const auto& e : allEvents) RP_CHECK(e.payload.find(kSecret) == std::string::npos);
    }
    (void)exhaustedTail;

    // ---- US5: restart; everything identical and nothing is sent.
    Snapshot before;
    if (auto f = snapshot(store, tails, tasks, before); !f.empty()) return f;
    restart();
    WorkspaceStore& reopened = open();
    Snapshot after;
    if (auto f = snapshot(reopened, tails, tasks, after); !f.empty()) return f;
    RP_CHECK(before.chains == after.chains);
    RP_CHECK(before.numbers == after.numbers);
    RP_CHECK(before.states == after.states);
    RP_CHECK(before.counted == after.counted);
    RP_CHECK(before.pending == after.pending);
    RP_CHECK(before.pending >= 1);
    RP_CHECK(totalSends == 3 + 6 + 1 + 1 + 2 + 3 + 1 + 2 + 4 + 5);  // no send happened outside the scripted runs
    return {};
}

}  // namespace retry_scenario
