// MG-1953 Qt-free check (scripted mock providers only; no provider request, nothing spent).
//   calls-per-turn          AC-1: the run's calls-per-turn setting (role tool policy) reaches the role tool loop: at 1
//                           a two-call turn is refused with tool.too_many_calls and no tool of it runs, the role record
//                           names calls_per_turn 1; one call per turn still runs; the default 8 runs both calls and the
//                           record has no calls_per_turn; 0 and 99 are held to 1 and 8.
//   calls-per-turn-planted  the same oracle with the setting left at the default (not passed): must FAIL.
//   plan-loop               AC-4: the plan tool loop stops after the turn whose plan_check reported valid (2 requests
//                           with a third answer ready), returns that plan, and every check message names line and rule;
//                           a never-valid script ends at the bound with ok false.
//   plan-loop-planted       the loop does not stop on a valid check: must FAIL (a third request is sent).
#include "mg_test_main.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <regex>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/plan_tool_loop.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kPlan = "MGL 1\nCOMPOSITION \"Guard check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";
const char* kBadPlan = "MGL 1\nCOMPOSITION \"Guard check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                       "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                       "TRACK MEL { ROLE lead; THEME NOPE }\nTRACK BASS { ENGINE no_such_engine; ROLE bass }\n";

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
// A planted mode passes only when its oracle failed (the fault was caught).
int finish(bool planted, const char* name) {
    if (planted) {
        if (failures == 0) {
            std::printf("FAIL planted %s-planted was not caught\n", name);
            return 1;
        }
        std::printf("system_guard_check: OK planted (%s-planted caught)\n", name);
        return 0;
    }
    if (failures) return 1;
    std::printf("system_guard_check: OK %s\n", name);
    return 0;
}
Json obj() { return Json::object(); }
Json source(const std::string& s) {
    Json j = Json::object();
    j["source"] = Json(s);
    return j;
}
ai::StructuredRequest request(const std::string& what) {
    ai::StructuredRequest r;
    r.model = "qwen/qwen3.8-27b";
    r.system = "You are the harmony specialist. Answer with one JSON object.";
    r.turns = {{"user", what, {}, {}}};
    r.maxTokens = 400;
    return r;
}

struct RoleRun {
    ProviderAnswer answer;
    Provenance prov;
    int sends = 0;
};
RoleRun runRole(const SnapshotPtr& snap, int callsPerTurn, std::vector<ai::StructuredResponse> script, bool setOption = true) {
    auto policy = std::make_shared<RoleToolPolicy>();
    if (setOption) policy->maxCallsPerTurn = callsPerTurn;
    auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
    ai::ScriptedModelProvider provider("qwen-mock", ai::localCompatibleCapabilities(false), std::move(script));
    ProviderBudget b;
    b.maxCalls = 4;
    RoleRun out;
    out.prov.role = "harmony_specialist";
    out.answer = askProvider(provider, request("Improve the harmony."), b, out.prov, s.get());
    out.sends = provider.calls();
    return out;
}

