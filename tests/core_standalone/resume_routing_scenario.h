#pragma once
// MG-494 resume/retry routing scenarios, shared by the Qt-free memory-store check (core.resume_routing_standalone) and
// the SQLite file test (test_resume_routing_sqlite). `open()` returns the store; `restart()` simulates a process
// crash and restart (a file store is dropped and reopened; the memory store keeps its state). Every provider here is a
// scripted, labelled mock; no network. Each function returns an empty string on success, else the failed check.
#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/retry_policy.h"
#include "midigenesis/workspace/service.h"

namespace resume_routing {

using namespace mg::ws;
namespace ai = mg::ai;

#define RR_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)
#define RR_TRY(expr) do { std::string e_ = (expr); if (!e_.empty()) return e_; } while (0)

inline const std::string kLabel = "song-resume";
inline const std::string kPrompt = "Write an eight bar answer phrase for the melody track.";

inline mg::Json parseJson(const char* s) { return mg::Json::parse(s).value(); }

struct Ids {
    SessionId session;
    TaskId task;
};

// A plain (non-orchestration) session with one task and an open provider budget.
inline std::string setup(WorkspaceStore& store, Ids& out) {
    auto svc = WorkspaceService::create(store, "resume routing");
    RR_CHECK(svc.ok());
    auto head = svc.value().snapshot("main");
    RR_CHECK(head.ok());
    IdGenerator& g = processIdGenerator();
    auto tx = std::move(store.write()).take();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{g.next<IdKind::Session>().value(), head->branch.id, SessionMode::Guided, std::nullopt, "{}",
                             SessionStatus::Active, t, t};
    TaskRecord task;
    task.id = g.next<IdKind::Task>().value();
    task.session = s.id;
    task.role = "melody";
    task.baseRevision = head->revision.id;
    task.providerProfile = "pp_00112233aabbccdd";
    task.createdAt = task.updatedAt = t;
    RR_CHECK(tx->insertSession(s).ok());
    RR_CHECK(tx->insertTask(task).ok());
    RR_CHECK(tx->commit().ok());
    tx.reset();
    out = {s.id, task.id};
    BudgetLimitValues limits;
    limits.maxCostMicros = 10'000'000;
    RR_CHECK(ProviderBudgetLedger(store).openSession(kLabel, limits).ok());
    RR_CHECK(ProviderBudgetLedger(store).setRoleBudget(kLabel, "melody", limits).ok());
    return {};
}

// ---------------- the three-turn tool loop fixture ----------------

inline ai::StructuredResponse toolUse(std::vector<ai::ToolCall> calls, const std::string& text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.toolCalls = std::move(calls);
    r.stopReason = ai::StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage = {40, 12, 0, 0, true};
    r.model = "mock-model";
    return r;
}

// Answers by conversation position (number of assistant turns already in the request), so a re-sent turn gets an
// answer of the same shape; `variant` changes the wording of re-sent answers to model nondeterminism.
class LoopMock : public ai::ModelProvider {
public:
    explicit LoopMock(std::string name) : name_(std::move(name)) {}
    std::string name() const override { return name_; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        ai::ProviderCapabilities c;
        c.kind = ai::ProviderKind::LocalCompatible;
        c.toolUse = true;
        c.structuredOutput = true;
        c.systemPrompt = true;
        c.maxOutputTokens = 4096;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++calls;
        if (failNext) {
            auto f = *failNext;
            failNext.reset();
            return ai::failedResponse(*this, f);
        }
        const auto assistants = std::count_if(req.turns.begin(), req.turns.end(), [](const ai::ChatTurn& t) { return t.role == "assistant"; });
        const std::string v = calls > 3 ? " (new answer)" : "";
        if (assistants == 0) return toolUse({{"tu_1", "score_read", parseJson(R"({"bar":1})")}}, "Reading the melody." + v);
        if (assistants == 1)
            return toolUse({{"tu_2", "metrics_analyze", parseJson(R"({"bar":1})")}, {"tu_3", "song_propose", parseJson(R"({"bar":2})")}},
                           "Analyzing and proposing." + v);
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "Proposal staged on a draft branch." + v;
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {60, 20, 0, 0, true};
        r.model = "mock-model";
        return r;
    }
    int calls = 0;
    std::optional<ai::ProviderFailure> failNext;

private:
    std::string name_;
};

struct ToolCounts {
    std::map<std::string, int> runs;
};

inline std::vector<ai::ClientTool> loopTools(ToolCounts& counts) {
    const char* schema = R"({"type":"object","properties":{"bar":{"type":"integer"}},"required":["bar"],"additionalProperties":false})";
    auto make = [&](const char* name, const char* desc, std::string answer) {
        ai::ClientTool t;
        t.definition = {name, desc, parseJson(schema), true};
        t.handler = [&counts, n = std::string(name), answer](const mg::Json& in) {
            ++counts.runs[n];
            return ai::ToolOutcome{true, answer + " bar " + std::to_string(in["bar"].asInt())};
        };
        return t;
    };
    return {make("score_read", "Read notes of a bar", "C5 E5 G5 at"), make("metrics_analyze", "Measure a bar", "range 7 semitones at"),
            make("song_propose", "Stage a proposal for a bar", "candidate staged for")};
}

inline ai::StructuredRequest loopRequest() {
    ai::StructuredRequest r;
    r.system = "You are the melody role.";
    r.turns = {{"user", kPrompt, {}, {}}};
    r.maxTokens = 512;
    return r;
}

inline DurableLoopOptions loopOptions() {
    DurableLoopOptions o;
    o.rerunSafe = [](std::string_view tool) { return tool == "score_read" || tool == "metrics_analyze"; };
    return o;
}

// Same conversation shape and saved content (roles, texts, tool calls, tool results).
inline bool sameTranscript(const std::vector<ai::ChatTurn>& a, const std::vector<ai::ChatTurn>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].role != b[i].role || a[i].text != b[i].text || a[i].toolCalls.size() != b[i].toolCalls.size() ||
            a[i].toolResults.size() != b[i].toolResults.size())
            return false;
        for (std::size_t k = 0; k < a[i].toolCalls.size(); ++k)
            if (a[i].toolCalls[k].id != b[i].toolCalls[k].id || a[i].toolCalls[k].name != b[i].toolCalls[k].name ||
                a[i].toolCalls[k].input.dump() != b[i].toolCalls[k].input.dump())
                return false;
        for (std::size_t k = 0; k < a[i].toolResults.size(); ++k)
            if (a[i].toolResults[k].toolUseId != b[i].toolResults[k].toolUseId || a[i].toolResults[k].content != b[i].toolResults[k].content ||
                a[i].toolResults[k].isError != b[i].toolResults[k].isError)
                return false;
    }
    return true;
}

