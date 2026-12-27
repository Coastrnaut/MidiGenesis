// MG-1958 ai.loop_refused_limit_counts: every autonomy loop run records its refused and limit-stop counts and the brief
// it was run for; counts are summed per brief; the repeat-fail stop is a named rule that is off unless a run sets it.
// The loop keeps its existing iteration bound (maxIterations). Authored mock scripts (breaking_repair: every repair
// refused by the re-check; regressing_repair: every candidate not better) and a frozen plan item 004 song offline.
// Planted faults: a counter that counts a not-better selection as refused, and a rule policy with repeat-fail on by
// default; both disagree with the real behaviour and are reported caught. Records only: no claim that a stop or a
// compact plan improves songs. Spec: specs/1958-mg-1958-mgl-plan-and-diagnostics-system-create-part-1-of-2.
//   mg_core_tests loop_counts_check ROOT
// mg_core only (Qt-free), offline, 0 USD.
#include "mg_test_main.h"

#include <set>

#include "../loop/auto_loop_common.h"
#include "midigenesis/orchestration/autonomy_stop.h"

using namespace autoloop;

namespace {

MockScript script(const fs::path& root, const char* name) {
    return mockScriptFromJson(Json::parse(readFile(root / "tests/r6/autonomy/scripts" / name)).take()).take();
}

// Runs `s` in a fresh world with `policy` (null: the loop's default policy) and the brief id `brief`.
bool runScript(const MockScript& s, StopPolicy* policy, const std::string& brief, LoopRun& out, int maxIterations = 0) {
    World w(s.limits);
    if (!w.ok) return false;
    auto mock = s.provider();
    LoopOptions o = s.options(mock.get());
    o.stop = policy;
    o.briefId = brief;
    if (maxIterations > 0) o.maxIterations = maxIterations;
    auto r = w.loop->run(w.session, o);
    if (!r.ok()) {
        std::fprintf(stderr, "run %s: %s %s\n", s.id.c_str(), r.error().code.c_str(), r.error().message.c_str());
        return false;
    }
    out = r.value();
    return true;
}

// The refused count read from the steps, as the contract defines it.
int refusedFromSteps(const LoopRun& r) {
    std::set<int> at;
    for (const auto& st : r.steps)
        if (st.iteration >= 1 && (st.kind == "repair" || st.kind == "recheck") && !st.code.empty()) at.insert(st.iteration);
    return static_cast<int>(at.size());
}
// Planted fault 1: a not-better selection counted as refused.
int plantedRefused(const LoopRun& r) {
    std::set<int> at;
    for (const auto& st : r.steps)
        if (st.iteration >= 1 && (st.kind == "repair" || st.kind == "recheck" || st.kind == "select") && !st.code.empty()) at.insert(st.iteration);
    return static_cast<int>(at.size());
}
// Planted fault 2: repeat-fail on by default (2 when the run did not set it).
class PlantedDefaultOn : public RuleStopPolicy {
public:
    explicit PlantedDefaultOn(StopRules r) : RuleStopPolicy(withDefault(r)) {}

private:
    static StopRules withDefault(StopRules r) {
        if (!r.repeatFail) r.repeatFail = 2;
        return r;
    }
};

int stopIteration(const LoopRun& r) { return r.steps.back().iteration; }

}  // namespace

