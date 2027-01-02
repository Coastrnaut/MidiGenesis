// MG-611 follow-up (2026-12-02) Qt-free check: resumable role tool loops. A composer run's role tool loop is recorded
// under a stable id per (run, role, attempt); running the same run again (the person's Resume) replays the saved turns
// instead of sending them, recomputes the propose tool's in-memory staging (each proposal staged once), continues at
// the next turn, refuses a turn whose earlier send has an unknown outcome until a person decided it, and counts earlier
// sends against the budget so a spent budget refuses before sending. Memory store; scripted mock providers only - no
// real or paid provider request.
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

const char* kPlan = "MGL 1\nCOMPOSITION \"Resume check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";
constexpr const char* kRole = "music_theorist";

mgl::Project project() {
    mgl::Project p;
    p.plan = *mgl::parseText(kPlan).document;
    p.score = *mgl::compile(p.plan).composition;
    return p;
}
Json parse(const std::string& s) { return Json::parse(s).value(); }
ai::StructuredResponse toolUse(std::vector<ai::ToolCall> calls) {
    ai::StructuredResponse r;
    r.ok = true;
    r.toolCalls = std::move(calls);
    r.stopReason = ai::StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage = {10, 5, 0, 0, true};
    return r;
}
ai::StructuredResponse endTurn(const std::string& text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {20, 7, 0, 0, true};
    return r;
}
Json proposeInput() {
    Json j = Json::object();
    j["kind"] = Json("transaction");
    j["change"] = Json(R"({"ops":[{"op":"adjust_track","track":"BASS","program":40}]})");
    j["reason"] = Json("theorist bass colour");
    return j;
}
ai::StructuredResponse turn(int n) {  // the four turns of the theorist's loop
    switch (n) {
        case 1: return toolUse({{"c1", "song_harmony", parse(R"({"from_bar":1,"to_bar":2})")}});
        case 2: return toolUse({{"c2", "song_propose_change", proposeInput()}});
        case 3: return toolUse({{"c3", "song_harmony", parse(R"({"from_bar":1,"to_bar":1})")}});
        default: return endTurn("{}");
    }
}
std::vector<ai::StructuredResponse> turns(int from, int to) {
    std::vector<ai::StructuredResponse> v;
    for (int i = from; i <= to; ++i) v.push_back(turn(i));
    return v;
}

// Cancels the session (the person, or a closing studio) after `after` sends: the next turn is refused unsent.
class InterruptingProvider : public ai::ScriptedModelProvider {
public:
    InterruptingProvider(std::shared_ptr<std::atomic<bool>> flag, int after, std::vector<ai::StructuredResponse> script)
        : ScriptedModelProvider("qwen-mock", ai::localCompatibleCapabilities(false), std::move(script)), flag_(std::move(flag)), after_(after) {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        auto r = ScriptedModelProvider::send(req);
        if (calls() >= after_) flag_->store(true);
        return r;
    }

private:
    std::shared_ptr<std::atomic<bool>> flag_;
    int after_;
};

struct Fixture {
    ws::MemoryWorkspaceStore store;
    ws::TaskId task;
    std::vector<ws::DurableLoopRun> runs;  // observed durable runs (latest last)

    bool setup() {
        auto svc = ws::WorkspaceService::create(store, "role loop resume");
        if (!svc.ok()) return false;
        auto head = svc.value().snapshot("main");
        if (!head.ok()) return false;
        ws::IdGenerator& g = ws::processIdGenerator();
        auto tx = std::move(store.write()).take();
        const ws::UtcTime t = ws::utcNow();
        ws::WorkspaceSessionRecord s{g.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                     ws::SessionStatus::Active, t, t};
        ws::TaskRecord tr;
        tr.id = g.next<ws::IdKind::Task>().value();
        tr.session = s.id;
        tr.role = kRole;
        tr.baseRevision = head->revision.id;
        tr.providerProfile = "pp_00112233aabbccdd";
        tr.createdAt = tr.updatedAt = t;
        if (!tx->insertSession(s).ok() || !tx->insertTask(tr).ok() || !tx->commit().ok()) return false;
        task = tr.id;
        return true;
    }

    DurableRoleLoopConfig records(const std::string& run) {
        DurableRoleLoopConfig c;
        c.openStore = [this] { return Result<std::shared_ptr<ws::WorkspaceStore>>(std::shared_ptr<ws::WorkspaceStore>(&store, [](ws::WorkspaceStore*) {})); };
        const ws::TaskId id = task;
        c.taskFor = [id](ws::WorkspaceStore&, std::string_view role) -> std::optional<ws::TaskId> {
            return role == kRole ? std::optional<ws::TaskId>(id) : std::nullopt;
        };
        c.runId = run;
        c.observe = [this](std::string_view, const std::string&, const ws::DurableLoopRun& r) { runs.push_back(r); };
        return c;
    }

    // A fresh policy (new process after a reopen) whose runner records on the task under run `run`.
    std::shared_ptr<RoleToolPolicy> policy(const std::string& run, std::optional<int> recordLimit = std::nullopt, int turns = kDefaultRoleToolTurns) {
        auto c = records(run);
        c.recordLimit = recordLimit;
        return policy(std::move(c), turns);
    }
    std::shared_ptr<RoleToolPolicy> policy(DurableRoleLoopConfig c, int turns = kDefaultRoleToolTurns) {
        auto p = std::make_shared<RoleToolPolicy>();
        p->maxTurnsPerRole = turns;
        p->cancelled = std::make_shared<std::atomic<bool>>(false);
        p->runner = durableRoleLoopRunner(std::move(c));
        p->loopLabel = "durably (check)";
        return p;
    }

    ws::LoopInfo loop(const std::string& run) {
        auto i = ws::loopStatus(store, task, roleLoopId(run, kRole, 1));
        return i.ok() ? i.value() : ws::LoopInfo{};
    }
};

struct RunOutcome {
    int staged = 0;  // theorist tool proposals awaiting approval
    int providerCalls = 0;
    int replayed = 0;
    std::size_t toolProposals = 0;
};
RunOutcome runSession(ai::ModelProvider& provider, std::shared_ptr<RoleToolPolicy> policy, int sessionCalls = 8) {
    auto st = CompositionState::create(project());
    SessionConfig cfg;
    cfg.roles = {kRole};
    cfg.provider = &provider;
    cfg.tools = policy;
    cfg.budget.providerCallsPerSession = sessionCalls;
    Coordinator coord(*st.state, cfg);
    coord.run();
    RunOutcome o;
    for (const auto& p : coord.proposals())
        o.staged += (p.role == kRole && p.summary.find("theorist bass colour") != std::string::npos &&
                     (p.status == ProposalStatus::Staged || p.status == ProposalStatus::Restaged))
                        ? 1
                        : 0;
    o.providerCalls = coord.usage().providerCalls;
    o.replayed = coord.usage().replayedTurns;
    o.toolProposals = coord.usage().toolProposals;
    return o;
}
// MG-4765: a run that goes on after an interruption, as the studio's Resume starts it.
SessionConfig resumed(ai::ModelProvider& provider, std::shared_ptr<RoleToolPolicy> policy) {
    SessionConfig cfg;
    cfg.roles = {kRole};
    cfg.provider = &provider;
    cfg.tools = std::move(policy);
    cfg.budget.providerCallsPerSession = 8;
    cfg.resumed = true;
    return cfg;
}
ai::StructuredResponse failed(ai::FailureKind kind, const char* code, int http) {
    ai::StructuredResponse r;
    r.failure = ai::makeFailure(kind, code, "no answer (test)", http);
    return r;
}
std::size_t eventCount(Fixture& f) { return std::move(f.store.read()).take()->eventsFor(f.task.str()).value().size(); }
const ProposalAuthor* toolAuthor(const Coordinator& c) {
    for (const auto& p : c.proposals())
        if (p.summary.find("theorist bass colour") != std::string::npos) return &p.author;
    return nullptr;
}

// MG-4708: a provider that breaks the store's next write while it answers, so the answer's record is what fails.
enum class Break { FailCommit, ReportFailedButStored, ReadOnly, StoredThenReadsFail };
class StoreBreakingProvider : public ai::ScriptedModelProvider {
public:
    StoreBreakingProvider(ws::MemoryWorkspaceStore& store, Break how, std::vector<ai::StructuredResponse> script)
        : ScriptedModelProvider("qwen-mock", ai::localCompatibleCapabilities(false), std::move(script)), store_(store), how_(how) {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        auto r = ScriptedModelProvider::send(req);
        if (how_ == Break::FailCommit) store_.failNextCommitForTest();
        else if (how_ == Break::ReportFailedButStored) store_.reportNextCommitFailedForTest();
        else if (how_ == Break::StoredThenReadsFail) {
            store_.reportNextCommitFailedForTest();
            store_.failSubjectReadsForTest();
        } else store_.setReadOnly(true);
        return r;
    }

private:
    ws::MemoryWorkspaceStore& store_;
    Break how_;
};
int answeredRecords(ws::MemoryWorkspaceStore& store, const ws::TaskId& task) {
    auto rd = store.read();
    if (!rd.ok()) return -1;
    auto evs = rd.value()->eventsFor(task.str());
    if (!evs.ok()) return -1;
    int n = 0;
    for (const auto& e : evs.value()) n += e.kind == "toolloop.turn_answered" ? 1 : 0;
    return n;
}
ai::StructuredRequest oneTurnRequest() {
    ai::StructuredRequest r;
    r.system = "You are the theorist role.";
    r.turns = {{"user", "Say done.", {}, {}}};
    r.maxTokens = 256;
    return r;
}
}  // namespace