inline std::vector<EventRecord> loopEvents(WorkspaceStore& store, const TaskId& task) {
    auto rd = std::move(store.read()).take();
    auto evs = rd->eventsFor(task.str());
    std::vector<EventRecord> out;
    if (!evs.ok()) return out;
    for (const auto& e : evs.value())
        if (e.kind.rfind("toolloop.", 0) == 0) out.push_back(e);
    return out;
}

// US2: every interruption point of a three-turn loop. For each point the loop is interrupted (no further record is
// written: exactly a crash there), the process restarts, and the loop is resumed. Provider calls over both runs equal
// the uninterrupted three, plus exactly one only where a person explicitly retried a turn whose answer was lost.
inline std::string toolLoopMatrix(const std::function<WorkspaceStore&()>& open, const std::function<void()>& restart) {
    Ids ids;
    RR_TRY(setup(open(), ids));

    // Baseline: uninterrupted.
    ToolCounts baseCounts;
    LoopMock baseMock("mock:qwen-local");
    const auto baseTools = loopTools(baseCounts);
    auto base = runDurableToolLoop(open(), ids.task, "base", baseMock, loopRequest(), baseTools, loopOptions());
    RR_CHECK(base.ok());
    RR_CHECK(base->result.ok && base->status == LoopStatus::FinishedOk && base->providerCalls == 3 && baseMock.calls == 3);
    RR_CHECK(baseCounts.runs["score_read"] == 1 && baseCounts.runs["metrics_analyze"] == 1 && baseCounts.runs["song_propose"] == 1);
    const auto baseline = base->result.transcript;
    RR_CHECK(baseline.size() == 6);
    int records = 0;
    for (const auto& e : loopEvents(open(), ids.task))
        if (mg::Json::parse(e.payload).value()["loop"].asString() == "base") ++records;
    RR_CHECK(records == 14);  // started, 3 x (dispatched, answered), 3 x (tool started, tool result), finished

    // Privacy: loop records hold ids, codes and hashes only - never the prompt, answers or tool results.
    for (const auto& e : loopEvents(open(), ids.task)) {
        RR_CHECK(e.payload.find("eight bar") == std::string::npos);
        RR_CHECK(e.payload.find("Reading the melody") == std::string::npos);
        RR_CHECK(e.payload.find("C5 E5") == std::string::npos);
    }

    // A finished loop resumed: zero calls, zero handler runs, identical transcript.
    {
        LoopMock again("mock:qwen-local");
        ToolCounts c;
        const auto tools = loopTools(c);
        auto r = runDurableToolLoop(open(), ids.task, "base", again, loopRequest(), tools, loopOptions());
        RR_CHECK(r.ok() && r->result.ok && again.calls == 0 && c.runs.empty() && r->replayedTurns == 3 && r->replayedToolResults == 3);
        RR_CHECK(sameTranscript(r->result.transcript, baseline));
        // A different request or tool set is not a resume.
        auto changed = loopRequest();
        changed.turns[0].text += " Use a minor key.";
        auto x = runDurableToolLoop(open(), ids.task, "base", again, changed, tools, loopOptions());
        RR_CHECK(!x.ok() && x.error().code == "ws.toolloop.changed" && again.calls == 0);
    }

    int decisions = 0, lostSubstitutes = 0;
    for (int k = 0; k < records; ++k) {
        const std::string loop = "point-" + std::to_string(k);
        ToolCounts counts;
        LoopMock mock("mock:qwen-local");
        const auto tools = loopTools(counts);
        auto o1 = loopOptions();
        o1.recordLimit = k;
        auto first = runDurableToolLoop(open(), ids.task, loop, mock, loopRequest(), tools, o1);
        RR_CHECK(first.ok());
        RR_CHECK(!first->result.ok && first->result.failure.code == "toolloop.interrupted");
        restart();

        auto info = loopStatus(open(), ids.task, loop);
        RR_CHECK(info.ok());
        bool retried = false;
        if (info->status == LoopStatus::DecisionNeeded) {
            ++decisions;
            // Nothing is sent without the person's decision.
            const int before = mock.calls;
            auto blocked = runDurableToolLoop(open(), ids.task, loop, mock, loopRequest(), tools, loopOptions());
            RR_CHECK(blocked.ok() && !blocked->result.ok && blocked->result.failure.code == "toolloop.decision_needed" && mock.calls == before);
            RR_CHECK(blocked->status == LoopStatus::DecisionNeeded);
            // Only a person decides, and a billable retry needs the acknowledgement.
            auto agent = resolveUnknownTurn(open(), ids.task, loop, Resolution::Retry, Actor::agent("melody"), true);
            RR_CHECK(!agent.ok() && agent.error().code == "ws.toolloop.not_permitted");
            auto noAck = resolveUnknownTurn(open(), ids.task, loop, Resolution::Retry, Actor::user(), false);
            RR_CHECK(!noAck.ok() && noAck.error().code == "ws.toolloop.confirmation");
            auto send = resolveUnknownTurn(open(), ids.task, loop, Resolution::Send, Actor::user(), true);
            RR_CHECK(!send.ok() && send.error().code == "ws.toolloop.choice");
            RR_CHECK(resolveUnknownTurn(open(), ids.task, loop, Resolution::Retry, Actor::user(), true).ok());
            auto twice = resolveUnknownTurn(open(), ids.task, loop, Resolution::Retry, Actor::user(), true);
            RR_CHECK(!twice.ok() && twice.error().code == "ws.toolloop.state");
            retried = true;
        }
        const int callsBefore = mock.calls;
        auto second = runDurableToolLoop(open(), ids.task, loop, mock, loopRequest(), tools, loopOptions());
        RR_CHECK(second.ok());
        RR_CHECK(second->result.ok && second->status == LoopStatus::FinishedOk);
        // No paid call is repeated: three answered turns in all, plus one explicitly authorized re-send.
        RR_CHECK(mock.calls == 3 + (retried ? 1 : 0));
        RR_CHECK(second->providerCalls == mock.calls - callsBefore);
        RR_CHECK(second->resentAfterUnknown == retried);
        // The state-changing tool never runs twice; repeat-safe tools may run again after an interruption.
        RR_CHECK(counts.runs["song_propose"] <= 1 && counts.runs["score_read"] <= 2 && counts.runs["metrics_analyze"] <= 2);
        if (second->lostToolResults > 0) {
            ++lostSubstitutes;
            RR_CHECK(counts.runs["song_propose"] == 1);
            const auto& results = second->result.transcript[4].toolResults;
            RR_CHECK(results.size() == 2 && results[1].isError && results[1].content.find("lost") != std::string::npos);
        } else if (!retried) {
            RR_CHECK(sameTranscript(second->result.transcript, baseline));
        } else {
            // The re-sent turn is a new answer (nondeterminism): only its wording may differ.
            RR_CHECK(second->result.transcript.size() == baseline.size());
        }
        // Resuming a finished loop again: zero calls.
        const int finalCalls = mock.calls;
        auto third = runDurableToolLoop(open(), ids.task, loop, mock, loopRequest(), tools, loopOptions());
        RR_CHECK(third.ok() && third->result.ok && mock.calls == finalCalls && third->providerCalls == 0);
        RR_CHECK(sameTranscript(third->result.transcript, second->result.transcript));
    }
    RR_CHECK(decisions == 3);       // the answer of each of the three turns can be lost after sending
    RR_CHECK(lostSubstitutes == 1);  // song_propose started without a saved result
    auto open1 = openLoops(open());
    RR_CHECK(open1.ok() && open1->empty());
    return {};
}

