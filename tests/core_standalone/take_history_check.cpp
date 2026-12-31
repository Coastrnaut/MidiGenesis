// MG-2470 (CTest backlog.r8_197.ac01 and core.take_history_standalone): the take history of a retried request on the
// memory store, through the shipped MG-372 policy, MG-339 receipts and the ordinary approval. Mock provider only.
//   ac01     a request of 1, 2, 3 and 6 takes: every take is listed once, in order, with its class, decision, counted cost
//            and who retried it; the counted costs add up to the journal's total; exactly one candidate and one pending
//            proposal; no branch moved until the person accepts, then the history says approved. The same checks must
//            report two planted faults: retries recorded without their link (MG-372 as it was without a chain to show)
//            and a run that moved main by itself.
//   details  a candidate also stored for a failed take, a chain in a circle, a chain longer than the limit and a gone
//            predecessor name no candidate; several requests are several chains; at most 100 chains with the rest
//            counted; a ledger-charged retry with a known and an unknown price; an attempt without a journal entry;
//            text planted in stored events never comes out; reading writes nothing; 100 chains of 10 takes read in under
//            one second.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "take_history_scenario.h"

namespace {
using namespace mg::ws;
using mg::Json;
namespace ts = take_scenario;
namespace rs = retry_scenario;
using Strings = std::vector<std::string>;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

struct WantTake {
    std::string outcome, cls, decision, by;
};
std::vector<WantTake> wanted(int takes) {
    const WantTake dnsAuto{"failed", "transient", "retry_now", ""}, exhausted{"failed", "transient", "exhausted", ""};
    auto by = [](WantTake w, const std::string& who) {
        w.by = who;
        return w;
    };
    const WantTake done{"committed", "", "", ""};
    if (takes == 1) return {done};
    if (takes == 2) return {{"unknown", "ambiguous", "ask_person", ""}, by(done, "user")};
    if (takes == 3) return {dnsAuto, by(dnsAuto, "automatic"), by(done, "automatic")};
    return {dnsAuto, by(dnsAuto, "automatic"), by(exhausted, "automatic"), by(exhausted, "user"), by(exhausted, "user"), by(done, "user")};
}

// Everything AC-1 asks of the history of one request, as problems.
Strings historyProblems(WorkspaceStore& store, const ts::Made& m, const std::string& proposal) {
    Strings out;
    auto h = readTakeHistory(store, m.task.task);
    if (!h.ok()) return {"refused: " + h.error().code};
    if (h->chains.size() != 1) return {"expected one chain, got " + std::to_string(h->chains.size())};
    const TakeChain& c = h->chains.front();
    const auto want = wanted(static_cast<int>(m.attempts.size()));
    if (c.takes.size() != m.attempts.size()) return {"takes listed: " + std::to_string(c.takes.size()) + ", requests recorded: " + std::to_string(m.attempts.size())};
    std::int64_t sum = 0;
    for (std::size_t i = 0; i < c.takes.size(); ++i) {
        const TakeRow& t = c.takes[i];
        const std::string at = "take " + std::to_string(i + 1) + ": ";
        if (t.take != static_cast<int>(i) + 1 || t.attempt != m.attempts[i]) out.push_back(at + "out of order");
        if (outcomeName(t.outcome) != want[i].outcome || t.failureClass != want[i].cls || t.decision != want[i].decision || t.retriedBy != want[i].by)
            out.push_back(at + std::string(outcomeName(t.outcome)) + "/" + t.failureClass + "/" + t.decision + "/" + t.retriedBy);
        if (t.retryOf != (i == 0 ? std::nullopt : std::optional<AttemptId>(m.attempts[i - 1]))) out.push_back(at + "wrong predecessor");
        if (!t.countedMicros) out.push_back(at + "no counted cost");
        sum += t.countedMicros.value_or(0);
    }
    RequestJournal journal(store);
    if (sum != journal.budgetUsage(m.task.session).value().countedMicros) out.push_back("the counted costs do not add up to the journal's total");
    if (!c.problem.empty()) out.push_back("reported as " + c.problem);
    if (!c.candidate || !m.receipt || *c.candidate != m.receipt->candidate) out.push_back("the candidate is not the one received");
    if (!c.proposal || proposalStatusName(*c.proposal) != proposal) out.push_back("the proposal is not " + proposal);
    std::size_t stored = 0;
    for (const auto& a : m.attempts) stored += store.read().value()->candidateForAttempt(a).value() ? 1u : 0u;
    if (stored != 1) out.push_back(std::to_string(stored) + " candidate records");
    return out;
}

using Requester = std::function<ts::Made(WorkspaceStore&, const std::string&, int, int)>;
Strings runProblems(const Requester& request) {
    Strings out;
    for (const int takes : {1, 2, 3, 6}) {
        MemoryWorkspaceStore store;
        if (!WorkspaceService::create(store, "takes").ok()) return {"no song"};
        const auto before = ts::heads(store);
        const ts::Made m = request(store, "bass", takes, 40 + takes);
        const std::string name = std::to_string(takes) + " takes: ";
        if (!m.error.empty()) out.push_back(name + "fixture " + m.error);
        if (ts::heads(store) != before) out.push_back(name + "a branch moved before the person accepted");
        for (const auto& p : historyProblems(store, m, "pending")) out.push_back(name + p);
        if (!out.empty()) continue;
        if (const auto e = ts::approve(store, m, 40 + takes); !e.empty()) out.push_back(name + "approval refused: " + e);
        if (ts::heads(store) == before) out.push_back(name + "the accepted candidate did not reach main");
        for (const auto& p : historyProblems(store, m, "approved")) out.push_back(name + "after approval: " + p);
    }
    return out;
}

// F1: every retry recorded as a request of its own (no retry_of link), as if MG-372 kept no chain.
ts::Made unlinked(WorkspaceStore& store, const std::string& role, int takes, int top) {
    ts::Made m;
    m.task = rs::newTask(store, role);
    RequestJournal journal(store);
    for (int i = 0; i < takes; ++i) {
        auto intent = journal.recordIntent(rs::intentFor(m.task));
        if (!intent.ok()) {
            m.error = intent.error().code;
            return m;
        }
        m.attempts.push_back(intent->attempt);
        (void)journal.dispatch(m.attempts.back(), [](DispatchPermit p) { return p.consume(); });
        if (i + 1 < takes) (void)journal.recordFailure(m.attempts.back(), "http.503", Usage{});
    }
    ts::receive(store, m, top);
    return m;
}
// A run that applies its own result.
ts::Made selfApplied(WorkspaceStore& store, const std::string& role, int takes, int top) {
    ts::Made m = ts::request(store, role, takes, top);
    auto svc = WorkspaceService::open(store);
    auto head = svc->snapshot("main").take();
    (void)svc->commit(ChangeRequest{"main", head.token.str(), ts::part(top), ChangeKind::ManualEdit, "applied by itself"}, Actor::user());
    return m;
}

int ac01() {
    for (const auto& p : runProblems(ts::request)) check(false, p);
    check(!runProblems(unlinked).empty(), "planted F1 (retries without their link) is caught");
    check(!runProblems(selfApplied).empty(), "planted: a result applied before acceptance is caught");
    return 0;
}

// Attempts and journal rows written straight into the store, as a damaged or older project would hold them.
struct Raw {
    explicit Raw(MemoryWorkspaceStore& s) : store(s), task(rs::newTask(s, "raw")) {}
    MemoryWorkspaceStore& store;
    rs::Task task;
    std::int64_t clock = utcNow().ms;
    AttemptId id() { return processIdGenerator().next<IdKind::Attempt>().value(); }
    bool add(const std::vector<std::pair<AttemptId, std::optional<AttemptId>>>& rows, bool journal = true) {
        auto tx = std::move(store.write()).take();
        for (const auto& [attempt, of] : rows) {
            const UtcTime t{++clock};
            AttemptRecord a;
            a.id = attempt;
            a.task = task.task;
            a.state = DispatchState::Failed;
            a.reservedBudgetMicros = 5;
            a.createdAt = a.updatedAt = t;
            if (!tx->insertAttempt(a).ok()) return false;
        }
        clock -= static_cast<std::int64_t>(rows.size());
        for (const auto& [attempt, of] : rows) {  // after the attempts: a link names an attempt that is stored
            const UtcTime t{++clock};
            if (!journal) continue;
            JournalEntry e;
            e.attempt = attempt;
            e.requestDigest = rs::kDigest;
            e.retryOf = of;
            e.dispatchedAt = t;
            e.createdAt = e.updatedAt = t;
            if (!tx->insertJournalEntry(e).ok()) return false;
        }
        return tx->commit().ok();
    }
};

int details() {
    MemoryWorkspaceStore store;
    check(WorkspaceService::create(store, "takes").ok(), "song");
    {
        auto none = readTakeHistory(store, processIdGenerator().next<IdKind::Task>().value());
        check(!none.ok() && none.error().code == "ws.take_history.not_found", "an unknown task is refused");
        check(tasksWithTakes(store).value().empty(), "a song without requests lists no task");
        const rs::Task idle = rs::newTask(store, "idle");
        check(readTakeHistory(store, idle.task).value().chains.empty() && tasksWithTakes(store).value().empty(), "a task without requests has no takes");
    }
    // ---- F2: a candidate stored for the failed take too
    ts::Made two = ts::request(store, "bass", 3, 50);
    {
        const auto good = store.read().value()->candidateForAttempt(two.attempts.back()).value();
        check(good.has_value(), "candidate");
        CandidateRecord extra = *good;
        extra.id = processIdGenerator().next<IdKind::Candidate>().value();
        extra.attempt = two.attempts.front();
        auto tx = std::move(store.write()).take();
        check(tx->insertCandidate(extra).ok() && tx->commit().ok(), "second candidate planted");
        const auto h = readTakeHistory(store, two.task.task).take();
        const Json j = takeHistoryToJson(h);
        check(h.chains.size() == 1 && h.chains[0].problem == "ws.take_history.inconsistent" && !h.chains[0].candidate &&
                  j.dump().find(good->id.str()) == std::string::npos && j.dump().find(extra.id.str()) == std::string::npos && j["chains"].asArray()[0]["problem"].asString() == "ws.take_history.inconsistent",
              "planted F2 (two candidates) is reported and neither is named: " + j.dump());
    }
    // ---- damaged links
    {
        Raw circle(store);
        const auto a = circle.id(), b = circle.id();
        check(circle.add({{a, b}, {b, a}}), "circle planted");
        const auto h = readTakeHistory(store, circle.task.task).take();
        check(h.chains.size() == 1 && h.chains[0].takes.size() == 2 && h.chains[0].problem == "ws.take_history.damaged_chain", "a circle is reported once");
        Raw longer(store);
        std::vector<std::pair<AttemptId, std::optional<AttemptId>>> rows;
        for (int i = 0; i <= kMaxAttemptsLimit; ++i) rows.push_back({longer.id(), i ? std::optional<AttemptId>(rows.back().first) : std::nullopt});
        check(longer.add(rows), "long chain planted");
        check(readTakeHistory(store, longer.task.task).value().chains.at(0).problem == "ws.take_history.damaged_chain", "a chain beyond the limit is reported");
        Raw fork(store);
        const auto f = fork.id();
        check(fork.add({{f, std::nullopt}, {fork.id(), f}, {fork.id(), f}}), "fork planted");
        const auto forked = readTakeHistory(store, fork.task.task).take();
        check(forked.chains.size() == 1 && forked.chains[0].takes.size() == 3 && forked.chains[0].problem == "ws.take_history.damaged_chain", "a fork is reported");
        Raw gone(store), other(store);  // the link names an attempt of another request
        const auto elsewhere = other.id();
        check(other.add({{elsewhere, std::nullopt}}) && gone.add({{gone.id(), elsewhere}}), "gone predecessor planted");
        check(readTakeHistory(store, gone.task.task).value().chains.at(0).problem == "ws.take_history.damaged_chain", "a missing predecessor is reported");
    }
    // ---- an older project: attempts without a journal entry or decision; 103 separate requests
    {
        Raw old(store);
        std::vector<std::pair<AttemptId, std::optional<AttemptId>>> rows;
        for (int i = 0; i < 103; ++i) rows.push_back({old.id(), std::nullopt});
        check(old.add(rows, false), "older attempts planted");
        const auto h = readTakeHistory(store, old.task.task).take();
        check(h.chains.size() == kMaxTakeChains && h.truncated == 3 && h.chains[0].takes[0].attempt == rows[0].first, "100 chains shown, 3 counted as left out");
        const TakeRow& t = h.chains[0].takes[0];
        check(t.failureClass == kTakeNotRecorded && t.decision == kTakeNotRecorded && t.take == 1 && t.countedMicros == 5 && !t.retryOf,
              "what was not recorded says so");
    }
    // ---- a retry charged through the provider ledger: with a price, and with none (unknown, never shown as 0)
    for (const bool priced : {true, false}) {
        const std::string label = priced ? "priced" : "unpriced";
        ProviderBudgetLedger ledger(store);
        check(ledger.openSession(label, BudgetLimitValues{}).ok(), "ledger session");
        RequestJournal journal(store);
        RetryPolicy policy(journal);
        ts::Made m;
        m.task = rs::newTask(store, label);
        rs::ScriptedProvider p({rs::http(429)});
        auto run = runWithRetryPolicy(policy, p, rs::request(), rs::intentFor(m.task));
        ReservationRequest rr;
        rr.sessionLabel = label;
        rr.role = "bass";
        rr.providerProfile = "prof_claude_default";
        rr.model = "claude-model";
        rr.inputTokens = rr.outputTokens = 100;
        if (priced) rr.costMicros = 700;
        auto held = ledger.reserve(rr);
        check(run.ok() && held.ok(), "paused request and ledger reservation");
        auto next = policy.retryAfterPause(run->attempts[0], held->id, Actor::user(), rs::kDigest);
        check(next.ok(), "wait and retry");
        const auto h = readTakeHistory(store, m.task.task).take();
        check(h.chains.size() == 1 && h.chains[0].takes.size() == 2 && h.chains[0].takes[1].retriedBy == "user" && h.chains[0].takes[0].decision == "pause",
              label + ": the paused take and its retry by the person");
        const auto counted = h.chains[0].takes[1].countedMicros;
        check(priced ? counted == 700 : !counted.has_value(), label + ": the ledger's charge, unknown when it has no price");
        check(takeHistoryToJson(h)["chains"].asArray()[0]["takes"].asArray()[1]["counted_micros"].isNull() == !priced, label + ": JSON");
        check(!h.chains[0].candidate && h.chains[0].problem.empty(), label + ": no candidate yet");
    }
    // ---- F4: text planted in a stored decision
    {
        Raw planted(store);
        const auto a = planted.id(), b = planted.id();
        check(planted.add({{a, std::nullopt}, {b, a}}), "attempts");
        auto tx = std::move(store.write()).take();
        for (const char* kind : {"attempt.retry_decision", "attempt.retry_explicit"}) {
            Json p = Json::object();
            p["class"] = rs::kSecret;
            p["action"] = rs::kSecret;
            p["actor"] = "D:/homes/someone/" + rs::kSecret;
            check(tx->appendEvent(EventRecord{processIdGenerator().next<IdKind::Event>().value(), kind, a.str(), p.dump(), utcNow()}).ok(), "event");
        }
        check(tx->commit().ok(), "events");
        const std::string text = takeHistoryToJson(readTakeHistory(store, planted.task.task).take()).dump();
        check(text.find(rs::kSecret) == std::string::npos && text.find("someone") == std::string::npos, "planted F4 (text in an event) stays out: " + text);
    }
    // ---- F3: reading writes nothing. What the store holds changes only when a commit is published, whichever table it wrote,
    // so the probe is the number of published commits. It sees a reader that writes an event and one that writes another table.
    {
        auto writes = [&](const std::function<void()>& read) {
            const std::size_t commits = store.publishedCommitsForTest();
            read();
            return store.publishedCommitsForTest() != commits;
        };
        check(!writes([&] {
            (void)readTakeHistory(store, two.task.task);
            (void)tasksWithTakes(store);
        }), "reading writes nothing");
        check(writes([&] {
            (void)readTakeHistory(store, two.task.task);
            auto tx = std::move(store.write()).take();
            (void)tx->appendEvent(EventRecord{processIdGenerator().next<IdKind::Event>().value(), "history.read", two.task.task.str(), "{}", utcNow()});
            (void)tx->commit();
        }), "planted F3 (a reader that writes) is caught");
        const std::size_t events = ts::eventCount(store);
        const auto heads = ts::heads(store);
        check(writes([&] {
            (void)readTakeHistory(store, two.task.task);
            auto tx = std::move(store.write()).take();
            check(tx->setTaskStatus(two.task.task, TaskStatus::Failed, "planted", utcNow()).ok() && tx->commit().ok(), "planted task change");
        }), "planted F3 (a reader that changes a task) is caught");
        check(ts::eventCount(store) == events && ts::heads(store) == heads, "that change is in no event and no branch");
    }
    // ---- FR-013: 100 chains of 10 takes
    {
        Raw big(store);
        std::vector<std::pair<AttemptId, std::optional<AttemptId>>> rows;
        for (int c = 0; c < 100; ++c)
            for (int k = 0; k < 10; ++k) rows.push_back({big.id(), k ? std::optional<AttemptId>(rows.back().first) : std::nullopt});
        check(big.add(rows), "large task");
        const auto t0 = std::chrono::steady_clock::now();
        const auto h = readTakeHistory(store, big.task.task).take();
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        check(h.chains.size() == 100 && h.chains[99].takes.size() == 10 && h.chains[99].problem.empty(), "100 chains of 10 takes");
        check(ms < 1000, "read in " + std::to_string(ms) + " ms");
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(take_history_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = ac01();
    else if (which == "details") rc = details();
    else std::printf("usage: take_history_check ac01 | details\n");
    if (rc == 2) return 2;
    if (failures) {
        std::printf("take_history_check %s: %d FAIL\n", which.c_str(), failures);
        return 1;
    }
    std::printf("take_history_check %s: OK\n", which.c_str());
    return 0;
}
