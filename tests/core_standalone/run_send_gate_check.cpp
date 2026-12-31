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
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/run_send_gate.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/lock_rule.h"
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
    SG_CHECK(w.controls->resume(w.sid, user, true).ok() && w.status() == "ok");
    // A pause that waits for a running task counts too.
    SG_CHECK(mgtest::moveTask(*w.sessions, w.sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
    SG_CHECK(mgtest::moveTask(*w.sessions, w.sid, "form@song", TaskState::Running, TaskActor::systemActor()).ok());
    SG_CHECK(w.controls->pause(w.sid, user).ok() && w.status() == "orch.pause.pending");
    SG_CHECK(w.controls->resume(w.sid, user, true).ok() && w.status() == "ok");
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

// The last question: after stop and pause, before every send, and its refusal keeps its own code.
std::string lastCheck() {
    ai::StructuredResponse limited;
    limited.failure = ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "HTTP 429", 429, 0);
    ai::StructuredRequest req;
    req.system = "s";
    req.turns = {{"user", "u", {}, {}}};
    const std::string hash = ai::requestSchemaHash(req);
    std::string order;
    bool locked = false;
    req.askToSend = [&](ai::SendAsk) { order += 'p'; return ai::SendAnswer::Yes; };
    req.lastCheck = [&] { order += 'l'; return locked ? Status::fail("x.locked", "LEAD is locked") : okStatus(); };
    SG_CHECK(ai::requestSchemaHash(req) == hash);
    ai::ScriptedModelProvider inner("scripted", ai::localCompatibleCapabilities(false), {limited});
    // The lock is set while the budget layer waits after the rate limit.
    struct Clock : NoSleepClock {
        bool* locked;
        bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override { *locked = true; return NoSleepClock::sleepMs(ms, cancel); }
    } clock;
    clock.locked = &locked;
    limited.failure.retryAfterMs = 1000;
    ai::ScriptedModelProvider waits("scripted", ai::localCompatibleCapabilities(false), {limited});
    ai::BudgetedProvider b(waits, {}, {}, {}, &clock);
    auto r = b.send(req);
    SG_CHECK(!r.ok && r.failure.code == "x.locked" && r.failure.message == "LEAD is locked" && ai::failedBeforeSending(r.failure));
    SG_CHECK(waits.calls() == 1 && order == "lpl");
    SG_CHECK(!b.ledger().attempts().back().sent);
    // Stopped wins over locked: the lock isn't asked.
    order.clear();
    locked = false;  // set again during the wait
    req.askToSend = [&](ai::SendAsk) { order += 'p'; return ai::SendAnswer::No; };
    ai::BudgetedProvider stopped(inner, {}, {}, {}, &clock);
    r = stopped.send(req);
    SG_CHECK(r.failure.code == "budget.cancelled" && inner.calls() == 1 && order == "lp");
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

// Counts as a model that costs money, or as one on this computer.
struct Model : ai::ModelProvider {
    bool paid = true;
    int calls = 0, unrecorded = 0;
    std::string name() const override { return "stand-in"; }
    bool isMock() const override { return false; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(paid); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++calls;
        unrecorded += req.recorded ? 0 : 1;
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }
};

// No paid request without a stored place for its answer.
std::string storedPlace() {
    World w;
    SG_CHECK(w.ok);
    const std::vector<std::string> roles = {"music_theorist", "transition_specialist", "bass_specialist"};
    const auto runner = [&](LoopTaskResolver taskFor) {
        DurableRoleLoopConfig c;
        c.openStore = [&w] { return Result<std::shared_ptr<WorkspaceStore>>(std::shared_ptr<WorkspaceStore>(&w.store, [](WorkspaceStore*) {})); };
        c.taskFor = std::move(taskFor);
        c.runId = "c1";
        return durableRoleLoopRunner(std::move(c));
    };
    ai::StructuredRequest req;
    req.system = "s";
    req.turns = {{"user", "u", {}, {}}};
    Model model;
    const auto ask = [&](const std::string& role) { return sendRecorded(runner(sessionRoleTask(w.sid)), role, model, req, {}); };

    SG_CHECK(!sessionRoleTask(w.sid)(w.store, "music_theorist").value());  // the song's plan has no task for this role
    auto r = ask("music_theorist");
    SG_CHECK(!r.ok && r.failure.code == kNoPlaceCode && ai::failedBeforeSending(r.failure) && model.calls == 0);
    DurableRoleLoopConfig shut;  // the song file can't be opened
    shut.openStore = [] { return Result<std::shared_ptr<WorkspaceStore>>(Error{"ws.store.open", "locked"}); };
    shut.taskFor = sessionRoleTask(w.sid);
    shut.runId = "c1";
    r = sendRecorded(durableRoleLoopRunner(shut), "form_specialist", model, req, {});
    SG_CHECK(!r.ok && r.failure.code == kNoPlaceCode && model.calls == 0);
    model.paid = false;  // a free model may answer in memory
    SG_CHECK(ask("music_theorist").ok && model.calls == 1 && model.unrecorded == 1);

    model.paid = true;
    GuidedMode guided(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    const auto approved = [&](const SessionId& s) { return guided.status(s).value().planChoice == DecisionChoice::Approve; };
    const auto plan = w.sessions->load(w.sid).value().graph;
    SG_CHECK(planDigest(plan) == sha256Hex(plan.toJson().dump()));  // an approval stored before still counts
    SG_CHECK(ensureRoleTasks(w.store, w.sid, roles).ok());
    const auto more = w.sessions->load(w.sid).value().graph;
    SG_CHECK(more.tasks().size() > plan.tasks().size() && planDigest(more) == planDigest(plan) && approved(w.sid));
    SG_CHECK(readyTasks(more, {}).ready == readyTasks(plan, {}).ready);  // no work to start
    const auto count = [&](const SessionId& s) { return w.sessions->load(s).value().tasks.size(); };
    const auto tasks = count(w.sid);
    SG_CHECK(ensureRoleTasks(w.store, w.sid, roles).ok() && count(w.sid) == tasks);  // once
    SG_CHECK(ask("music_theorist").ok && model.calls == 2 && model.unrecorded == 1);
    SG_CHECK(ask("music_theorist").ok && model.calls == 2);  // answered: read from the song
    SG_CHECK(!ensureRoleTasks(w.store, w.sid, {"no_such_role"}).ok());
    SG_CHECK((rolesWithoutRecord(w.store, w.sid, "c1", roles) == std::vector<std::string>{"transition_specialist", "bass_specialist"}));
    SG_CHECK(rolesWithoutRecord(w.store, w.sid, "c2", roles) == roles);

    // A run of the Session tab: one session of its own kind, used again until it is closed.
    const auto own = answerSession(w.store, "main", roles);
    SG_CHECK(own.ok() && own.value() != w.sid && count(own.value()) == roles.size());
    SG_CHECK(answerSession(w.store, "main", {"music_theorist", "melody_specialist"}).value() == own.value() && count(own.value()) == roles.size() + 1);
    // Its run can be paused, though nobody approved a plan for it.
    SG_CHECK(!w.controls->pause(own.value(), TaskActor::user()).ok());
    SG_CHECK(w.controls->noteRun(own.value(), TaskActor::user()).ok() && w.controls->pause(own.value(), TaskActor::user()).ok());
    SG_CHECK(w.sessions->load(own.value()).value().record.status == SessionStatus::Paused);
    SG_CHECK(w.controls->resume(own.value(), TaskActor::user(), true).ok());
    SG_CHECK(w.controls->cancel(own.value(), TaskActor::user()).ok());
    SG_CHECK(!w.controls->noteRun(own.value(), TaskActor::user()).value().started);
    SG_CHECK(!ensureRoleTasks(w.store, own.value(), {"form_specialist"}).ok());
    SG_CHECK(answerSession(w.store, "main", roles).value() != own.value());
    return {};
}

std::string lockText() {
    Composition c = mgtest::modeSong();
    SG_CHECK(ws::lockNames(c).empty());
    c.tracks[0].locked = true;
    SG_CHECK(ws::lockNamesText(ws::lockNames(c)) == c.tracks[0].name);
    c.tracks[0].locked = false;
    c.chords.assign(2, ChordEvent{});
    c.chords[1].locked = true;
    SG_CHECK(ws::lockNamesText(ws::lockNames(c)) == "chord 2");  // MG-4688: a locked chord is named too
    SG_CHECK(ws::lockNamesText({"track:LEAD", "section:B", "chord:0", "note:7", "note:9", "region:x"}) == "chord 1, section B, LEAD, 2 notes, 1 region");
    return {};
}

// MG-4707 FR-002: while saving the song fails the run's gate answers kRunWaitsForSaveCode; the request waits there (nothing
// under way, the run not ended) and goes on only once a save succeeds.
std::string waitsWhileSavingFails() {
    std::atomic<bool> failing{true};
    std::atomic<int> refusals{0};
    RunSendGate g([&] { return failing ? Status::fail(kRunWaitsForSaveCode, "saving the song is failing") : okStatus(); }, {},
                  [&] { ++refusals; });
    std::atomic<int> answer{-1};
    std::thread run([&] { answer = g.beginSend().ok() ? 1 : 0; });
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    const bool waited = answer == -1 && g.waitsForSave() && !g.inFlight() && !g.stopped() && refusals == 0;
    // A role that may send nothing starts all the same; a tool turn waits. A paused or stopped run starts no role.
    RunSendGate roles([&] { return failing ? Status::fail(kRunWaitsForSaveCode, "saving the song is failing") : okStatus(); });
    const bool roleStarts = roles.admitRole().ok() && !roles.waitsForSave();
    std::atomic<int> turn{-1}, paused{-1};
    std::thread tools([&] { turn = roles.admit().ok() ? 1 : 0; });
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    const bool turnWaits = turn == -1 && roles.waitsForSave();
    roles.pause();
    std::thread next([&] { paused = roles.admitRole().ok() ? 1 : 0; });
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    const bool pauseHolds = paused == -1;
    roles.stop();
    tools.join();
    next.join();
    failing = false;  // a save succeeded
    run.join();
    SG_CHECK(waited);
    SG_CHECK(roleStarts && turnWaits && pauseHolds && turn == 0 && paused == 0);
    SG_CHECK(answer == 1 && g.inFlight() && !g.waitsForSave());
    g.endSend();
    return {};
}

}  // namespace

MG_TEST_MAIN(run_send_gate_check) {
    const std::pair<const char*, std::string (*)()> steps[] = {
        {"gate", gateGoesWaitsStops}, {"stored status", storedStatuses}, {"late sends", lateSends}, {"tool turns", toolTurns},
        {"last check", lastCheck}, {"stored place", storedPlace}, {"lock text", lockText},
        {"save failing", waitsWhileSavingFails}};
    for (const auto& [name, step] : steps)
        if (const std::string why = step(); !why.empty()) {
            std::printf("run_send_gate_check: %s: %s\n", name, why.c_str());
            return 1;
        }
    std::printf("run_send_gate_check: OK\n");
    return 0;
}