// Failure outcomes of a turn: a failure that provably sent nothing leaves the turn sendable without a decision; a
// sent failure finishes the loop (resume returns it, zero calls); abandon keeps the loop failed; the bound of the
// first run is kept on resume.
inline std::string toolLoopFailures(const std::function<WorkspaceStore&()>& open, const std::function<void()>& restart) {
    Ids ids;
    RR_TRY(setup(open(), ids));
    ToolCounts counts;
    const auto tools = loopTools(counts);
    {
        LoopMock mock("mock:claude");
        mock.failNext = ai::makeFailure(ai::FailureKind::ConsentRequired, "consent.required", "consent missing; nothing was sent");
        auto r = runDurableToolLoop(open(), ids.task, "unsent", mock, loopRequest(), tools, loopOptions());
        RR_CHECK(r.ok() && !r->result.ok && r->result.failure.code == "consent.required" && r->status == LoopStatus::InProgress);
        restart();
        auto r2 = runDurableToolLoop(open(), ids.task, "unsent", mock, loopRequest(), tools, loopOptions());
        RR_CHECK(r2.ok() && r2->result.ok && mock.calls == 4 && !r2->resentAfterUnknown);
    }
    {
        LoopMock mock("mock:claude");
        mock.failNext = ai::makeFailure(ai::FailureKind::ServerError, "http.500", "server error", 500);
        auto r = runDurableToolLoop(open(), ids.task, "sent-fail", mock, loopRequest(), tools, loopOptions());
        RR_CHECK(r.ok() && !r->result.ok && r->status == LoopStatus::FinishedFailed && mock.calls == 1);
        restart();
        auto r2 = runDurableToolLoop(open(), ids.task, "sent-fail", mock, loopRequest(), tools, loopOptions());
        RR_CHECK(r2.ok() && !r2->result.ok && r2->result.failure.code == "http.500" && mock.calls == 1);
        auto st = loopStatus(open(), ids.task, "sent-fail");
        RR_CHECK(st.ok() && st->status == LoopStatus::FinishedFailed && st->finishCode == "http.500");
    }
    {
        LoopMock mock("mock:claude");
        auto o = loopOptions();
        o.recordLimit = 2;  // started + dispatched: the answer is lost
        auto r = runDurableToolLoop(open(), ids.task, "abandon", mock, loopRequest(), tools, o);
        RR_CHECK(r.ok() && mock.calls == 1);
        restart();
        auto st = loopStatus(open(), ids.task, "abandon");
        RR_CHECK(st.ok() && st->status == LoopStatus::DecisionNeeded && st->unknownTurn == 1);
        auto openList = openLoops(open());
        RR_CHECK(openList.ok() && openList->size() == 1 && openList->front().loop == "abandon");
        RR_CHECK(resolveUnknownTurn(open(), ids.task, "abandon", Resolution::Abandon, Actor::user(), false).ok());
        auto r2 = runDurableToolLoop(open(), ids.task, "abandon", mock, loopRequest(), tools, loopOptions());
        RR_CHECK(r2.ok() && !r2->result.ok && r2->result.failure.code == "toolloop.abandoned" && mock.calls == 1);
        st = loopStatus(open(), ids.task, "abandon");
        RR_CHECK(st.ok() && st->status == LoopStatus::FinishedFailed);
    }
    {
        LoopMock mock("mock:claude");
        auto o = loopOptions();
        o.loop.maxIterations = 2;
        o.recordLimit = 6;  // started, d1, a1, tool started, tool result, d2: the second answer is lost
        auto r = runDurableToolLoop(open(), ids.task, "bound", mock, loopRequest(), tools, o);
        RR_CHECK(r.ok() && mock.calls == 2);
        restart();
        RR_CHECK(resolveUnknownTurn(open(), ids.task, "bound", Resolution::Retry, Actor::user(), true).ok());
        auto wide = loopOptions();
        wide.loop.maxIterations = 32;  // a resume cannot extend the bound of the loop
        auto r2 = runDurableToolLoop(open(), ids.task, "bound", mock, loopRequest(), tools, wide);
        RR_CHECK(r2.ok() && !r2->result.ok && r2->result.failure.code == "tool.loop_limit" && mock.calls == 3);
    }
    {
        LoopMock mock("mock:claude");
        auto bad = runDurableToolLoop(open(), ids.task, "Bad Id", mock, loopRequest(), tools, loopOptions());
        RR_CHECK(!bad.ok() && bad.error().code == "ws.toolloop.id" && mock.calls == 0);
        TaskId missing = processIdGenerator().next<IdKind::Task>().value();
        auto none = runDurableToolLoop(open(), missing, "x", mock, loopRequest(), tools, loopOptions());
        RR_CHECK(!none.ok() && none.error().code == "ws.toolloop.not_found" && mock.calls == 0);
    }
    return {};
}