int callsPerTurn(bool planted) {
    mgl::Project p;
    p.plan = *mgl::parseText(kPlan).document;
    p.score = *mgl::compile(p.plan).composition;
    auto created = CompositionState::create(p);
    if (!created.ok()) {
        std::printf("FAIL state\n");
        return 1;
    }
    const auto snap = created.state->current();
    {  // option 1: a two-call turn is refused before any tool of it runs
        const auto r = runRole(snap, 1, {toolUse({{"c1", "song_summary", obj()}, {"c2", "song_summary", obj()}}), endTurn(R"({"done":true})")},
                               !planted);
        check(!r.answer.ok && r.answer.failure.find("tool.too_many_calls") != std::string::npos,
              "option 1: two-call turn refused with tool.too_many_calls (got '" + r.answer.failure + "')");
        check(r.prov.toolCalls == 0, "option 1: no tool of the refused turn ran");
        const Json j = provenanceToJson(r.prov);
        check(j.contains("calls_per_turn") && j["calls_per_turn"].asInt() == 1, "option 1: the role record names calls_per_turn 1");
    }
    {  // option 1: one call per turn runs as usual
        const auto r = runRole(snap, 1, {toolUse({{"c1", "song_summary", obj()}}), endTurn(R"({"done":true})")});
        check(r.answer.ok && r.prov.toolCalls == 1 && r.sends == 2, "option 1: single-call turns run");
    }
    {  // default: both calls run; record unchanged (no calls_per_turn)
        const auto r = runRole(snap, 8, {toolUse({{"c1", "song_summary", obj()}, {"c2", "song_summary", obj()}}), endTurn(R"({"done":true})")},
                               false);
        check(r.answer.ok && r.prov.toolCalls == 2, "default 8: a two-call turn runs both calls");
        check(!provenanceToJson(r.prov).contains("calls_per_turn"), "default 8: the record has no calls_per_turn");
    }
    {  // bounds
        RoleToolPolicy low, high;
        low.maxCallsPerTurn = 0;
        high.maxCallsPerTurn = 99;
        check(low.callsPerTurn() == 1 && high.callsPerTurn() == 8 && RoleToolPolicy{}.callsPerTurn() == 8, "0 -> 1, 99 -> 8, default 8");
    }
    return finish(planted, "calls-per-turn");
}

int planLoop(bool planted) {
    const std::regex message(R"(^line [0-9]+: [a-z0-9_.]+: .+)");
    {  // invalid, then valid, with a third answer ready that must not be requested
        ai::ScriptedModelProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                           {toolUse({{"p1", kPlanCheckTool, source(kBadPlan)}}), toolUse({{"p2", kPlanCheckTool, source(kPlan)}}),
                                            endTurn("done")});
        PlanLoopOptions o;
        o.loop.maxIterations = 4;
        o.stopOnValid = !planted;
        const auto r = runPlanToolLoop(provider, request("Write the plan."), o);
        check(provider.calls() == 2, "exactly 2 requests sent (got " + std::to_string(provider.calls()) + "; loop failure '" +
                                         r.loop.failure.code + "': " + r.loop.failure.message + ")");
        check(r.ok && r.plan == kPlan && r.loop.stoppedByTool, "the loop ends ok with the valid plan");
        check(r.checks.size() == 2 && !r.checks[0].valid && r.checks[1].valid, "two checks: invalid then valid");
        check(!r.checks.empty() && !r.checks[0].messages.empty(), "the invalid check has messages");
        for (const auto& m : r.checks.empty() ? std::vector<std::string>{} : r.checks[0].messages)
            check(std::regex_match(m, message), "message names line and rule: '" + m + "'");
        bool sawTheme = false;
        for (const auto& m : r.checks.empty() ? std::vector<std::string>{} : r.checks[0].messages) sawTheme = sawTheme || m.rfind("line 10:", 0) == 0;
        check(sawTheme, "the unknown theme is reported on line 10");
    }
    {  // never valid: ends at the bound, ok false
        ai::ScriptedModelProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                           {toolUse({{"p1", kPlanCheckTool, source(kBadPlan)}}), toolUse({{"p2", kPlanCheckTool, source(kBadPlan)}})});
        PlanLoopOptions o;
        o.loop.maxIterations = 2;
        const auto r = runPlanToolLoop(provider, request("Write the plan."), o);
        check(!r.ok && r.plan.empty() && provider.calls() == 2 && r.checks.size() == 2, "never valid: bound reached, ok false");
    }
    {  // the tool is strict and read-only
        const auto t = planCheckClientTool();
        check(t.definition.strict && t.definition.name == "plan_check" && t.identity.sideEffect == "read", "plan_check strict, read-only");
    }
    return finish(planted, "plan-loop");
}
}  // namespace

MG_TEST_MAIN_ARGS(system_guard_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "calls-per-turn" || mode == "calls-per-turn-planted") return callsPerTurn(mode != "calls-per-turn");
    if (mode == "plan-loop" || mode == "plan-loop-planted") return planLoop(mode != "plan-loop");
    std::printf("usage: system_guard_check calls-per-turn|calls-per-turn-planted|plan-loop|plan-loop-planted\n");
    return 2;
}