MG_TEST_MAIN(role_loop_resume_check) {
    // ---- ids ----
    check(roleLoopId("c123", "music_theorist", 1) == "c123-music_theorist-1", "stable loop id");
    check(roleLoopId("c123", "music_theorist", 1, 1, false) == "c123_music_theorist-1", "a request without tools has a name of its own");
    check(roleLoopId("c123", "Music Theorist", 2, 3) == "c123-music_theorist-2-g3", "id sanitised, attempt and generation");
    check(roleLoopId("c1234567890abcde", std::string(80, 'r'), 12, 4).size() <= ws::kMaxLoopIdBytes, "id bounded");
    check(validRoleLoopRunId("c123") && !validRoleLoopRunId("") && !validRoleLoopRunId("C-1") && !validRoleLoopRunId(std::string(17, 'a')),
          "run id charset and length");

    // ---- interrupt after turn 2, reopen, resume: continues at turn 3 ----
    {
        Fixture f;
        check(f.setup(), "fixture");
        auto p1 = f.policy("ca");
        InterruptingProvider first(p1->cancelled, 2, turns(1, 4));
        runSession(first, p1);
        check(first.calls() == 2, "first run sent two turns before the interruption");
        const auto mid = f.loop("ca");
        check(mid.status == ws::LoopStatus::InProgress && mid.turnsAnswered == 2 && mid.deliveredSends == 2, "loop recorded as in progress after 2 turns");
        auto open = openRunLoops(f.store, "ca");
        check(open.ok() && open.value().size() == 1, "the run has one open loop");

        // Reopen: a new policy and coordinator over the same store and run id; nothing sent until this explicit run.
        ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), turns(3, 4));
        const auto out = runSession(second, f.policy("ca"));
        check(second.calls() == 2, "resume sent only the remaining turns 3 and 4");
        check(first.calls() + second.calls() == 4, "total sends = N + remaining");
        check(!f.runs.empty() && f.runs.back().replayedTurns == 2 && f.runs.back().providerCalls == 2 && f.runs.back().priorSends == 2,
              "turns 1..2 replayed, 2 sent");
        check(f.runs.back().recomputedToolResults == 1 && f.runs.back().recomputeMismatches == 0, "propose recomputed once, same result");
        check(out.staged == 1, "the resumed run stages the tool proposal exactly once");
        check(out.replayed == 2 && out.providerCalls == 4 && out.toolProposals == 1,
              "resumed activity includes replayed turns and one staged proposal");
        check(out.providerCalls == 4, "replayed turns count against the session budget");
        const auto done = f.loop("ca");
        check(done.status == ws::LoopStatus::FinishedOk && done.deliveredSends == 4 && done.turnsAnswered == 4, "loop finished with 4 sends");
        check(openRunLoops(f.store, "ca").value().empty(), "no open loop after the resume");

        // Running the finished run again replays everything: nothing sent, the proposal staged once.
        ai::ScriptedModelProvider third("qwen-mock", ai::localCompatibleCapabilities(false), {});
        const auto again = runSession(third, f.policy("ca"));
        check(third.calls() == 0 && again.staged == 1, "a finished loop replays without any send");
        check(again.replayed == 4 && again.providerCalls == 4 && again.toolProposals == 1,
              "replaying all turns counts one proposal without a new send");

        // A new run id is a new run: it sends again (no accidental replay across runs).
        ai::ScriptedModelProvider fresh("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        runSession(fresh, f.policy("cb"));
        check(fresh.calls() == 4, "another run id starts fresh");
    }

    // ---- MG-4708: the paid answer of a turn whose record fails is kept, never sent again ----
    {
        {  // the first write fails, the second works: the answer is used and nothing more is sent
            Fixture f;
            check(f.setup(), "fixture (4708 retry)");
            StoreBreakingProvider p(f.store, Break::FailCommit, {endTurn("done")});
            auto run = ws::runDurableToolLoop(f.store, f.task, "mg4708-a", p, oneTurnRequest(), {});
            check(run.ok() && run->result.ok && run->result.text == "done", "4708: the answer is used after the second write");
            check(p.calls() == 1 && run->providerCalls == 1, "4708: 0 further requests for that turn");
            check(answeredRecords(f.store, f.task) == 1 && run->status == ws::LoopStatus::FinishedOk, "4708: one answered record");
            check(!run->result.unrecordedAnswer, "4708: nothing left unrecorded");
        }
        std::size_t readBackCommits = 0;
        {  // the first write is stored though it reports a failure: read back, never a second answered record
            Fixture f;
            check(f.setup(), "fixture (4708 read back)");
            StoreBreakingProvider p(f.store, Break::ReportFailedButStored, {endTurn("done")});
            auto run = ws::runDurableToolLoop(f.store, f.task, "mg4708-b", p, oneTurnRequest(), {});
            check(run.ok() && run->result.ok && p.calls() == 1, "4708: read back, the answer is used");
            check(answeredRecords(f.store, f.task) == 1, "4708: the turn never has two answered records");
            readBackCommits = f.store.publishedCommitsForTest();
        }
        {  // judge 2026-12-26: stored, reported failed, and the read-back fails: nothing is written again (one commit fewer
           // would be impossible, one more is the second answered record), the code is toolloop.record
            Fixture f;
            check(f.setup(), "fixture (4708 read fails)");
            StoreBreakingProvider p(f.store, Break::StoredThenReadsFail, {endTurn("done"), endTurn("again")});
            auto run = ws::runDurableToolLoop(f.store, f.task, "mg4708-b", p, oneTurnRequest(), {});
            check(run.ok() && !run->result.ok && run->result.failure.code == "toolloop.record", "4708: a failed read-back ends on toolloop.record");
            check(p.calls() == 1 && f.store.publishedCommitsForTest() <= readBackCommits, "4708: nothing is written again when the read fails");
        }
        {  // both writes fail: toolloop.record (MG-4749 ends the run), the answer and its tokens kept in memory
            Fixture f;
            check(f.setup(), "fixture (4708 lost)");
            StoreBreakingProvider p(f.store, Break::ReadOnly, {endTurn("done"), endTurn("again")});
            auto run = ws::runDurableToolLoop(f.store, f.task, "mg4708-c", p, oneTurnRequest(), {});
            f.store.setReadOnly(false);
            check(run.ok() && !run->result.ok && run->result.failure.code == "toolloop.record", "4708: the code stays toolloop.record");
            check(run->result.unrecordedAnswer && run->result.unrecordedAnswer->text == "done", "4708: the paid answer is kept in memory");
            check(run->result.usage.outputTokens == 7, "4708: its tokens are counted");
            check(p.calls() == 1 && answeredRecords(f.store, f.task) == 0, "4708: nothing more sent, nothing stored");
        }
        for (const Break how : {Break::FailCommit, Break::ReportFailedButStored, Break::ReadOnly}) {  // the second write books nothing: one request is paid once
            Fixture f;
            check(f.setup(), "fixture (4708 booked once)");
            StoreBreakingProvider p(f.store, how, {endTurn("done"), endTurn("again")});
            ai::PriceTable prices;
            check(prices.set({"qwen-mock", 1000.0, 1000.0, std::nullopt, std::nullopt}).ok(), "4708: a price");
            ai::BudgetedProvider paid(p, {}, prices);
            paid.setDefaultModel("qwen-mock");
            auto count = std::make_shared<ai::SpendCount>();
            paid.shareCount(count);
            auto run = ws::runDurableToolLoop(f.store, f.task, "mg4708-d", paid, oneTurnRequest(), {});
            f.store.setReadOnly(false);
            const ai::BudgetTotals booked = count->booked().totals();
            check(run.ok() && p.calls() == 1 && paid.ledger().attempts().size() == 1, "4708: one request, one booked attempt");
            check(booked.requestsSent == 1 && booked.inputTokens == 20 && booked.outputTokens == 7 && run->result.usage.outputTokens == 7, "4708: its tokens are booked once");
            check(std::abs(booked.knownCost - 0.027) < 1e-9, "4708: its cost is booked once");
        }
        {  // the studio's runner keeps the paid answer in its result
            Fixture f;
            check(f.setup(), "fixture (4708 runner)");
            StoreBreakingProvider p(f.store, Break::ReadOnly, {endTurn("done"), endTurn("again")});
            orch::DurableRoleLoopConfig c;
            c.openStore = [&f]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
                return std::shared_ptr<ws::WorkspaceStore>(&f.store, [](ws::WorkspaceStore*) {});
            };
            const ws::TaskId task = f.task;
            c.taskFor = [task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return task; };
            c.runId = "r4708";
            const auto runner = orch::durableRoleLoopRunner(std::move(c));
            ai::ToolLoopOptions opts;
            opts.maxIterations = 1;
            const ai::ToolLoopResult r = runner("bass_specialist", p, oneTurnRequest(), {}, opts);
            f.store.setReadOnly(false);
            check(!r.ok && r.failure.code == "toolloop.record", "4708: the runner ends on toolloop.record");
            check(r.unrecordedAnswer && r.unrecordedAnswer->text == "done", "4708: the runner's result holds the paid answer");
            check(p.calls() == 1, "4708: nothing is sent again");
        }
    }

    // ---- MG-5292: the words of an answer that the song can't record are handed on, once ----
    {
        {  // 5292 text: as they came, the tool calls after them in their order, the private reasoning never
            ai::StructuredResponse r = endTurn(" two  spaces\n\xC3\xA9 ");
            check(ai::answerForThePerson(r) == " two  spaces\n\xC3\xA9 ", "5292: the words are unchanged byte by byte");
            Json bars = Json::object();
            bars["bars"] = 4;
            r.toolCalls = {ai::ToolCall{"a", "song_summary", Json::object()}, ai::ToolCall{"b", "propose_change", bars}};
            Json thought = Json::object();
            thought["thinking"] = "private reasoning";
            r.contentBlocks = {thought};
            check(ai::answerForThePerson(r) == " two  spaces\n\xC3\xA9 \n\nsong_summary\n{}\n\npropose_change\n" + bars.dump(), "5292: both calls in their order, no reasoning");
            r.text.clear();
            r.refusedText = "half an ans";
            r.toolCalls.clear();
            check(ai::answerForThePerson(r) == "half an ans", "5292: a refused or cut-off answer gives its words");
            r.refusedText.clear();
            check(ai::answerForThePerson(r).empty(), "5292: an answer without words gives an empty text");
        }
        const auto words = [](bool call) {
            ai::StructuredResponse r = call ? toolUse({ai::ToolCall{"a", "song_summary", Json::object()}}) : endTurn("the paid words");
            r.text = "the paid words";
            return r;
        };
        ai::StructuredResponse cut;  // the stream ended early
        cut.failure = ai::makeFailure(ai::FailureKind::MalformedResponse, "stream.incomplete", "cut off (test)");
        cut.refusedText = "the paid";
        ai::StructuredResponse none;
        none.failure = ai::makeFailure(ai::FailureKind::ServerError, "http.500", "no answer (test)", 500);
        struct Case {
            const char* what;
            ai::StructuredResponse answer;
            bool tools;
            std::string text;
        };
        for (const Case& k : {Case{"with tools", words(true), true, "the paid words\n\nsong_summary\n{}"}, Case{"without tools", words(false), false, "the paid words"},
                              Case{"cut off", cut, true, "the paid"}, Case{"no words", none, true, ""}}) {  // 5292 handed on
            Fixture f;
            check(f.setup(), "fixture (5292)");
            StoreBreakingProvider p(f.store, Break::ReadOnly, {k.answer, endTurn("again")});
            std::vector<orch::UnrecordedAnswer> told;
            orch::DurableRoleLoopConfig c;
            c.openStore = [&f]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
                return std::shared_ptr<ws::WorkspaceStore>(&f.store, [](ws::WorkspaceStore*) {});
            };
            c.taskFor = [task = f.task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return task; };
            c.runId = "r5292";
            c.onNotRecorded = [&told](const orch::UnrecordedAnswer& a) { told.push_back(a); };
            const auto runner = orch::durableRoleLoopRunner(std::move(c));
            if (k.tools) {
                ai::ClientTool t;
                t.definition.name = "song_summary";
                t.definition.description = "The song in short.";
                t.definition.inputSchema = Json::object();
                t.definition.inputSchema["type"] = "object";
                t.definition.strict = false;
                t.handler = [](const Json&) { return ai::ToolOutcome{}; };
                ai::ToolLoopOptions opts;
                opts.maxIterations = 3;
                const ai::ToolLoopResult r = runner("bass_specialist", p, oneTurnRequest(), {t}, opts);
                check(!r.ok && r.failure.code == "toolloop.record", k.what);
                check(r.usage.outputTokens == (k.answer.ok ? k.answer.usage.outputTokens : 0), "5292: the tokens are counted as before");
            } else {
                const ai::StructuredResponse r = orch::sendRecorded(runner, "bass_specialist", p, oneTurnRequest(), {});
                check(r.ok && r.text == "the paid words", "5292: the run uses the answer of a request without tools all the same");
            }
            f.store.setReadOnly(false);
            check(p.calls() == 1, "5292: nothing more is sent");
            check(told.size() == 1, k.what);
            if (told.size() != 1) continue;
            check(told[0].role == "bass_specialist" && told[0].reply, "5292: whose answer it is");
            check(told[0].text == k.text, k.what);
            check(told[0].used == !k.tools, "5292: whether the run uses it");
        }
    }

    // ---- MG-5293 "5293 unused": the words of an answer that the role could not use travel with its outcome, and into no record ----
    {
        const std::string marker = "words5293";
        const auto broke = [&](ai::FailureKind kind, const char* code, std::string text) {
            ai::StructuredResponse r = failed(kind, code, 0);
            r.refusedText = std::move(text);
            return r;
        };
        const auto stopped = [&](ai::StopReason stop, const char* raw) {
            ai::StructuredResponse r = endTurn(marker);
            r.stopReason = stop;
            r.stopReasonRaw = raw;
            return r;
        };
        auto denied = broke(ai::FailureKind::MalformedResponse, "response.injection", marker);
        denied.isolationDenied = true;
        auto cutDenied = broke(ai::FailureKind::MalformedResponse, "response.malformed_json", marker);  // no whole JSON because it was cut off
        cutDenied.isolationDenied = true;
        auto rawReply = broke(ai::FailureKind::MalformedResponse, "response.malformed", marker);
        rawReply.refusedRaw = true;
        auto rawPart = broke(ai::FailureKind::MalformedResponse, "stream.incomplete", marker);
        rawPart.refusedRaw = true;
        auto other = broke(ai::FailureKind::MalformedResponse, "connect.served_model_mismatch", marker);
        other.failure.httpStatus = 200;
        const std::string call = marker + "\n\nsong_harmony\n{\"from";
        struct Case {
            const char* what;
            ai::StructuredResponse answer;
            std::string text;
            bool held = false, refused = false, raw = false, brokeOff = false;
        };
        const std::vector<Case> cases = {
            {"cut off", stopped(ai::StopReason::MaxTokens, "max_tokens"), marker, true},
            {"cut off inside a tool call", broke(ai::FailureKind::LimitExceeded, "tool.arguments_truncated", call), call},
            {"declined", broke(ai::FailureKind::Refusal, "provider.refusal", marker), marker},
            {"declined, as the model's own stop", stopped(ai::StopReason::Refusal, "refusal"), marker, true},
            {"broken off", broke(ai::FailureKind::Network, "transport.closed", marker), marker},
            {"cancelled while it came", broke(ai::FailureKind::Cancelled, "provider.cancelled_in_flight", marker), marker},
            {"another model", other, marker},
            {"denied by a check", denied, marker, false, true},
            {"denied because it was cut off", cutDenied, marker},
            {"not readable", rawReply, marker, false, false, true},
            {"not readable, and broken off", rawPart, marker, false, false, true, true},
            {"not the JSON that the role asked for", endTurn(marker), marker, true},
            {"no words", failed(ai::FailureKind::ServerError, "http.500", 500), ""},
            {"refused before the send", failed(ai::FailureKind::PolicyRefused, "consent.required", 0), ""},
        };
        const auto outcomeOf = [&](const Coordinator& c) {
            RoleOutcome last;
            for (const auto& o : c.roleOutcomes()) {
                check(roleOutcomeToJson(o).dump().find(marker) == std::string::npos, "5293: the outcome's record has no words");
                if (o.role == kRole) last = o;
            }
            for (const auto& l : c.log().entries()) check(l.message.find(marker) == std::string::npos, "5293: the log has no words");
            return last;
        };
        const auto roleRun = [&](Fixture& f, const std::string& run, ai::ModelProvider& p, bool tools, bool again) {
            auto records = f.records(run);
            records.resumed = again;
            SessionConfig cfg;
            cfg.roles = {kRole};
            cfg.provider = &p;
            cfg.budget.providerCallsPerSession = 8;
            cfg.resumed = again;
            if (tools) cfg.tools = f.policy(std::move(records));
            else cfg.recorder = durableRoleLoopRunner(std::move(records));
            auto st = CompositionState::create(project());
            Coordinator coord(*st.state, cfg);
            coord.run();
            return outcomeOf(coord);
        };
        for (const auto& k : cases)
            for (const bool tools : {true, false}) {
                Fixture f;
                check(f.setup(), "fixture (5293)");
                std::vector<ai::StructuredResponse> script;
                if (tools) script.push_back(turn(1));  // an earlier round, whose answer was used
                script.push_back(k.answer);
                ai::ScriptedModelProvider p("qwen-mock", ai::localCompatibleCapabilities(false), script);
                const RoleOutcome o = roleRun(f, "u5293", p, tools, false);
                const auto& u = o.unusedAnswer;
                const bool same = o.fallback && u.text == k.text && u.held == k.held && u.refusedByCheck == k.refused && u.raw == k.raw && u.brokeOff == k.brokeOff;
                if (!same) std::printf("5293 unused, %s, tools %d: '%s' held %d refused %d raw %d broke off %d\n", k.what, int(tools), u.text.c_str(), int(u.held), int(u.refusedByCheck), int(u.raw), int(u.brokeOff));
                check(same, k.what);
                RoleOutcome before = o;  // the record is the one of an outcome that knows no such words, with the same fields as before
                before.unusedAnswer = {};
                const Json record = roleOutcomeToJson(o);
                check(record.dump() == roleOutcomeToJson(before).dump(), "5293: the outcome's record doesn't depend on the words");
                std::string keys;
                for (const auto& [key, value] : record.asObject())
                    if (key != "tools_withheld") keys += key + " ";
                check(keys == "calls fallback fallback_reason fallback_reason_code role source stage stop_reason_raw tool_loop truncated truncated_responses ",
                      "5293: the outcome's record has no new field");
            }
        for (const bool tools : {true, false}) {  // the same answer, now from the record of the run
            Fixture f;
            check(f.setup(), "fixture (5293 record)");
            ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), {stopped(ai::StopReason::MaxTokens, "max_tokens")});
            (void)roleRun(f, "w5293", first, tools, false);
            ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), {endTurn("{}")});
            const RoleOutcome o = roleRun(f, "w5293", second, tools, true);
            check(second.calls() == 0 && o.unusedAnswer.text == marker && o.unusedAnswer.held, "5293: from the record, and nothing is sent");
        }
        {  // a resumed run whose answer breaks off: the turn stays open, no record has the words, and they are handed on
            Fixture f;
            check(f.setup(), "fixture (5293 resumed)");
            auto p1 = f.policy("x5293");
            InterruptingProvider first(p1->cancelled, 1, turns(1, 4));
            runSession(first, p1);
            ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), {broke(ai::FailureKind::Network, "transport.closed", marker)});
            const RoleOutcome o = roleRun(f, "x5293", second, true, true);
            check(second.calls() == 1 && o.unusedAnswer.text == marker && !o.unusedAnswer.held, "5293: the answer that broke off in a resumed run");
            check(openRunLoops(f.store, "x5293", true).value().size() == 1, "5293: its turn stays open");
        }
        {  // the role used the answer, or the last answer isn't why the loop ended
            Fixture f;
            check(f.setup(), "fixture (5293 none)");
            auto script = turns(1, 3);
            script.push_back(endTurn(R"({"commentary":"The chords hold."})"));
            ai::ScriptedModelProvider used("qwen-mock", ai::localCompatibleCapabilities(false), std::move(script));
            const RoleOutcome good = roleRun(f, "y5293", used, true, false);
            check(!good.fallback && good.unusedAnswer.text.empty(), "5293: a used answer gives none");
            auto more = turn(1);
            more.text = marker;
            ai::ScriptedModelProvider asks("qwen-mock", ai::localCompatibleCapabilities(false), {more});
            ai::ClientTool t;
            t.definition.name = "song_harmony";
            t.definition.description = "The harmony.";
            t.definition.inputSchema = parse(R"({"type":"object","properties":{"from_bar":{"type":"integer"},"to_bar":{"type":"integer"}},"required":["from_bar","to_bar"],"additionalProperties":false})");
            t.handler = [](const Json&) { return ai::ToolOutcome{}; };
            ai::ToolLoopOptions opts;
            opts.maxIterations = 1;
            const auto limit = ai::runToolLoop(asks, oneTurnRequest(), {t}, opts);
            check(limit.failure.code == "tool.loop_limit" && limit.lastAnswer.text.empty(), "5293: the limit of calls gives none");
            more.usage.outputTokens = 5;
            more.usage.reported = true;
            ai::ScriptedModelProvider spends("qwen-mock", ai::localCompatibleCapabilities(false), {more, more});
            ai::ToolLoopOptions budget;
            budget.maxIterations = 3;
            budget.outputBudgetTokens = 5;
            const auto spent = ai::runToolLoop(spends, oneTurnRequest(), {t}, budget);
            check(spends.calls() == 1 && spent.failure.code == "tool.budget_exhausted" && spent.lastAnswer.text.empty(), "5293: a used-up budget gives none");
            ai::ScriptedModelProvider last("qwen-mock", ai::localCompatibleCapabilities(false), {more, stopped(ai::StopReason::MaxTokens, "max_tokens")});
            opts.finalTurnWithoutTools = true;
            const auto ended = ai::runToolLoop(last, oneTurnRequest(), {t}, opts);
            check(ended.failure.code == "tool.final_turn_invalid" && ended.lastAnswer.text == marker && !ended.lastAnswer.held, "5293: an unusable final turn");
        }
    }

    // ---- unknown outcome: the dispatch of turn 2 is recorded, its answer is not ----
    {
        Fixture f;
        check(f.setup(), "fixture (unknown)");
        // Records: started, dispatch 1, answer 1, tool started, tool result, dispatch 2 -> the 7th (answer 2) fails.
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        runSession(first, f.policy("cu", 6, 5));  // 5 calls: room for one authorized re-send
        check(first.calls() == 2, "turn 2 was sent before the crash");
        const auto lost = f.loop("cu");
        const auto counted = runSends(f.store, "cu");  // MG-4783
        check(counted.ok() && counted.value().answered == 1 && counted.value().unanswered == 1, "one answered, one without a stored answer");
        const auto other = runSends(f.store, "c");
        check(other.ok() && other.value().answered == 0 && other.value().unanswered == 0, "another run's sends are not counted");
        check(!runSends(f.store, "C-1").ok(), "a run id that cannot be one is an error, not a zero");
        check(lost.status == ws::LoopStatus::DecisionNeeded && lost.unknownTurn == 2, "turn 2 has an unknown outcome");

        ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), turns(2, 4));
        runSession(second, f.policy("cu", std::nullopt, 5));
        check(second.calls() == 0, "resume does not resend the unknown turn");
        check(!f.runs.empty() && f.runs.back().result.failure.code == "toolloop.decision_needed", "the person is asked");
        check(f.loop("cu").status == ws::LoopStatus::DecisionNeeded, "still waiting for the decision");
        check(!ws::resolveUnknownTurn(f.store, f.task, roleLoopId("cu", kRole, 1), ws::Resolution::Retry, ws::Actor::agent(kRole), true).ok(),
              "an agent cannot decide");
        check(!ws::resolveUnknownTurn(f.store, f.task, roleLoopId("cu", kRole, 1), ws::Resolution::Retry, ws::Actor::user(), false).ok(),
              "a billable retry needs the duplicate-charge acknowledgement");
        check(ws::resolveUnknownTurn(f.store, f.task, roleLoopId("cu", kRole, 1), ws::Resolution::Retry, ws::Actor::user(), true).ok(),
              "the person retries");
        ai::ScriptedModelProvider third("qwen-mock", ai::localCompatibleCapabilities(false), turns(2, 4));
        const auto out = runSession(third, f.policy("cu", std::nullopt, 5));
        check(third.calls() == 3 && f.runs.back().resentAfterUnknown, "after the decision turn 2 is re-sent once, then 3 and 4");
        check(out.staged == 1 && f.loop("cu").status == ws::LoopStatus::FinishedOk, "finished with one proposal");
    }

    // ---- budget spent on resume: refused before sending ----
    {
        Fixture f;
        check(f.setup(), "fixture (budget)");
        auto p1 = f.policy("cz");
        InterruptingProvider first(p1->cancelled, 2, turns(1, 4));
        runSession(first, p1);
        check(first.calls() == 2, "two turns sent before the interruption");
        ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), turns(3, 4));
        const auto out = runSession(second, f.policy("cz"), 2);  // the session allows 2 calls: both already spent
        check(second.calls() == 0, "a spent budget refuses before sending");
        check(!f.runs.empty() && f.runs.back().result.failure.code == "budget.calls" && f.runs.back().providerCalls == 0, "refused as budget.calls");
        check(out.providerCalls == 2, "the replayed calls still count");
        check(f.loop("cz").status == ws::LoopStatus::InProgress && f.loop("cz").deliveredSends == 2, "the loop stays resumable, nothing recorded as sent");
        ai::ScriptedModelProvider third("qwen-mock", ai::localCompatibleCapabilities(false), turns(3, 4));
        runSession(third, f.policy("cz"), 8);  // a larger budget chosen by the person
        check(third.calls() == 2 && f.loop("cz").status == ws::LoopStatus::FinishedOk, "with budget left the loop continues at turn 3");
    }

    // ---- a changed request starts the next generation; a pending decision blocks it ----
    {
        Fixture f;
        check(f.setup(), "fixture (changed)");
        auto p1 = f.policy("cc", std::nullopt, 6);  // the limit holds over both generations: 2 + 4
        InterruptingProvider first(p1->cancelled, 2, turns(1, 4));
        runSession(first, p1);
        auto p2 = f.policy("cc", std::nullopt, 6);
        ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        // Another request under the same run id: a different session budget changes the loop bound, and the guidance
        // asks the same - so change the request through the model id instead.
        auto st = CompositionState::create(project());
        SessionConfig cfg;
        cfg.roles = {kRole};
        cfg.provider = &second;
        cfg.tools = p2;
        cfg.budget.providerCallsPerSession = 8;
        cfg.model = "another-model";
        Coordinator coord(*st.state, cfg);
        coord.run();
        check(second.calls() == 4, "a changed request runs as a fresh generation");
        auto g2 = ws::loopStatus(f.store, f.task, roleLoopId("cc", kRole, 1, 2));
        check(g2.ok() && g2.value().status == ws::LoopStatus::FinishedOk, "generation 2 recorded");
        check(openRunLoops(f.store, "cc").value().empty(), "the superseded loop is not open work");
        const auto n = runSends(f.store, "cc");  // MG-4783: both generations were sent
        check(n.ok() && n.value().answered == 6 && n.value().unanswered == 0, "the sends of a superseded loop count (2 + 4)");
    }

    // ---- MG-4783: a refusal before the request left counts nowhere; unreadable records are an error ----
    {
        Fixture f;
        check(f.setup(), "fixture (sends)");
        ai::StructuredResponse refused;
        refused.ok = false;
        refused.failure = ai::makeFailure(ai::FailureKind::PolicyRefused, "mock.refused", "refused before the request");
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), {refused});
        runSession(first, f.policy("cr"));
        const auto l = f.loop("cr");
        check(l.sends == 1 && l.deliveredSends == 0, "the refusal is recorded as not sent");
        auto n = runSends(f.store, "cr");
        check(n.ok() && n.value().answered == 0 && n.value().unanswered == 0, "a refused request is not a send");
        auto tx = std::move(f.store.write()).take();
        ws::EventRecord e;
        e.id = ws::processIdGenerator().next<ws::IdKind::Event>().value();
        e.kind = "toolloop.turn_dispatched";
        e.subject = f.task.str();
        e.createdAt = ws::utcNow();
        e.payload = "{}";
        check(tx->appendEvent(e).ok() && tx->commit().ok(), "damage");
        n = runSends(f.store, "cr");
        check(!n.ok() && n.error().code == "ws.toolloop.integrity", "a record that names no loop is an error, never a zero");
    }
    {
        Fixture f;
        check(f.setup(), "fixture (unreadable)");
        auto tx = std::move(f.store.write()).take();
        ws::EventRecord e;
        e.id = ws::processIdGenerator().next<ws::IdKind::Event>().value();
        e.kind = "toolloop.turn_dispatched";
        e.subject = f.task.str();
        e.payload = "not readable";
        e.createdAt = ws::utcNow();
        check(tx->appendEvent(e).ok() && tx->commit().ok(), "damage (unreadable)");
        const auto n = runSends(f.store, "cr");
        check(!n.ok() && n.error().code == "ws.toolloop.integrity", "unreadable records are an error, never a zero");
    }

    // ---- MG-4765 (ruling 366): the look before a resumed run, and the question before a stored answer is asked again ----
    {
        Fixture f;
        check(f.setup(), "fixture (ask again)");
        auto p1 = f.policy("ck");
        InterruptingProvider first(p1->cancelled, 2, turns(1, 4));
        runSession(first, p1);
        const std::size_t before = eventCount(f);
        ai::ScriptedModelProvider model("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        int gateAsked = 0, toldLost = 0;
        const auto look = [&](const std::string& run, const std::string& modelId) {
            auto cfg = resumed(model, f.policy(run));
            cfg.model = modelId;
            cfg.mayStartRole = [&] { return ++gateAsked > 0; };  // MG-4707
            auto records = f.records(run);
            records.onNotRecorded = [&](const UnrecordedAnswer&) { ++toldLost; };  // MG-5292
            return rolesAskedAgain(project(), cfg, std::move(records));
        };
        auto same = look("ck", "");
        check(same.ok() && same.value().empty(), "the same request: no role is asked again");
        auto other = look("ck", "another-model");
        check(other.ok() && other.value().size() == 1 && other.value()[0].role == kRole && other.value()[0].answered && !other.value()[0].withoutAnswer &&
                  other.value()[0].callsLeft == 2,
              "another request: the answered role is named, and what its call limit leaves");
        auto none = look("cn", "another-model");
        check(none.ok() && none.value().empty(), "a run without answers has nothing to ask again");
        check(model.calls() == 0 && eventCount(f) == before, "the look sends and records nothing");
        check(gateAsked == 0, "the look never asks the gate of the run");
        check(toldLost == 0, "5292: the look tells nobody of a lost answer");

        std::vector<int> asked;  // the calls that were left
        bool yes = false;
        int counted = 0;
        const auto go = [&](ai::ModelProvider& p, const char* modelId = "another-model") {
            auto c = f.records("ck");
            c.resumed = true;
            c.mayAskAgain = [&](const RoleAskedAgain& role) {
                asked.push_back(role.role == kRole ? role.callsLeft : -1);
                return yes;
            };
            auto cfg = resumed(p, f.policy(std::move(c)));
            cfg.model = modelId;
            cfg.mustStop = [&] { return !yes; };
            auto st = CompositionState::create(project());
            Coordinator coord(*st.state, cfg);
            coord.run();
            counted = coord.usage().providerCalls;
            return coord.status();
        };
        check(go(model) == SessionStatus::Cancelled && model.calls() == 0, "No: nothing is sent and the run ends");
        check(asked == std::vector<int>{2} && eventCount(f) == before, "asked once, nothing recorded");
        yes = true;
        go(model);
        check(model.calls() == 2 && asked.size() == 2, "Yes: the role is asked again, with the 2 calls that its limit of 4 leaves");
        check(counted == 4, "the calls of the earlier part count in the session");
        go(model);
        check(model.calls() == 2 && asked.size() == 2, "its new answers are used without a question");
        const std::size_t spent = eventCount(f);
        auto last = look("ck", "third-model");
        check(last.ok() && last.value().size() == 1 && last.value()[0].callsLeft == 0, "the look says that no call is left");
        go(model, "third-model");
        check(model.calls() == 2 && asked.size() == 3 && asked.back() == 0 && eventCount(f) == spent, "no call left: nothing is sent or recorded, also after Yes");
    }

    // ---- MG-5292: a stored failure whose code says "not recorded": a run that replays it tells of a lost answer, the look must not ----
    {
        Fixture f;
        check(f.setup(), "fixture (5292 look)");
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), {failed(ai::FailureKind::MalformedResponse, "toolloop.record", 200)});
        runSession(first, f.policy("cz"));
        check(first.calls() == 1 && f.loop("cz").countedSends == 1, "5292: one request that counts, so the look reads its record");
        const std::size_t before = eventCount(f);
        int told = 0;
        const auto telling = [&] {
            auto records = f.records("cz");
            records.onNotRecorded = [&](const UnrecordedAnswer&) { ++told; };
            return records;
        };
        ai::ScriptedModelProvider model("qwen-mock", ai::localCompatibleCapabilities(false), {endTurn("{}")});
        const auto looked = rolesAskedAgain(project(), resumed(model, f.policy("cz")), telling());
        check(looked.ok() && looked.value().empty(), "5292: the same request, so no role is asked again");
        check(told == 0, "5292: the look passes no word of it on");
        check(model.calls() == 0 && eventCount(f) == before, "5292: the look sends and records nothing");
        runSession(model, f.policy(telling()));
        check(told > 0 && model.calls() == 0, "5292: a run over the same record does tell, so the case can fail");
    }

    // ---- MG-4765: a request that may have been charged counts like an answered one; one that the provider refused doesn't ----
    for (const bool refusedByIt : {false, true}) {
        Fixture f;
        check(f.setup(), "fixture (no stored answer)");
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false),
                                        {refusedByIt ? failed(ai::FailureKind::NotFound, "http.404", 404) : failed(ai::FailureKind::Timeout, "net.uncertain_delivery", 0)});
        runSession(first, f.policy("cm"));
        const auto l = f.loop("cm");
        check(l.deliveredSends == 1 && l.turnsAnswered == 0 && l.countedSends == (refusedByIt ? 0 : 1), "one request, no answer");
        ai::ScriptedModelProvider model("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        auto cfg = resumed(model, f.policy("cm"));
        cfg.model = "another-model";
        const auto again = rolesAskedAgain(project(), cfg, f.records("cm"));
        check(again.ok() && again.value().size() == (refusedByIt ? 0u : 1u), "the person is asked about the request that may have been charged");
        if (again.ok() && !again.value().empty())
            check(again.value()[0].withoutAnswer && !again.value()[0].answered && again.value()[0].callsLeft == 3, "it is named as one without an answer");
        auto c = f.records("cm");
        c.resumed = true;
        int asked = 0;
        c.mayAskAgain = [&](const RoleAskedAgain&) { return ++asked < 0; };
        auto go = resumed(model, f.policy(std::move(c)));
        go.model = "another-model";
        go.mustStop = [&] { return asked > 0; };
        auto st = CompositionState::create(project());
        Coordinator coord(*st.state, go);
        coord.run();
        check(asked == (refusedByIt ? 0 : 1) && (model.calls() == 0) == !refusedByIt, "also while the run goes on");
    }
    // "Retry" is an answer to the question about the lost request: there is no second one.
    {
        Fixture f;
        check(f.setup(), "fixture (retry)");
        auto c1 = f.records("cl");
        c1.recordLimit = 2;  // started, dispatch 1; its answer is lost
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        runSession(first, f.policy(std::move(c1)));
        check(f.loop("cl").status == ws::LoopStatus::DecisionNeeded, "the answer was lost");
        ai::ScriptedModelProvider model("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        auto cfg = resumed(model, f.policy("cl"));
        cfg.model = "another-model";
        auto rec = f.records("cl");
        rec.retryChosen = [](std::string_view loop) { return loop == roleLoopId("cl", kRole, 1); };
        const auto again = rolesAskedAgain(project(), cfg, rec);
        check(again.ok() && again.value().empty() && model.calls() == 0, "Retry was chosen: no second question about it");
    }

    // ---- MG-4765: "Abandon" holds for the changed request too ----
    {
        Fixture f;
        check(f.setup(), "fixture (abandoned)");
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        runSession(first, f.policy("cx", 6, 5));
        check(ws::resolveUnknownTurn(f.store, f.task, roleLoopId("cx", kRole, 1), ws::Resolution::Abandon, ws::Actor::user(), false).ok(), "the person abandons");
        ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        auto cfg = resumed(second, f.policy(f.records("cx"), 5));
        cfg.model = "another-model";
        auto st = CompositionState::create(project());
        Coordinator coord(*st.state, cfg);
        coord.run();
        check(second.calls() == 0, "an abandoned loop is not begun again under another request");
    }

    // ---- MG-4765 (ruling 412): the settings go from A to B and back to A: what B sent counts, and nothing is paid twice unasked ----
    enum class InB { Complete, Lost, Abandoned, AfterCompleteA };
    for (const InB inB : {InB::Complete, InB::Lost, InB::Abandoned, InB::AfterCompleteA}) {
        Fixture f;
        check(f.setup(), "fixture (A, B, A)");
        const auto run = [&](ai::ModelProvider& p, DurableRoleLoopConfig c, const char* modelId) {
            c.resumed = true;
            auto cfg = resumed(p, f.policy(std::move(c), 6));
            cfg.model = modelId;
            auto st = CompositionState::create(project());
            Coordinator coord(*st.state, cfg);
            coord.run();
            return coord.usage().providerCalls;
        };
        // A: turn 1 is lost and the person chose Retry; or A was answered completely.
        ai::ScriptedModelProvider a("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        auto first = f.records("ce");
        if (inB != InB::AfterCompleteA) first.recordLimit = 2;
        run(a, std::move(first), "");
        if (inB != InB::AfterCompleteA)
            check(ws::resolveUnknownTurn(f.store, f.task, roleLoopId("ce", kRole, 1), ws::Resolution::Retry, ws::Actor::user(), true).ok(), "Retry in A");
        // B: another request of the same role, which uses the Retry. The studio ends after it.
        ai::ScriptedModelProvider b("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        auto second = f.records("ce");
        if (inB == InB::AfterCompleteA || inB == InB::Lost || inB == InB::Abandoned) second.recordLimit = 2;
        run(b, std::move(second), "another-model");
        const std::string later = roleLoopId("ce", kRole, 1, 2);
        check(b.calls() == (inB == InB::Complete ? 4 : 1), "B was asked");
        if (inB == InB::Abandoned) check(ws::resolveUnknownTurn(f.store, f.task, later, ws::Resolution::Abandon, ws::Actor::user(), false).ok(), "Abandon in B");
        // A again.
        const std::size_t events = eventCount(f);
        std::vector<int> asked;
        bool yes = false;
        ai::ScriptedModelProvider again("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        const auto back = [&] {
            auto c = f.records("ce");
            c.mayAskAgain = [&](const RoleAskedAgain& role) {
                asked.push_back(role.callsLeft);
                return yes;
            };
            return run(again, std::move(c), "");
        };
        auto cfg = resumed(again, f.policy(f.records("ce"), 6));
        const auto look = rolesAskedAgain(project(), cfg, f.records("ce"));
        const int counted = back();
        check(again.calls() == 0 && eventCount(f) == events, "back in A nothing is sent or recorded without a Yes");
        if (inB == InB::Complete) {
            check(look.ok() && look.value().size() == 1 && look.value()[0].answered && look.value()[0].callsLeft == 1, "the look names the role that B answered");
            check(asked == std::vector<int>{1}, "the question comes before the request, with the 1 call that is left of 6");
            check(counted == 5, "the calls of B count in the run");
            yes = true;
            back();
            check(again.calls() == 1, "Yes: never more than the limit of the role's first request");
            yes = false;
            ai::ScriptedModelProvider none("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
            run(none, f.records("ce"), "another-model");
            check(none.calls() == 0, "and B's stored answers are still used, with no call left");
        } else {
            check(look.ok() && look.value().empty() && asked.empty(), "no question about asking again");
            const auto open = openRunLoops(f.store, "ce");
            const bool listed = open.ok() && std::any_of(open.value().begin(), open.value().end(), [&](const auto& l) { return l.loop == later; });
            check(listed == (inB != InB::Abandoned), "the lost answer of B waits for the person");
        }
    }

    // ---- MG-4765 (ruling 412): A, B, A, and now A's answer is lost. B began later, but the person must still be asked about A ----
    {
        Fixture f;
        check(f.setup(), "fixture (A, B, A lost)");
        const std::string loopA = roleLoopId("cf", kRole, 1);
        const auto part = [&](int answers, std::optional<int> recordLimit, const char* model) {
            ai::ScriptedModelProvider p("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, answers));
            auto c = f.records("cf");
            c.resumed = true;
            c.recordLimit = recordLimit;
            c.mayAskAgain = [](const RoleAskedAgain&) { return true; };  // the person agreed
            auto cfg = resumed(p, f.policy(std::move(c), 8));
            cfg.model = model;
            auto st = CompositionState::create(project());
            Coordinator(*st.state, cfg).run();
            return p.calls();
        };
        const auto waiting = [&] {
            const auto open = openRunLoops(f.store, "cf", true);
            return open.ok() && open.value().size() == 1 && open.value().front().loop == loopA &&
                   open.value().front().status == ws::LoopStatus::DecisionNeeded && open.value().front().unknownTurn == 1;
        };
        const auto retry = [&] { return ws::resolveUnknownTurn(f.store, f.task, loopA, ws::Resolution::Retry, ws::Actor::user(), true).ok(); };
        check(part(4, 2, "") == 1 && waiting() && retry(), "A is lost, and the person wants it again");
        check(part(4, std::nullopt, "another-model") == 4, "B is asked instead, and answers");
        check(part(4, 1, "") == 1, "A is asked again, and the studio ends before the answer is stored");
        check(waiting(), "the lost answer of A waits for the person, although B began later");
        check(part(4, std::nullopt, "") == 0, "nothing is sent before the person decides");
        check(retry() && part(4, std::nullopt, "") > 0, "and Retry sends A's turn again");
    }

    // ---- MG-4765 (ruling 348): the model gives no answer; an offline role never takes its place ----
    for (const bool refusedByIt : {true, false}) {
        Fixture f;
        check(f.setup(), "fixture (no answer)");
        auto p1 = f.policy("cg");
        InterruptingProvider first(p1->cancelled, 2, turns(1, 4));
        runSession(first, p1);
        const auto open = [&] {
            auto c = f.records("cg");
            c.resumed = true;
            return f.policy(std::move(c));
        };
        ai::ScriptedModelProvider gone("qwen-mock", ai::localCompatibleCapabilities(false),
                                       {refusedByIt ? failed(ai::FailureKind::NotFound, "http.404", 404) : failed(ai::FailureKind::Timeout, "net.uncertain_delivery", 0)});
        auto st = CompositionState::create(project());
        Coordinator coord(*st.state, resumed(gone, open()));
        coord.run();
        check(gone.calls() == 1 && coord.status() == SessionStatus::Cancelled && coord.noAnswer().has_value(), "the run stops at the request without an answer");
        for (const auto& p : coord.proposals()) check(p.author.kind == ProposalAuthorKind::Provider, "nothing was made offline in its place");
        const auto l = f.loop("cg");
        if (!refusedByIt) {
            check(l.status == ws::LoopStatus::DecisionNeeded && l.unknownTurn == 3, "nobody knows whether it was charged: the person decides");
            continue;
        }
        check(l.status == ws::LoopStatus::InProgress, "the provider refused it: the loop stays open");
        ai::ScriptedModelProvider back("qwen-mock", ai::localCompatibleCapabilities(false), turns(3, 4));
        auto again = CompositionState::create(project());
        Coordinator next(*again.state, resumed(back, open()));
        next.run();
        check(back.calls() == 2 && f.loop("cg").status == ws::LoopStatus::FinishedOk, "once the model is back the loop goes on at turn 3");
    }

    check(ai::noAnswerFromModel(ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.requests", "")) &&
              !ai::noAnswerFromModel(ai::makeFailure(ai::FailureKind::LimitExceeded, "response.truncated", "")) &&
              !ai::noAnswerFromModel(ai::makeFailure(ai::FailureKind::LimitExceeded, "tool.arguments_truncated", "")),
          "a limit gives no answer; a cut-off answer is one");

    // ---- MG-4765 (ruling 412): the run's limit stops new requests, never a stored answer ----
    {
        Fixture f;
        check(f.setup(), "fixture (run limit)");
        const auto run = [&](const char* id, ai::ModelProvider& p, int calls, std::int64_t tokens) {
            auto c = f.records(id);
            c.resumed = true;
            const auto stored = storedRequests(c);
            auto cfg = resumed(p, f.policy(std::move(c)));
            cfg.storedRequest = stored;
            cfg.budget.providerCallsPerSession = calls;
            if (tokens > 0) cfg.budget.outputTokensPerSession = tokens;
            struct Out {
                CreateResult st = CompositionState::create(project());
                std::unique_ptr<Coordinator> run;
            };
            auto out = std::make_unique<Out>();
            out->run = std::make_unique<Coordinator>(*out->st.state, cfg);
            out->run->run();
            return out;
        };
        const auto none = [] { return ai::ScriptedModelProvider("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4)); };
        ai::ScriptedModelProvider all("qwen-mock", ai::localCompatibleCapabilities(false), turns(1, 4));
        runSession(all, f.policy("co"));
        check(all.calls() == 4 && f.loop("co").status == ws::LoopStatus::FinishedOk && f.loop("co").withTools, "all four answers are stored");
        for (const auto& [calls, tokens] : {std::pair<int, std::int64_t>{1, 0}, {8, 6}}) {
            auto p = none();
            const auto out = run("co", p, calls, tokens);
            check(p.calls() == 0 && out->run->status() != SessionStatus::Cancelled && toolAuthor(*out->run) && out->run->usage().replayedTurns == 4,
                  tokens ? "the stored answers are used when the run's output tokens are used up" : "the stored answers are used when the run has no calls left");
        }
        auto p1 = f.policy("cp");
        InterruptingProvider first(p1->cancelled, 2, turns(1, 4));
        runSession(first, p1);
        for (const int calls : {1, 2}) {
            auto p = none();
            const auto out = run("cp", p, calls, 0);
            check(p.calls() == 0 && out->run->status() == SessionStatus::Cancelled && out->run->stoppedAt() == kRole && out->run->noAnswer() &&
                      out->run->noAnswer()->code == kRunLimitCode,
                  "a role that needs another request stops the run, which names it");
            for (const auto& x : out->run->proposals()) check(x.author.kind == ProposalAuthorKind::Provider, "nothing is made offline because of the limit");
            check(f.loop("cp").status == ws::LoopStatus::InProgress && f.loop("cp").deliveredSends == 2, "the run is kept");
        }
        ai::ScriptedModelProvider rest("qwen-mock", ai::localCompatibleCapabilities(false), turns(3, 4));
        run("cp", rest, 8, 0);
        check(rest.calls() == 2 && f.loop("cp").status == ws::LoopStatus::FinishedOk, "with calls left it goes on at turn 3");
    }

    // ---- MG-4765 (ruling 412): the run's limit counts every request in the records, also those of roles that come later ----
    for (const bool changed : {true, false}) {
        Fixture f;
        check(f.setup(), "fixture (whole run)");
        const std::string id = changed ? "da" : "db";
        const auto records = [&] {
            auto c = f.records(id);
            c.taskFor = [task = f.task](ws::WorkspaceStore&, std::string_view) { return std::optional(task); };
            c.mayAskAgain = [](const RoleAskedAgain&) { return true; };  // the person agreed
            return c;
        };
        // One request per role, without tools. The run may send four.
        const auto run = [&](ai::ModelProvider& p, bool resume, const std::string& model, std::function<bool()> mayGoOn) {
            auto c = records();
            c.resumed = resume;
            SessionConfig cfg;
            cfg.roles = aiSongSessionRoles();
            cfg.provider = &p;
            cfg.model = model;
            cfg.recorder = durableRoleLoopRunner(std::move(c));
            cfg.budget.providerCallsPerSession = 4;
            cfg.budget.providerCallsPerRole = 1;
            cfg.resumed = resume;
            cfg.mayGoOn = std::move(mayGoOn);
            auto st = CompositionState::create(project());
            Coordinator coord(*st.state, cfg);
            coord.run();
            return coord.noAnswer();
        };
        std::vector<ai::StructuredResponse> script(8, endTurn("{}"));
        if (!changed) script.front() = failed(ai::FailureKind::Timeout, "test.no_answer", 0);
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), script);
        const int sent = changed ? 3 : 4;
        run(first, false, "", [&] { return first.calls() < sent; });
        check(first.calls() == sent && runSends(f.store, id).value().counted == sent, "the first part sent what this case needs");
        if (!changed) {
            const auto open = openRunLoops(f.store, id, true);
            check(open.ok() && open.value().size() == 1 && ws::resolveUnknownTurn(f.store, f.task, open.value().front().loop, ws::Resolution::Retry, ws::Actor::user(), true).ok(),
                  "the person wants the lost request again");
        }
        ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>(8, endTurn("{}")));
        const auto stopped = run(second, true, changed ? "another-model" : "", {});
        if (second.calls() != 4 - sent) std::printf("sent %d more request(s)\n", second.calls());
        check(second.calls() == 4 - sent, changed ? "three were sent before: exactly one more" : "four were sent before: none");
        check(runSends(f.store, id).value().counted == 4, "the run never sends more than its limit");
        check(stopped && stopped->code == kRunLimitCode, "and the run stops because of it");
    }

    // ---- MG-4765: a role with two reviews: the first gets no answer, so the run stops there and the second is not asked about ----
    {
        Fixture f;
        check(f.setup(), "fixture (two reviews)");
        int asked = 0;
        const auto run = [&](ai::ModelProvider& p, bool resume) {
            auto c = f.records("de");
            c.resumed = resume;
            c.taskFor = [task = f.task](ws::WorkspaceStore&, std::string_view) { return std::optional(task); };
            c.mayAskAgain = [&](const RoleAskedAgain&) { return ++asked > 0; };
            SessionConfig cfg;
            cfg.roles = {kHarmonicAnalystRole};
            cfg.provider = &p;
            cfg.model = resume ? "another-model" : "";
            cfg.recorder = durableRoleLoopRunner(std::move(c));
            cfg.budget.providerCallsPerSession = 8;
            cfg.budget.providerCallsPerRole = 4;
            cfg.resumed = resume;
            auto st = CompositionState::create(project());
            Coordinator coord(*st.state, cfg);
            coord.run();
            return coord.stoppedAt();
        };
        const auto lost = failed(ai::FailureKind::Timeout, "test.no_answer", 0);
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), {lost, endTurn("{}")});
        run(first, false);
        check(first.calls() == 2, "the first part asks for both reviews");
        ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), {lost, endTurn("{}")});
        check(run(second, true) == kHarmonicAnalystRole && second.calls() == 1, "one request without an answer, and the run stops at the role");
        check(asked == 1, "the person was asked once, not about a review that can't be reached");
    }

    // ---- MG-4765: a role with two reviews and two calls. The first review lost its answer, the second one was answered; "Retry" uses the role's
    // last call. The stored answer is used, nothing is sent for it, and nothing is made offline without a word. ----
    for (const std::string id : {"df", "dg", "dh"}) {
        const bool answered = id != "dg";  // dg: the program ended before the second review
        const bool changed = id == "dh";   // dh: both were answered, and another model is chosen now
        Fixture f;
        check(f.setup(), "fixture (second review)");
        const auto records = [&](bool resume) {
            auto c = f.records(id);
            c.resumed = resume;
            c.taskFor = [task = f.task](ws::WorkspaceStore&, std::string_view) { return std::optional(task); };
            c.mayAskAgain = [](const RoleAskedAgain&) { return true; };
            return c;
        };
        const auto config = [&](ai::ModelProvider& p, bool resume) {
            SessionConfig cfg;
            cfg.roles = {kHarmonicAnalystRole};
            cfg.provider = &p;
            cfg.model = resume && changed ? "another-model" : "";
            cfg.tools = f.policy(records(resume), 2);
            cfg.recorder = cfg.tools->runner;
            cfg.storedRequest = storedRequests(records(resume));
            cfg.budget.providerCallsPerSession = 8;
            cfg.budget.providerCallsPerRole = 2;
            cfg.resumed = resume;
            return cfg;
        };
        const auto run = [&](const SessionConfig& cfg) {
            struct Out {
                CreateResult st = CompositionState::create(project());
                std::unique_ptr<Coordinator> run;
            };
            auto out = std::make_unique<Out>();
            out->run = std::make_unique<Coordinator>(*out->st.state, cfg);
            out->run->run();
            return out;
        };
        const auto said = endTurn(R"({"commentary":"Checked the song."})");
        const auto lost = failed(ai::FailureKind::Timeout, "test.no_answer", 0);
        const auto wasSent = [&](bool tools, int review) { return ws::loopStatus(f.store, f.task, roleLoopId(id, kHarmonicAnalystRole, review, 1, tools)).value(); };
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), {changed ? said : lost, answered ? said : failed(ai::FailureKind::NotFound, "test.gone", 404)});
        run(config(first, false));
        check(first.calls() == 2 && wasSent(true, 1).countedSends == 1 && wasSent(false, 2).turnsAnswered == (answered ? 1 : 0), "the first part: a review with tools and one without");
        ai::ScriptedModelProvider rest("qwen-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>(4, said));
        if (changed) {
            const auto again = rolesAskedAgain(project(), config(rest, true), records(true));
            check(again.ok() && again.value().size() == 1 && again.value()[0].callsLeft == 0, "changed settings: Resume knows that the role's calls don't do for both reviews");
            const auto out = run(config(rest, true));
            check(rest.calls() <= 1 && out->run->stoppedAt() == kHarmonicAnalystRole && out->run->noAnswer() && out->run->noAnswer()->code == kNoCallsLeftCode,
                  "the role never sends more than its limit, and the run stops by name");
            continue;
        }
        check(ws::resolveUnknownTurn(f.store, f.task, roleLoopId(id, kHarmonicAnalystRole, 1), ws::Resolution::Retry, ws::Actor::user(), true).ok(), "the person chooses Retry");
        const auto out = run(config(rest, true));
        const auto& roles = out->run->roleOutcomes();
        check(rest.calls() == 1 && out->run->stoppedAt().empty(), "one request: the repeated one");
        check(roles.size() >= 2 && !roles[0].fallback, "the first review is the model's");
        if (answered) {
            check(roles.size() >= 2 && !roles[1].fallback && roles[1].source != "offline", "the stored answer of the second review is used, not an offline one");
        } else {
            check(roles.size() >= 2 && roles[1].fallback && !roles[1].limitText.empty(), "a second review that can't be asked for is named as made offline");
        }
        for (const auto& o : roles)
            if (o.source == "offline") check(!o.limitText.empty(), "nothing is made offline without a word");
    }

    // ---- MG-1313: a role with two reviews is offline now. What each review answered before the stop is used, and nothing is sent; a second
    // review without an answer is made offline ----
    for (const bool answered : {true, false}) {
        Fixture f;
        check(f.setup(), "fixture (second review of an offline role)");
        const std::string firstText = R"({"commentary":"The first review."})", secondText = R"({"commentary":"The second review."})";
        std::vector<std::string> used;
        const auto run = [&](ai::ModelProvider& p, bool resume) {
            const auto records = [&] {
                auto c = f.records("dk");
                c.resumed = resume;
                c.taskFor = [task = f.task](ws::WorkspaceStore&, std::string_view) { return std::optional(task); };
                return c;
            };
            SessionConfig cfg;
            cfg.roles = {kHarmonicAnalystRole};
            cfg.provider = &p;
            const auto policy = f.policy(records(), 2);
            policy->runner = [&used, inner = policy->runner](std::string_view role, ai::ModelProvider& provider, const ai::StructuredRequest& req,
                                                                   const std::vector<ai::ClientTool>& tools, const ai::ToolLoopOptions& opts) {
                auto r = inner(role, provider, req, tools, opts);
                if (r.ok) used.push_back(r.text);
                return r;
            };
            cfg.tools = policy;
            cfg.recorder = policy->runner;
            cfg.storedRequest = storedRequests(records());
            cfg.budget.providerCallsPerSession = 8;
            cfg.budget.providerCallsPerRole = 2;
            cfg.resumed = resume;
            if (resume) cfg.roleLimits[kHarmonicAnalystRole] = RoleRunLimit{true, kRoleOfflineSet};
            auto st = CompositionState::create(project());
            Coordinator coord(*st.state, cfg);
            coord.run();
            check(coord.stoppedAt().empty(), "the run goes on to its end");
            return coord.roleOutcomes();
        };
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false),
                                        {endTurn(firstText), answered ? endTurn(secondText) : failed(ai::FailureKind::NotFound, "test.gone", 404)});
        run(first, false);
        check(first.calls() == 2, "the first part asks for both reviews");
        const auto expected = answered ? std::vector<std::string>{firstText, secondText} : std::vector<std::string>{firstText};
        check(used == expected, "and gets the answers");
        used.clear();
        const int recorded = answeredRecords(f.store, f.task);
        ai::ScriptedModelProvider rest("qwen-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>(4, endTurn(firstText)));
        const auto roles = run(rest, true);
        check(rest.calls() == 0 && answeredRecords(f.store, f.task) == recorded, "offline: nothing is sent, and no new answer is recorded");
        check(used == expected, "each review gets its own stored answer");
        check(roles.size() >= 2 && roles[0].source != "offline" && (roles[1].source != "offline") == answered, "a stored answer counts as the model's");
    }

    // ---- MG-4765: the decisions about two lost answers are stored together or not at all ----
    {
        Fixture f;
        check(f.setup(), "fixture (two decisions)");
        ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), {failed(ai::FailureKind::Timeout, "test.no_answer", 0)});
        runSession(first, f.policy("di"));
        const std::string loop = roleLoopId("di", kRole, 1);
        const auto before = eventCount(f);
        const auto store = [&](const std::string& other) {
            return ws::resolveUnknownTurns(f.store, {{f.task, loop, ws::Resolution::Abandon, false}, {f.task, other, ws::Resolution::Retry, true}}, ws::Actor::user());
        };
        check(!store("di-nobody-1").ok() && eventCount(f) == before && openRunLoops(f.store, "di", true).value().size() == 1,
              "the second can't be stored: the first is still open");
    }

    // ---- MG-4765: a role whose own name holds "-g" (genre_specialist) is recognised in a later generation too ----
    for (const bool withTool : {false, true}) {  // only the name of a record with tools holds "-g" in its first generation
        Fixture f;
        check(f.setup(), "fixture (role name)");
        const auto ask = [&](ai::StructuredResponse r, bool resume) {
            auto c = f.records("dc");
            c.resumed = resume;
            c.taskFor = [task = f.task](ws::WorkspaceStore&, std::string_view) { return std::optional(task); };
            c.retryChosen = [](std::string_view) { return true; };
            c.mayAskAgain = [](const RoleAskedAgain&) { return true; };
            ai::ScriptedModelProvider p("qwen-mock", ai::localCompatibleCapabilities(false), {std::move(r)});
            ai::StructuredRequest req;
            req.system = "s";
            req.turns = {ai::ChatTurn{"user", "u"}};
            req.model = resume ? "model-b" : "model-a";
            std::vector<ai::ClientTool> tools;
            if (withTool) {
                tools.emplace_back();
                tools.back().definition.name = "song_summary";
                tools.back().handler = [](const Json&) { return ai::ToolOutcome{}; };
                tools.back().definition.inputSchema = Json::parse(R"({"type":"object","properties":{},"additionalProperties":false})").value();
            }
            ai::ToolLoopOptions opts;
            opts.maxIterations = 4;
            if (withTool) durableRoleLoopRunner(std::move(c))("genre_specialist", p, req, tools, opts);
            else sendRecorded(durableRoleLoopRunner(std::move(c)), "genre_specialist", p, req, {});
            return p.calls();
        };
        auto lost = failed(ai::FailureKind::Timeout, "test.no_answer", 0);
        check(ask(lost, false) == 1 && openRunLoops(f.store, "dc", true).value().size() == 1, "the lost request waits for the person");
        check(ask(endTurn("{}"), true) == 1 && ws::loopStatus(f.store, f.task, roleLoopId("dc", "genre_specialist", 1, 2, withTool)).value().turnsAnswered == 1,
              "a changed request took its place");
        check(openRunLoops(f.store, "dc", true).value().empty(), "the replaced request is not asked about again");
    }

    // ---- MG-4765, MG-4749: the records with and without tools have different names, and count as one role's requests ----
    {
        Fixture f;
        check(f.setup(), "fixture (tools switched off)");
        std::vector<RoleAskedAgain> asked;
        const auto ask = [&](ai::StructuredResponse r, bool withTool, bool resume, int runLimit) {
            auto c = f.records("dd");
            c.resumed = resume;
            c.taskFor = [task = f.task](ws::WorkspaceStore&, std::string_view) { return std::optional(task); };
            c.mayAskAgain = [&](const RoleAskedAgain& a) {
                asked.push_back(a);
                return true;
            };
            ai::ScriptedModelProvider p("qwen-mock", ai::localCompatibleCapabilities(false), {std::move(r)});
            ai::StructuredRequest req;
            req.system = "s";
            req.turns = {ai::ChatTurn{"user", "u"}};
            std::vector<ai::ClientTool> tools;
            if (withTool) {
                tools.emplace_back();
                tools.back().definition.name = "song_summary";
                tools.back().handler = [](const Json&) { return ai::ToolOutcome{}; };
                tools.back().definition.inputSchema = Json::parse(R"({"type":"object","properties":{},"additionalProperties":false})").value();
            }
            ai::ToolLoopOptions opts;
            opts.maxIterations = 4;
            opts.runCallLimit = runLimit;
            const auto out = durableRoleLoopRunner(std::move(c))("music_theorist", p, req, tools, opts);
            return std::pair(p.calls(), out.failure.code);
        };
        check(ask(endTurn("{}"), true, false, 2).first == 1, "the role answers with tools");
        check(ask(endTurn("{}"), false, true, 2).first == 1, "its tools are off now, so it is asked again");
        check(asked.size() == 1 && asked.front().answered && asked.front().callsLeft == 3, "after the person was asked, who hears of the answer that is there");
        check(ws::loopStatus(f.store, f.task, roleLoopId("dd", "music_theorist", 1, 1, false)).value().turnsAnswered == 1, "the second record has the name for no tools");
        check(runSends(f.store, "dd").value().counted == 2 && runSends(f.store, "d").value().counted == 0, "both count for this run, and for no other");
        check(ask(endTurn("{}"), true, true, 2).first == 0 && ask(endTurn("{}"), false, true, 2).first == 0, "both stored answers can be used again");
        auto other = f.records("dd");
        other.taskFor = [task = f.task](ws::WorkspaceStore&, std::string_view) { return std::optional(task); };
        const auto known = storedRequests(other)("music_theorist", 1000, 1);
        check(known && known->withTools, "the look before the run finds the answer with tools");
    }

    // ---- MG-4765 (ruling 412): a request of the first part that ended without an answer is asked about, not replaced offline ----
    for (const auto kind : {ai::FailureKind::Timeout, ai::FailureKind::ServerError, ai::FailureKind::Cancelled, ai::FailureKind::NotFound}) {
        for (const auto choice : {ws::Resolution::Retry, ws::Resolution::Abandon}) {
            const bool refusedByIt = kind == ai::FailureKind::NotFound;
            Fixture f;
            check(f.setup(), "fixture (failed first)");
            auto script = turns(1, 2);
            script.push_back(failed(kind, "test.no_answer", kind == ai::FailureKind::ServerError ? 500 : refusedByIt ? 404 : 0));
            ai::ScriptedModelProvider first("qwen-mock", ai::localCompatibleCapabilities(false), std::move(script));
            runSession(first, f.policy("cv", std::nullopt, 5));  // 5 calls: room for the repeated one
            check(first.calls() == 3 && f.loop("cv").status == ws::LoopStatus::FinishedFailed, "the first part goes on offline, as before");
            check(f.loop("cv").failedTurn == (refusedByIt ? std::nullopt : std::optional<int>(3)), "the request may have been charged, unless the provider refused it");
            check(openRunLoops(f.store, "cv").value().empty(), "a first run that ended is not open because of it");
            check(openRunLoops(f.store, "cv", true).value().size() == (refusedByIt ? 0u : 1u), "Resume lists it for the person");
            const auto again = [&](ai::ModelProvider& p) {
                auto c = f.records("cv");
                c.resumed = true;
                auto st = CompositionState::create(project());
                Coordinator coord(*st.state, resumed(p, f.policy(std::move(c), 5)));
                coord.run();
                return std::pair(coord.status() == SessionStatus::Cancelled ? coord.stoppedAt() : std::string(), coord.usage().providerCalls);
            };
            ai::ScriptedModelProvider rest("qwen-mock", ai::localCompatibleCapabilities(false), turns(3, 4));
            if (!refusedByIt) {
                check(again(rest).first == kRole && rest.calls() == 0, "undecided: the run stops at the role and names it");
                check(ws::resolveUnknownTurn(f.store, f.task, roleLoopId("cv", kRole, 1), choice, ws::Actor::user(), choice == ws::Resolution::Retry).ok(), "the person decides");
                check(openRunLoops(f.store, "cv", true).value().size() == (choice == ws::Resolution::Retry ? 1u : 0u), "decided once");
            }
            const auto [stopped, calls] = again(rest);
            const bool sends = refusedByIt || choice == ws::Resolution::Retry;
            check(stopped.empty() && rest.calls() == (sends ? 2 : 0), "Retry sends it again, Abandon nothing; a refused request is sent again");
            if (sends) check(f.loop("cv").status == ws::LoopStatus::FinishedOk && !f.loop("cv").failedTurn, "and the loop ends with its result");
            if (refusedByIt) break;
        }
    }

    // ---- MG-4765: a change keeps the name of the model that made it ----
    for (const bool named : {true, false}) {
        Fixture f;
        check(f.setup(), "fixture (author)");
        auto c1 = f.records("ch");
        if (named) c1.asked = ai::AnsweredBy{"model-a", "claude"};
        auto p1 = f.policy(std::move(c1));
        InterruptingProvider first(p1->cancelled, 2, turns(1, 4));  // turn 2 proposes the change
        runSession(first, p1);
        auto c2 = f.records("ch");
        c2.resumed = true;
        c2.asked = ai::AnsweredBy{"model-b", "local-compatible"};
        if (!named) c2.unnamedAnswersBy = ai::AnsweredBy{"model-a", "claude"};
        ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), turns(3, 4));
        auto st = CompositionState::create(project());
        Coordinator coord(*st.state, resumed(second, f.policy(std::move(c2))));
        coord.run();
        const ProposalAuthor* a = toolAuthor(coord);
        check(a && a->model == "model-a" && a->providerProfile == "claude", "the change of an earlier answer keeps its author");
    }
    {
        Fixture f;
        check(f.setup(), "fixture (author now)");
        auto c1 = f.records("cj");
        c1.asked = ai::AnsweredBy{"model-a", "claude"};
        auto p1 = f.policy(std::move(c1));
        InterruptingProvider first(p1->cancelled, 1, turns(1, 4));
        runSession(first, p1);
        auto c2 = f.records("cj");
        c2.resumed = true;
        c2.asked = ai::AnsweredBy{"model-b", "local-compatible"};
        ai::ScriptedModelProvider second("qwen-mock", ai::localCompatibleCapabilities(false), turns(2, 4));
        auto st = CompositionState::create(project());
        Coordinator coord(*st.state, resumed(second, f.policy(std::move(c2))));
        coord.run();
        const ProposalAuthor* a = toolAuthor(coord);
        check(a && a->model != "model-a" && a->providerProfile.empty(), "a change of this part is not given to the earlier model");
    }

    if (failures) return 1;
    std::printf("role_loop_resume_check: OK\n");
    return 0;
}