// Edge cases (memory store hooks): a corrupt saved answer stops the resume with an integrity error and sends nothing;
// a read-only workspace runs and records nothing; the ledger attempt of each send is recorded with its answer.
inline std::string toolLoopEdges(MemoryWorkspaceStore& store) {
    Ids ids;
    RR_TRY(setup(store, ids));
    ToolCounts counts;
    const auto tools = loopTools(counts);
    LoopMock mock("mock:qwen-local");
    auto o = loopOptions();
    int ledgerCalls = 0;
    const ProviderAttemptId fakeAttempt = processIdGenerator().next<IdKind::ProviderAttempt>().value();
    o.ledgerAttempt = [&]() -> std::optional<ProviderAttemptId> {
        ++ledgerCalls;
        return fakeAttempt;
    };
    o.recordLimit = 3;  // started, d1, a1: turn 1 answered and saved
    auto first = runDurableToolLoop(store, ids.task, "edges", mock, loopRequest(), tools, o);
    RR_CHECK(first.ok() && mock.calls == 1 && ledgerCalls == 1);
    std::string answerHash;
    for (const auto& e : loopEvents(store, ids.task)) {
        if (e.kind != "toolloop.turn_answered") continue;
        const auto p = mg::Json::parse(e.payload).value();
        RR_CHECK(p["ledger_attempt"].asString() == fakeAttempt.str());
        answerHash = p["answer"].asString();
    }
    RR_CHECK(!answerHash.empty());
    // Read-only (e.g. a second instance): nothing is run, recorded or decided.
    const auto before = loopEvents(store, ids.task).size();
    store.setReadOnly(true);
    auto ro = runDurableToolLoop(store, ids.task, "edges", mock, loopRequest(), tools, loopOptions());
    RR_CHECK(!ro.ok() && ro.error().code == "ws.service.read_only" && mock.calls == 1);
    auto roResolve = resolveUnknownTurn(store, ids.task, "edges", Resolution::Abandon, Actor::user(), false);
    RR_CHECK(!roResolve.ok() && roResolve.error().code == "ws.service.read_only");
    store.setReadOnly(false);
    RR_CHECK(loopEvents(store, ids.task).size() == before);
    // A corrupt saved answer: the resume stops with an integrity error; nothing is sent.
    RR_CHECK(store.corruptBlobForTest(answerHash, "{\"schema\":\"tampered\"}"));
    auto bad = runDurableToolLoop(store, ids.task, "edges", mock, loopRequest(), tools, loopOptions());
    RR_CHECK(!bad.ok() && bad.error().code == "ws.toolloop.integrity" && mock.calls == 1 && counts.runs.empty());
    return {};
}

