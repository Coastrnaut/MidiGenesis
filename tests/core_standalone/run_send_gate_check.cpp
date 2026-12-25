// MG-4749: the run send gate (Qt-free, links only mg_core). The gate goes, waits and stops; every stored session status gives
// its answer; the budget layer asks again before a request that had to wait; the tool loop asks before a turn is recorded.
// Scripted providers only: nothing is sent.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/run_send_gate.h"
#include "midigenesis/orchestration/session_controls.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define SG_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

template <class F>
bool soon(F f) {
    for (int i = 0; i < 1000; ++i) {
        if (f()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return false;
}

std::string gateGoesWaitsStops() {
    std::atomic<int> changes{0}, refusals{0};
    std::atomic<int> code{0};  // 0 ok, 1 stored pause, 2 cancelled
    RunSendGate g(
        [&] {
            return code == 1 ? Status::fail("orch.pause.paused", "") : code == 2 ? Status::fail("orch.cancel.cancelled", "") : okStatus();
        },
        [&] { ++changes; }, [&] { ++refusals; });
    SG_CHECK(g.beginSend().ok() && g.inFlight());
    g.pause();
    g.endSend();  // a request that was under way ends normally while paused
    SG_CHECK(!g.inFlight() && changes == 1);

    const auto waits = [&](auto wake) {  // whether the question waited until `wake` and was then answered with yes
        std::atomic<int> answer{-1};
        std::thread run([&] { answer = g.admit().ok() ? 1 : 0; });
        std::this_thread::sleep_for(std::chrono::milliseconds(700));
        const bool waited = answer == -1 && g.paused();
        wake();
        run.join();
        return waited && answer == 1;
    };
    SG_CHECK(waits([&] { g.resume(); }));
    code = 1;
    SG_CHECK(waits([&] { code = 0; }));  // a stored pause that is lifted elsewhere
    SG_CHECK(!g.paused());

    // The stored status ends the run: told once, and it stays ended.
    code = 2;
    SG_CHECK(!g.beginSend().ok() && !g.inFlight());
    code = 0;
    SG_CHECK(!g.admit().ok() && g.stopped() && refusals == 1);
    SG_CHECK(g.refusal() && g.refusal()->code == "orch.cancel.cancelled");

    // Stop wakes a waiting run; the person's stop is no stored refusal.
    RunSendGate s;
    s.pause();
    std::atomic<bool> refused{false};
    std::thread run([&] { refused = !s.admit().ok(); });
    SG_CHECK(soon([&] { return s.paused(); }));
    s.stop();
    run.join();
    SG_CHECK(refused && !s.refusal());

    // A request that waits inside the chain.
    auto late = std::make_shared<RunSendGate>();
    {
        GatedRequest one(late);
        SG_CHECK(one.ask(ai::SendAsk::WhenAllowed) == ai::SendAnswer::Yes && late->inFlight());
        SG_CHECK(one.ask(ai::SendAsk::Waits) == ai::SendAnswer::Yes && !late->inFlight());  // waiting for its turn: not under way
        late->pause();
        SG_CHECK(one.ask(ai::SendAsk::Now) == ai::SendAnswer::Wait && !late->inFlight());  // does not block
        late->resume();
        SG_CHECK(one.ask(ai::SendAsk::Now) == ai::SendAnswer::Yes && late->inFlight());
    }
    SG_CHECK(!late->inFlight());
    late->stop();
    GatedRequest none(late);
    for (auto a : {ai::SendAsk::Waits, ai::SendAsk::Now, ai::SendAsk::WhenAllowed}) SG_CHECK(none.ask(a) == ai::SendAnswer::No);
    SG_CHECK(!late->inFlight());
    return {};
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<RequestJournal> journal;
    std::optional<SessionControls> controls;
    SessionId sid;
    bool ok = false;
    World() {
        song.emplace(WorkspaceService::create(store, "gate", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) return;
        sessions.emplace(store, ids, mgtest::StepClock{});
        journal.emplace(store, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(*sessions, SessionMode::Guided, "main");
        if (!s.ok()) return;
        sid = s.value();
        controls.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
        ok = GuidedMode(*song, *sessions, ids, mgtest::StepClock{}).decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok();
    }
    std::string status() {
        const Status s = storedRunStatus(store, sid);
        return s.ok() ? "ok" : s.error().code;
    }
    bool set(SessionStatus to) {
        auto row = std::move(store.read()).take()->session(sid);
        if (!row.ok() || !row.value()) return false;
        row.value()->status = to;
        auto tx = store.write();
        return tx.ok() && tx.value()->updateSession(*row.value()).ok() && tx.value()->commit().ok();
    }
};

std::string storedStatuses() {
    const auto user = TaskActor::user();
    World w;
    SG_CHECK(w.ok && w.status() == "ok");
    SG_CHECK(w.controls->start(w.sid, user).ok() && w.status() == "ok");
    SG_CHECK(w.controls->pause(w.sid, user).ok() && w.status() == "orch.pause.paused");
    SG_CHECK(w.controls->resume(w.sid, user).ok() && w.status() == "ok");
    // A pause that waits for a running task counts too.
    SG_CHECK(mgtest::moveTask(*w.sessions, w.sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
    SG_CHECK(mgtest::moveTask(*w.sessions, w.sid, "form@song", TaskState::Running, TaskActor::systemActor()).ok());
    SG_CHECK(w.controls->pause(w.sid, user).ok() && w.status() == "orch.pause.pending");
    SG_CHECK(w.controls->resume(w.sid, user).ok() && w.status() == "ok");
    SG_CHECK(w.controls->cancel(w.sid, user).ok() && w.status() == "orch.cancel.cancelled");

    World other;
    SG_CHECK(other.ok && other.set(SessionStatus::Interrupted) && other.status() == "orch.session.interrupted");
    SG_CHECK(other.set(SessionStatus::Completed) && other.status() == "orch.session.closed");
    const Status missing = storedRunStatus(other.store, w.sid);
    SG_CHECK(!missing.ok() && missing.error().code == "orch.session.not_found" && !runMayWait(missing.error()));
    return {};
}

struct NoSleepClock : ai::BudgetClock {
    std::int64_t now = 0;
    std::int64_t nowMs() override { return now; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        now += ms;
        return !cancel.load();
    }
};

std::string lateSends() {
    ai::StructuredResponse limited;
    limited.failure = ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "HTTP 429", 429, 0);
    ai::StructuredRequest req;
    req.system = "s";
    req.turns = {{"user", "u", {}, {}}};
    const std::string hash = ai::requestSchemaHash(req);
    int asked = 0;
    req.askToSend = [&](ai::SendAsk) { return ++asked < 2 ? ai::SendAnswer::Yes : ai::SendAnswer::No; };  // yes to the first repeat, no to the second
    SG_CHECK(ai::requestSchemaHash(req) == hash);
    {
        ai::ScriptedModelProvider inner("scripted", ai::localCompatibleCapabilities(false), {limited});
        NoSleepClock clock;
        ai::BudgetedProvider b(inner, {}, {}, {}, &clock);
        const auto r = b.send(req);
        SG_CHECK(!r.ok && r.failure.code == "budget.cancelled" && asked == 2 && inner.calls() == 2);
    }
    // The pace: the first request goes at once, the second waits and is asked about.
    ai::StructuredResponse good;
    good.ok = true;
    good.text = "{}";
    good.stopReason = ai::StopReason::EndTurn;
    ai::ScriptedModelProvider inner("scripted", ai::localCompatibleCapabilities(false), {good});
    NoSleepClock clock;
    ai::BudgetLimits limits;
    limits.requestsPerMinute = 1;
    ai::BudgetedProvider b(inner, limits, {}, {}, &clock);
    asked = 5;
    SG_CHECK(b.send(req).ok && asked == 5);
    SG_CHECK(!b.send(req).ok && asked == 6 && inner.calls() == 1);
    return {};
}

// Counts what the loop records; saves nothing.
struct Journal : ai::ToolLoopJournal {
    int sends = 0;
    std::optional<ai::StructuredResponse> savedResponse(int) override { return std::nullopt; }
    std::optional<ai::ProviderFailure> beforeSend(int, const ai::StructuredRequest&) override {
        ++sends;
        return std::nullopt;
    }
    std::optional<ai::ProviderFailure> afterResponse(int, const ai::StructuredResponse&) override { return std::nullopt; }
    std::optional<ai::ToolOutcome> savedToolResult(int, const ai::ToolCall&) override { return std::nullopt; }
    std::optional<ai::ProviderFailure> beforeTool(int, const ai::ToolCall&) override { return std::nullopt; }
    std::optional<ai::ProviderFailure> afterTool(int, const ai::ToolCall&, const ai::ToolOutcome&) override { return std::nullopt; }
};

std::string toolTurns() {
    ai::ScriptedModelProvider inner("scripted", ai::localCompatibleCapabilities(false), {ai::StructuredResponse{}});
    ai::StructuredRequest req;
    req.system = "s";
    req.turns = {{"user", "u", {}, {}}};
    Journal journal;
    ai::ToolLoopOptions o;
    o.journal = &journal;
    o.mayTakeTurn = [] { return false; };
    const auto r = ai::runToolLoop(inner, req, {}, o);
    SG_CHECK(!r.ok && r.failure.code == "budget.cancelled" && ai::failedBeforeSending(r.failure));
    SG_CHECK(inner.calls() == 0 && journal.sends == 0);  // not sent, and not recorded as sent
    return {};
}

}  // namespace

int main() {
    const std::pair<const char*, std::string (*)()> steps[] = {
        {"gate", gateGoesWaitsStops}, {"stored status", storedStatuses}, {"late sends", lateSends}, {"tool turns", toolTurns}};
    for (const auto& [name, step] : steps)
        if (const std::string why = step(); !why.empty()) {
            std::printf("run_send_gate_check: %s: %s\n", name, why.c_str());
            return 1;
        }
    std::printf("run_send_gate_check: OK\n");
    return 0;
}
