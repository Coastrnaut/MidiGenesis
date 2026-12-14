// MG-761 (R6-092) core.r6_auto_stop_rules: every stop rule (satisfied, budget_requests, budget_seconds, budget_cost,
// budget_evaluations, patience, max_iterations, cancelled) stops a scripted run at the predicted iteration and names
// itself. Part A drives the rule policy with scripted progress sequences (all 8 rules, the margin, rule ties). Part B
// runs the MG-758 loop with the rule policy on a frozen plan item 004 song and on an authored mock script: satisfied,
// budget_requests, budget_seconds, budget_evaluations, patience, max_iterations and cancelled each stop the loop at the
// iteration predicted from the run's own anytime records; budget_cost cannot be reached offline (mock and offline
// cost 0), so it is covered by part A only. Invalid rule settings are refused with orch.auto.loop.options.
//   mg_core_tests r6_auto_stop_rules_check ROOT
// mg_core only (Qt-free), offline, 0 USD.
#include "mg_test_main.h"

#include <atomic>
#include <cmath>
#include <limits>

#include "../loop/auto_loop_common.h"
#include "midigenesis/orchestration/autonomy_stop.h"

using namespace autoloop;

namespace {

// A scripted evaluation: `sat` of `total` hard checks satisfied, each failed check at distance `dist`.
LoopEvaluation ev(int sat, int total, double dist = 1.0, bool guard = false) {
    LoopEvaluation e;
    for (int k = 0; k < total; ++k) {
        LoopCheck c;
        c.id = "located." + std::string(k < 10 ? "0" : "") + std::to_string(k);
        c.family = "located";
        c.satisfied = k < sat;
        c.distance = c.satisfied ? 0.0 : dist;
        e.checks.push_back(c);
    }
    e.satisfiedHard = sat;
    e.hardTotal = total;
    e.guardFlagged = guard;
    return e;
}

struct Script {
    std::vector<LoopEvaluation> best;  // best after iteration i-1, for calls i = 1..n
    std::function<void(LoopProgress&, int i)> fill;
};

// Runs the policy over the script; returns the call index i whose rule fired (0 when none) and the rule.
std::pair<int, std::string> drive(RuleStopPolicy& policy, const Script& s) {
    for (int i = 1; i <= static_cast<int>(s.best.size()); ++i) {
        LoopProgress p;
        p.iteration = i;
        p.evaluations = i;
        p.best = &s.best[static_cast<std::size_t>(i - 1)];
        if (s.fill) s.fill(p, i);
        if (auto r = policy.stop(p)) return {i, *r};
    }
    return {0, ""};
}

std::vector<LoopEvaluation> flat(int n, int sat = 1, int total = 3) { return std::vector<LoopEvaluation>(static_cast<std::size_t>(n), ev(sat, total)); }

int stopIteration(const LoopRun& r) { return r.steps.back().iteration; }

// The stop iteration predicted from a run's anytime records: the first record satisfying `holds`.
int predicted(const LoopRun& r, const std::function<bool(const AnytimeRecord&)>& holds) {
    for (const auto& a : r.anytime)
        if (holds(a)) return a.iteration;
    return -1;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_stop_rules_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_stop_rules_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    auto report = [](const char* part, const std::string& rule, int predictedAt, int actualAt, const std::string& got) {
        std::printf("%s %-18s predicted %d actual %d (%s)\n", part, rule.c_str(), predictedAt, actualAt, got.c_str());
        return predictedAt == actualAt && got == rule;
    };

    // ---------------- part A: the policy on scripted progress ----------------
    {
        RuleStopPolicy pol{StopRules{}};
        auto b = flat(5, 2);
        b[1] = ev(3, 3);
        auto [at, rule] = drive(pol, Script{b, {}});
        CHECK(report("A", "satisfied", 2, at, rule));
    }
    {
        StopRules r;
        r.patience = 100;
        RuleStopPolicy pol{r};
        Script s{flat(8), [](LoopProgress& p, int i) {
                     p.providerRepairs = true;
                     p.providerRequests = i;  // the plan request plus one repair per iteration so far
                     p.usage = AutonomyUsage{0, 0, 0, AutonomyStop::None};
                     p.limits = AutonomyLimits{3, 3600, 0};
                 }};
        auto [at, rule] = drive(pol, s);
        CHECK(report("A", "budget_requests", 3, at, rule));
        // an offline run (no provider repairs) is never stopped by the request limit
        RuleStopPolicy offline{r};
        Script s2{flat(5), [](LoopProgress& p, int i) {
                      p.providerRequests = i;
                      p.usage = AutonomyUsage{};
                      p.limits = AutonomyLimits{1, 3600, 0};
                  }};
        CHECK(drive(offline, s2).first == 0);
    }
    {
        StopRules r;
        r.patience = 100;
        RuleStopPolicy pol{r};
        Script s{flat(8), [](LoopProgress& p, int i) {
                     p.usage = AutonomyUsage{0, 0, 4 * i, AutonomyStop::None};
                     p.limits = AutonomyLimits{10, 10, 0};
                 }};
        auto [at, rule] = drive(pol, s);
        CHECK(report("A", "budget_seconds", 3, at, rule));
    }
    {
        StopRules r;
        r.patience = 100;
        RuleStopPolicy pol{r};
        Script s{flat(8), [](LoopProgress& p, int i) {
                     p.usage = AutonomyUsage{0, 60 * (i - 1), 0, AutonomyStop::None};
                     p.limits = AutonomyLimits{10, 3600, 100};
                 }};
        auto [at, rule] = drive(pol, s);
        CHECK(report("A", "budget_cost", 3, at, rule));  // 0, 60, 120 > 100
        StopRules off = r;
        off.sessionBudget = false;
        RuleStopPolicy noBudget{off};
        CHECK(drive(noBudget, s).first == 0);
    }
    {
        StopRules r;
        r.patience = 100;
        r.evaluationBudget = 4;
        RuleStopPolicy pol{r};
        auto [at, rule] = drive(pol, Script{flat(8), {}});
        CHECK(report("A", "budget_evaluations", 4, at, rule));
    }
    {
        RuleStopPolicy pol{StopRules{}};  // patience 2, margin 0.01
        auto b = flat(8, 1, 3);
        b[1] = ev(1, 3, 0.5);    // iteration 1 improves (smaller shortfall)
        b[2] = ev(1, 3, 0.499);  // iteration 2: lower by less than the margin, no improvement
        b[3] = ev(1, 3, 0.499);
        b[4] = ev(1, 3, 0.499);
        auto [at, rule] = drive(pol, Script{b, {}});
        CHECK(report("A", "patience", 4, at, rule));  // last improvement 1, (4-1)-1 = 2
        CHECK(pol.lastImprovement() == 1);
        // more satisfied always improves; fewer guard violations improve at equal satisfaction
        CHECK(improves(loopObjective(ev(2, 3)), loopObjective(ev(1, 3, 0.0001)), 0.01));
        CHECK(improves(loopObjective(ev(1, 3)), loopObjective(ev(1, 3, 1.0, true)), 0.01));
        CHECK(!improves(loopObjective(ev(1, 3)), loopObjective(ev(1, 3)), 0.0));  // a tie is no improvement
    }
    {
        StopRules r;
        r.patience = 100;
        r.maxIterations = 3;
        RuleStopPolicy pol{r};
        auto [at, rule] = drive(pol, Script{flat(8), {}});
        CHECK(report("A", "max_iterations", 4, at, rule));
    }
    {
        std::atomic<bool> cancel{false};
        StopRules r;
        r.patience = 100;
        r.cancel = &cancel;
        RuleStopPolicy pol{r};
        Script s{flat(8), [&](LoopProgress&, int i) {
                     if (i == 3) cancel = true;
                 }};
        auto [at, rule] = drive(pol, s);
        CHECK(report("A", "cancelled", 3, at, rule));
    }
    {  // ties: the earlier rule in the fixed order is named
        StopRules r;
        r.maxIterations = 1;
        r.evaluationBudget = 1;
        RuleStopPolicy pol{r};
        auto b = flat(3, 3);
        CHECK(drive(pol, Script{b, {}}).second == "satisfied");
        RuleStopPolicy pol2{r};
        CHECK(drive(pol2, Script{flat(3), {}}).second == "budget_evaluations");
        StopRules r3;
        r3.patience = 1;
        r3.maxIterations = 1;
        RuleStopPolicy pol3{r3};
        CHECK(drive(pol3, Script{flat(3), {}}) == std::make_pair(2, std::string("patience")));
    }
    {  // invalid settings
        StopRules bad;
        bad.patience = 0;
        CHECK(validateStopRules(bad).has_value());
        bad = {};
        bad.margin = -0.1;
        CHECK(validateStopRules(bad).has_value());
        bad.margin = std::numeric_limits<double>::quiet_NaN();
        CHECK(validateStopRules(bad).has_value());
        bad = {};
        bad.maxIterations = 65;
        CHECK(validateStopRules(bad).has_value());
        bad = {};
        bad.evaluationBudget = 0;
        CHECK(validateStopRules(bad).has_value());
        CHECK(!validateStopRules(StopRules{}).has_value());
    }

    // ---------------- part B: the loop with the rule policy ----------------
    const auto cases = locatedCases(root, 1);
    CHECK(!cases.empty());
    const LocatedCase& c = cases.front();
    auto runWith = [&](World& w, LoopOptions o, StopRules rules, LoopRun& out) -> int {
        RuleStopPolicy pol{rules};
        o.stop = &pol;
        auto r = w.loop->run(w.session, o);
        if (!r.ok()) std::fprintf(stderr, "run: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
        CHECK(r.ok());
        out = r.value();
        CHECK(out.stopPolicy == "rules");
        return 0;
    };
    StopRules loose;
    loose.patience = 64;
    loose.maxIterations = 8;
    {  // satisfied: the located constraint is met after the first repair
        World w;
        CHECK(w.ok);
        LoopRun r;
        CHECK(runWith(w, frozenOptions(c), StopRules{}, r) == 0);
        CHECK(report("B", "satisfied", predicted(r, [](const AnytimeRecord& a) { return a.bestSatisfied == a.hardTotal; }), stopIteration(r), r.outcome));
    }
    auto unmet = [&]() {
        auto o = frozenOptions(c);
        o.located[0].bound = 0;  // never met
        return o;
    };
    {  // max_iterations
        World w;
        CHECK(w.ok);
        StopRules rules = loose;
        rules.maxIterations = 3;
        LoopRun r;
        CHECK(runWith(w, unmet(), rules, r) == 0);
        CHECK(report("B", "max_iterations", 3, stopIteration(r), r.outcome));
        CHECK(r.iterations == 3);
    }
    {  // patience: every candidate breaks the satisfied tempo, nothing improves after iteration 0
        World w;
        CHECK(w.ok);
        auto o = unmet();
        o.candidateHook = [](mgl::Project& p, int) { p.score.timeMap.setTempo(0, 200.0); };
        LoopRun r;
        CHECK(runWith(w, o, StopRules{}, r) == 0);
        CHECK(report("B", "patience", 2, stopIteration(r), r.outcome));
    }
    {  // budget_evaluations
        World w;
        CHECK(w.ok);
        StopRules rules = loose;
        rules.evaluationBudget = 3;
        LoopRun r;
        CHECK(runWith(w, unmet(), rules, r) == 0);
        CHECK(report("B", "budget_evaluations", predicted(r, [](const AnytimeRecord& a) { return a.evaluations >= 3; }), stopIteration(r), r.outcome));
    }
    {  // budget_seconds: the limit is the elapsed time of record 2 of an unbounded run
        World w0;
        CHECK(w0.ok);
        LoopRun r0;
        CHECK(runWith(w0, unmet(), loose, r0) == 0);
        CHECK(r0.anytime.size() >= 3);
        const std::int64_t limit = r0.anytime[2].elapsedSeconds;
        CHECK(r0.anytime[1].elapsedSeconds < limit);
        World w(AutonomyLimits{10, limit, 0});
        CHECK(w.ok);
        LoopRun r;
        CHECK(runWith(w, unmet(), loose, r) == 0);
        CHECK(report("B", "budget_seconds", 2, stopIteration(r), r.outcome));
    }
    {  // cancelled: the person cancels during iteration 1; the iteration finishes and the run stops before iteration 2
        World w;
        CHECK(w.ok);
        std::atomic<bool> cancel{false};
        StopRules rules = loose;
        rules.cancel = &cancel;
        auto o = unmet();
        o.candidateHook = [&](mgl::Project&, int i) {
            if (i == 1) cancel = true;
        };
        LoopRun r;
        CHECK(runWith(w, o, rules, r) == 0);
        CHECK(report("B", "cancelled", 1, stopIteration(r), r.outcome));
    }
    {  // budget_requests: the mock repairs, request limit 2 (plan + one repair)
        auto j = Json::parse(readFile(root / "tests/r6/autonomy/scripts/breaking_repair.json")).take();
        auto s = mockScriptFromJson(j).take();
        World w(AutonomyLimits{2, 3600, 0});
        CHECK(w.ok);
        auto mock = s.provider();
        LoopRun r;
        CHECK(runWith(w, s.options(mock.get()), loose, r) == 0);
        CHECK(report("B", "budget_requests", 1, stopIteration(r), r.outcome));
        CHECK(r.providerRequests == 2 && mock->calls() == 2);
    }
    {  // invalid settings are refused before the run, nothing written
        World w;
        CHECK(w.ok);
        const auto v0 = w.song->history("draft-auto", 1000).take().size();
        StopRules bad;
        bad.patience = 0;
        RuleStopPolicy pol{bad};
        auto o = frozenOptions(c);
        o.stop = &pol;
        auto r = w.loop->run(w.session, o);
        CHECK(!r.ok() && r.error().code == "orch.auto.loop.options");
        CHECK(w.song->history("draft-auto", 1000).take().size() == v0);
    }
    std::printf("r6_auto_stop_rules_check: OK (8 rules scripted, 7 in loop runs)\n");
    return 0;
}