// ---------------- US4: one charge across the journal and ledger views ----------------

class CountingProvider : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:charge"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++calls;
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.stopReason = ai::StopReason::EndTurn;
        r.usage = {100, 50, 0, 0, true};
        r.model = "mock-model";
        return r;
    }
    int calls = 0;
};

inline ai::PriceTable prices() {
    ai::PriceTable p;
    ai::ModelPrice m;
    m.model = "mock-model";
    m.inputPerMTok = 3.0;
    m.outputPerMTok = 15.0;
    (void)p.set(m);
    return p;
}

inline std::string linkedCharge(const std::function<WorkspaceStore&()>& open, const std::function<void()>& restart) {
    Ids ids;
    RR_TRY(setup(open(), ids));
    ai::StructuredRequest req;
    req.model = "mock-model";
    req.system = "s";
    req.turns = {{"user", "eight bars", {}, {}}};
    req.maxTokens = 200;
    {
        WorkspaceStore& store = open();
        DirectBudgetPort port(store);
        RequestJournal journal(store);
        CountingProvider mock;
        PersistentBudgetProvider layer(mock, port, BudgetBinding{kLabel, "melody", "pp_00112233aabbccdd", "mock-model"}, prices());
        IntentInput in;
        in.task = ids.task;
        in.requestDigest = std::string(64, 'a');
        auto linked = recordLinkedIntent(journal, port, layer.reservationFor(req), in);
        RR_CHECK(linked.ok());
        RR_CHECK(linked->reservation.state == AttemptState::Reserved);
        RR_CHECK(layer.adoptReservation(linked->reservation.id).ok());
        RR_CHECK(journal.dispatch(linked->intent.attempt, [&](DispatchPermit p) -> mg::Status {
            if (auto c = p.consume(); !c.ok()) return c;
            auto r = layer.send(req);
            return r.ok ? mg::okStatus() : mg::Status::fail(r.failure.code, r.failure.message);
        }).ok());
        RR_CHECK(mock.calls == 1);
        RR_CHECK(layer.lastAttempt() && *layer.lastAttempt() == linked->reservation.id);  // adopted, not reserved again
        ProviderBudgetLedger ledger(store);
        auto rows = ledger.attempts(kLabel);
        RR_CHECK(rows.ok() && rows->size() == 1 && rows->front().state == AttemptState::Completed);
        auto j = journal.budgetUsage(ids.session);
        auto l = ledger.usage(kLabel);
        auto total = journal.accountedMicros(ids.session, kLabel);
        RR_CHECK(j.ok() && l.ok() && total.ok());
        RR_CHECK(l->knownCostMicros > 0 && j->countedMicros == l->knownCostMicros && total.value() == l->knownCostMicros);

        // Single use: the adopted reservation cannot be adopted again (it is settled); nothing is sent.
        RR_CHECK(layer.adoptReservation(linked->reservation.id).ok());
        auto again = layer.send(req);
        RR_CHECK(!again.ok && again.failure.code == "budget.adopt_state" && mock.calls == 1);
        // A reservation for another role or provider profile is refused before sending; it is released.
        auto other = layer.reservationFor(req);
        other.providerProfile = "pp_ffffffffffffffff";
        auto foreign = port.reserve(other);
        RR_CHECK(foreign.ok());
        RR_CHECK(layer.adoptReservation(foreign->id).ok());
        auto wrong = layer.send(req);
        RR_CHECK(!wrong.ok && wrong.failure.code == "budget.adopt_binding" && mock.calls == 1);
        // A refused journal intent releases its reservation at no charge.
        IntentInput bad;
        bad.task = ids.task;
        bad.requestDigest = "not-a-digest";
        const auto before = ledger.usage(kLabel).value().knownCostMicros;
        auto refused = recordLinkedIntent(journal, port, layer.reservationFor(req), bad);
        RR_CHECK(!refused.ok() && refused.error().code == "ws.journal.invalid");
        auto after = ledger.usage(kLabel);
        RR_CHECK(after.ok() && after->knownCostMicros == before && after->openAttempts == 0);
    }
    restart();
    {
        // After a crash between the journal dispatch mark and the adopted send, both recoveries keep ONE charge.
        WorkspaceStore& store = open();
        DirectBudgetPort port(store);
        RequestJournal journal(store);
        ProviderBudgetLedger ledger(store);
        CountingProvider mock;
        PersistentBudgetProvider layer(mock, port, BudgetBinding{kLabel, "melody", "pp_00112233aabbccdd", "mock-model"}, prices());
        IntentInput in;
        in.task = ids.task;
        in.requestDigest = std::string(64, 'b');
        auto linked = recordLinkedIntent(journal, port, layer.reservationFor(req), in);
        RR_CHECK(linked.ok());
        RR_CHECK(journal.beginDispatch(linked->intent.attempt).ok());  // the process dies here
        const auto open1 = journal.accountedMicros(ids.session, kLabel);
        RR_CHECK(open1.ok());
        RR_CHECK(ledger.recoverInterrupted().ok() && journal.recover().ok());
        auto j = journal.budgetUsage(ids.session);
        auto l = ledger.usage(kLabel);
        auto total = journal.accountedMicros(ids.session, kLabel);
        RR_CHECK(j.ok() && l.ok() && total.ok());
        RR_CHECK(j->countedMicros == l->knownCostMicros && total.value() == l->knownCostMicros && total.value() == open1.value());
        RR_CHECK(mock.calls == 0);
    }
    return {};
}