MG_TEST_MAIN_ARGS(loop_counts_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: loop_counts_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    int caught = 0;
    const MockScript breaking = script(root, "breaking_repair.json");
    const MockScript regressing = script(root, "regressing_repair.json");

    // ---- US1: refused and limit-stop counts per run ----
    LoopRun rb, rr;
    CHECK(runScript(breaking, nullptr, "brief-A", rb));
    CHECK(rb.outcome == "max_iterations" && rb.sequence() == breaking.expectSteps);  // the existing bound, unchanged
    CHECK(rb.counts.briefId == "brief-A" && rb.counts.refused == 2 && rb.counts.refused == refusedFromSteps(rb));
    CHECK(rb.counts.limitStop == 1 && rb.counts.repeatFailStop == 0 && !rb.counts.repeatFail);
    CHECK(runScript(regressing, nullptr, "brief-B", rr));
    CHECK(rr.outcome == "max_iterations" && rr.sequence() == regressing.expectSteps);
    int notBetter = 0;
    for (const auto& st : rr.steps)
        if (st.kind == "select" && st.code == "not_better") ++notBetter;
    CHECK(notBetter == 2);
    CHECK(rr.counts.refused == 0 && rr.counts.limitStop == 1);  // not better is not refused
    if (plantedRefused(rr) != rr.counts.refused) ++caught;       // planted fault 1 disagrees
    {
        const Json j = rb.toJson()["counts"];
        CHECK(j["brief"].asString() == "brief-A" && j["refused"].asInt() == 2 && j["limit_stop"].asInt() == 1);
        CHECK(j["repeat_fail_stop"].asInt() == 0 && j["repeat_fail"].isNull());
    }
    {  // a run satisfied at once: no repair, no limit stop
        const MockScript good = script(root, "good_plan.json");
        LoopRun rg;
        CHECK(runScript(good, nullptr, "brief-A", rg));
        CHECK(rg.counts.refused == 0 && rg.counts.limitStop == (isLimitStopOutcome(rg.outcome) ? 1 : 0) && rg.counts.repeatFailStop == 0);
        CHECK(rg.counts.refused == refusedFromSteps(rg));
    }
    CHECK(isLimitStopOutcome("budget_evaluations") && isLimitStopOutcome("budget_cost") && !isLimitStopOutcome("satisfied") &&
          !isLimitStopOutcome("patience") && !isLimitStopOutcome("repeat_fail"));

    // ---- US1: sums per brief ----
    {
        LoopRun rb2;
        CHECK(runScript(breaking, nullptr, "brief-A", rb2));
        const auto sums = sumLoopCountsByBrief({rb, rr, rb2});
        CHECK(sums.size() == 2);
        CHECK(sums[0].briefId == "brief-A" && sums[0].runs == 2 && sums[0].refused == 4 && sums[0].limitStops == 2 && sums[0].repeatFailStops == 0);
        CHECK(sums[1].briefId == "brief-B" && sums[1].runs == 1 && sums[1].refused == 0 && sums[1].limitStops == 1);
        CHECK(sums[0].toJson()["limit_stops"].asInt() == 2);
        CHECK(sumLoopCountsByBrief({}).empty());
    }

    // ---- US2: repeat-fail is off unless set ----
    StopRules loose;
    loose.patience = 64;
    loose.maxIterations = 3;
    {
        RuleStopPolicy off{loose};  // repeat_fail unset
        LoopRun r;
        CHECK(runScript(regressing, &off, "brief-B", r, 3));
        CHECK(r.outcome != "repeat_fail" && r.iterations == 3 && !r.counts.repeatFail && r.counts.repeatFailStop == 0);
        StopRules on = loose;
        on.repeatFail = 2;
        RuleStopPolicy pol{on};
        LoopRun ron;
        CHECK(runScript(regressing, &pol, "brief-B", ron, 3));
        std::printf("regressing: off %s after %d, repeat_fail 2: %s after %d\n", r.outcome.c_str(), r.iterations, ron.outcome.c_str(), ron.iterations);
        CHECK(ron.outcome == "repeat_fail" && stopIteration(ron) == 2 && ron.iterations == 2);
        CHECK(ron.counts.repeatFailStop == 1 && ron.counts.repeatFail && *ron.counts.repeatFail == 2 && ron.counts.limitStop == 0);
        CHECK(ron.toJson()["counts"]["repeat_fail"].asInt() == 2);
        PlantedDefaultOn planted{loose};
        LoopRun rp;
        CHECK(runScript(regressing, &planted, "brief-B", rp, 3));
        if (rp.outcome != r.outcome || rp.sequence() != r.sequence()) ++caught;  // planted fault 2 changes the off run
        // the rule is checked last: the bound wins when both hold
        StopRules tight = on;
        tight.maxIterations = 2;
        RuleStopPolicy both{tight};
        LoopRun rt;
        CHECK(runScript(regressing, &both, "brief-B", rt, 2));
        CHECK(rt.outcome == "max_iterations" && rt.counts.limitStop == 1 && rt.counts.repeatFailStop == 0);
    }
    {  // the option range 2..64, refused before the run
        StopRules bad;
        bad.repeatFail = 1;
        CHECK(validateStopRules(bad).has_value());
        bad.repeatFail = 65;
        CHECK(validateStopRules(bad).has_value());
        bad.repeatFail = 64;
        CHECK(!validateStopRules(bad).has_value());
        World w(regressing.limits);
        CHECK(w.ok);
        bad.repeatFail = 1;
        RuleStopPolicy pol{bad};
        auto mock = regressing.provider();
        LoopOptions o = regressing.options(mock.get());
        o.stop = &pol;
        auto r = w.loop->run(w.session, o);
        CHECK(!r.ok() && r.error().code == "orch.auto.loop.options" && mock->calls() == 0);
    }
    {  // offline on a frozen song: every candidate breaks the satisfied tempo, the same fault fails 3 times in a row
        const auto cases = locatedCases(root, 1);
        CHECK(!cases.empty());
        auto o = frozenOptions(cases.front());
        o.located[0].bound = 0;  // never met
        o.candidateHook = [](mgl::Project& p, int) { p.score.timeMap.setTempo(0, 200.0); };
        o.briefId = "frozen";
        StopRules rules;
        rules.patience = 64;
        rules.maxIterations = 8;
        rules.repeatFail = 3;
        RuleStopPolicy pol{rules};
        o.stop = &pol;
        World w;
        CHECK(w.ok);
        auto r = w.loop->run(w.session, o);
        CHECK(r.ok());
        std::printf("frozen: %s after %d, refused %d\n", r.value().outcome.c_str(), r.value().iterations, r.value().counts.refused);
        CHECK(r.value().outcome == "repeat_fail" && r.value().iterations == 3 && r.value().counts.refused == 3);
        CHECK(r.value().counts.refused == refusedFromSteps(r.value()) && r.value().counts.briefId == "frozen");
    }

    CHECK(caught == 2);
    std::printf("loop_counts_check: OK (planted faults caught: %d of 2)\n", caught);
    return 0;
}
