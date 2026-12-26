// MG-611 follow-up (2026-12-02) Qt-free check: resumable role tool loops. A composer run's role tool loop is recorded
// under a stable id per (run, role, attempt); running the same run again (the person's Resume) replays the saved turns
// instead of sending them, recomputes the propose tool's in-memory staging (each proposal staged once), continues at
// the next turn, refuses a turn whose earlier send has an unknown outcome until a person decided it, and counts earlier
// sends against the budget so a spent budget refuses before sending. Memory store; scripted mock providers only - no
// real or paid provider request.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/durable_role_loops.h"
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

    // A fresh policy (new process after a reopen) whose runner records on the task under run `run`.
    std::shared_ptr<RoleToolPolicy> policy(const std::string& run, std::optional<int> recordLimit = std::nullopt, int turns = kDefaultRoleToolTurns) {
        auto p = std::make_shared<RoleToolPolicy>();
        p->maxTurnsPerRole = turns;
        p->cancelled = std::make_shared<std::atomic<bool>>(false);
        DurableRoleLoopConfig c;
        c.openStore = [this] { return Result<std::shared_ptr<ws::WorkspaceStore>>(std::shared_ptr<ws::WorkspaceStore>(&store, [](ws::WorkspaceStore*) {})); };
        const ws::TaskId id = task;
        c.taskFor = [id](ws::WorkspaceStore&, std::string_view role) -> std::optional<ws::TaskId> {
            return role == kRole ? std::optional<ws::TaskId>(id) : std::nullopt;
        };
        c.runId = run;
        c.recordLimit = recordLimit;
        c.observe = [this](std::string_view, const std::string&, const ws::DurableLoopRun& r) { runs.push_back(r); };
        p->runner = durableRoleLoopRunner(c);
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
}  // namespace

MG_TEST_MAIN(role_loop_resume_check) {
    // ---- ids ----
    check(roleLoopId("c123", "music_theorist", 1) == "c123-music_theorist-1", "stable loop id");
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
        auto p1 = f.policy("cc");
        InterruptingProvider first(p1->cancelled, 2, turns(1, 4));
        runSession(first, p1);
        auto p2 = f.policy("cc");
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

    if (failures) return 1;
    std::printf("role_loop_resume_check: OK\n");
    return 0;
}