// A provider that fails with scripted failures first, then answers.
class FlakyProvider : public CountingProvider {
public:
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        if (!failures.empty()) {
            ++calls;
            auto f = failures.front();
            failures.erase(failures.begin());
            auto r = ai::failedResponse(*this, f);
            r.usage = {100, 0, 0, 0, true};
            return r;
        }
        return CountingProvider::send(req);
    }
    std::vector<ai::ProviderFailure> failures;
};

// US4 with the MG-372 caller loop: every attempt of a retry chain is a linked ledger reservation adopted by the
// workspace-budget layer, so each attempt is charged once and the layer never reserves on its own.
inline std::string retryChainLinked(const std::function<WorkspaceStore&()>& open) {
    Ids ids;
    RR_TRY(setup(open(), ids));
    WorkspaceStore& store = open();
    DirectBudgetPort port(store);
    RequestJournal journal(store);
    RetryPolicy policy(journal);
    ProviderBudgetLedger ledger(store);
    ai::StructuredRequest req;
    req.model = "mock-model";
    req.system = "s";
    req.turns = {{"user", "eight bars", {}, {}}};
    req.maxTokens = 200;
    FlakyProvider mock;
    mock.failures = {ai::makeFailure(ai::FailureKind::PolicyRefused, "net.dns_failed", "host name not found")};  // proven unsent: the only automatic retry
    PersistentBudgetProvider layer(mock, port, BudgetBinding{kLabel, "melody", "pp_00112233aabbccdd", "mock-model"}, prices());
    RetryRunOptions o;
    o.ledger = RetryRunOptions::LedgerLink{&port, layer.reservationFor(req), [&](const ProviderAttemptId& id) { return layer.adoptReservation(id); }};
    IntentInput first;
    first.task = ids.task;
    first.requestDigest = std::string(64, 'c');
    // A linked run keeps no journal reservation of its own.
    IntentInput own = first;
    own.reserveMicros = 10;
    auto refused = runWithRetryPolicy(policy, layer, req, own, o);
    RR_CHECK(!refused.ok() && refused.error().code == "ws.journal.invalid" && mock.calls == 0);
    auto run = runWithRetryPolicy(policy, layer, req, first, o);
    RR_CHECK(run.ok() && run->succeeded && run->requestsSent == 2 && mock.calls == 2 && run->attempts.size() == 2);
    auto rows = ledger.attempts(kLabel);
    RR_CHECK(rows.ok() && rows->size() == 2);  // one ledger row per attempt: never a second reservation by the layer
    {
        auto rd = std::move(store.read()).take();
        for (const auto& a : run->attempts) {
            auto e = rd->journalEntry(a).value();
            auto at = rd->attempt(a).value();
            RR_CHECK(e && e->providerAttempt && at && at->reservedBudgetMicros == 0);
        }
    }
    auto j = journal.budgetUsage(ids.session);
    auto l = ledger.usage(kLabel);
    auto total = journal.accountedMicros(ids.session, kLabel);
    RR_CHECK(j.ok() && l.ok() && total.ok());
    RR_CHECK(l->knownCostMicros > 0 && j->countedMicros == l->knownCostMicros && total.value() == l->knownCostMicros);

    // A permanent failure: no retry; the successor's reservation is released at no charge.
    FlakyProvider denied;
    denied.failures = {ai::makeFailure(ai::FailureKind::Authentication, "http.401", "bad key", 401)};
    PersistentBudgetProvider layer2(denied, port, BudgetBinding{kLabel, "melody", "pp_00112233aabbccdd", "mock-model"}, prices());
    o.ledger->adopt = [&](const ProviderAttemptId& id) { return layer2.adoptReservation(id); };
    first.requestDigest = std::string(64, 'd');
    auto run2 = runWithRetryPolicy(policy, layer2, req, first, o);
    RR_CHECK(run2.ok() && !run2->succeeded && denied.calls == 1 && run2->attempts.size() == 1);
    auto l2 = ledger.usage(kLabel);
    auto total2 = journal.accountedMicros(ids.session, kLabel);
    auto j2 = journal.budgetUsage(ids.session);
    RR_CHECK(l2.ok() && total2.ok() && j2.ok() && l2->openAttempts == 0);
    RR_CHECK(total2.value() == l2->knownCostMicros && j2->countedMicros == l2->knownCostMicros);
    return {};
}

// ---------------- US3: budget renewal ----------------

inline std::string budgetRenewal(const std::function<WorkspaceStore&()>& open) {
    Ids ids;
    RR_TRY(setup(open(), ids));
    WorkspaceStore& store = open();
    ProviderBudgetLedger ledger(store);
    BudgetLimitValues small;
    small.maxRequests = 1;
    RR_CHECK(ledger.openSession("period-1", small).ok());
    ReservationRequest r;
    r.sessionLabel = "period-1";
    r.role = "melody";
    r.providerProfile = "pp_00112233aabbccdd";
    r.model = "m";
    r.inputTokens = 10;
    r.outputTokens = 10;
    r.costMicros = 5;
    auto first = ledger.reserve(r);
    RR_CHECK(first.ok());
    auto refused = ledger.reserve(r);
    RR_CHECK(!refused.ok() && refused.error().code == "ws.budget.exceeded");  // no automatic renewal
    BudgetLimitValues next;
    next.maxRequests = 5;
    auto agent = ledger.renewSession("period-1", "period-2", next, Actor::agent("melody"));
    RR_CHECK(!agent.ok() && agent.error().code == "ws.budget.not_permitted");
    auto missing = ledger.renewSession("no-such", "period-x", next, Actor::user());
    RR_CHECK(!missing.ok() && missing.error().code == "ws.budget.no_session");
    auto exists = ledger.renewSession("period-1", kLabel, next, Actor::user());
    RR_CHECK(!exists.ok() && exists.error().code == "ws.budget.exists");
    auto renewed = ledger.renewSession("period-1", "period-2", next, Actor::user());
    RR_CHECK(renewed.ok() && renewed->sessionLabel == "period-2" && renewed->limits.maxRequests == 5);
    // Old spending stays in the old period; the new period starts empty.
    auto oldUsage = ledger.usage("period-1");
    auto newUsage = ledger.usage("period-2");
    RR_CHECK(oldUsage.ok() && oldUsage->requests == 1 && newUsage.ok() && newUsage->requests == 0);
    r.sessionLabel = "period-2";
    RR_CHECK(ledger.reserve(r).ok());
    // Role budgets of the old period are copied with their limits.
    BudgetLimitValues role;
    role.maxRequests = 3;
    RR_CHECK(ledger.setRoleBudget(kLabel, "bass", role).ok());
    auto copied = ledger.renewSession(kLabel, "song-resume-2", next, Actor::user());
    RR_CHECK(copied.ok());
    auto roles = ledger.roleBudgets("song-resume-2");
    RR_CHECK(roles.ok() && roles->size() == 2);
    bool bass = false;
    for (const auto& b : roles.value())
        if (b.role == "bass") bass = b.limits.maxRequests == 3;
    RR_CHECK(bass);
    // The renewal is recorded with the person and both labels.
    auto rd = std::move(store.read()).take();
    auto evs = rd->eventsFor(renewed->id.str());
    RR_CHECK(evs.ok() && evs->size() == 1 && evs->front().kind == "budget.renewed");
    const auto p = mg::Json::parse(evs->front().payload).value();
    RR_CHECK(p["from"].asString() == "period-1" && p["to"].asString() == "period-2" && p["actor"].asString() == "user");
    return {};
}

#undef RR_TRY
#undef RR_CHECK

}  // namespace resume_routing
