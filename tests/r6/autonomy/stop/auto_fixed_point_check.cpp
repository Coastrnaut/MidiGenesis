// MG-2715 (R8-442, extends MG-761): the opt-in fixed_point and revision_cap stop rules and the fresh-samples phase of
// the MG-758 loop (specs/2715-mg-2715-extends-mg-761-stop-rules-and-anytime-quality-curve-privacy).
//   mg_core_tests auto_fixed_point_check ac01|ac02|ac03 ROOT
// ac01: a repair that returns an already evaluated song stops the run with fixed_point at that iteration, with no
//       further repair evaluation; without the rule the run goes on (MG-761 behaviour).
// ac02: revision_cap 3 stops the repair phase after three rounds; fresh samples spend the rest of the evaluation budget at
//       seeds run seed + k; the kept song is the best of the run (ties earliest), staged once more when it is a sample.
// ac03: outcome, iteration count, stop step and last anytime record agree for fixed_point, revision_cap and a fresh end
//       (a planted mismatch is rejected); the mock scripts and a default run replay unchanged, with no new JSON field.
// mg_core only (Qt-free), offline, 0 USD; the mock scripts' provider is the scripted mock.
#include "mg_test_main.h"

#include <atomic>
#include <set>

#include "../loop/auto_loop_common.h"
#include "midigenesis/orchestration/autonomy_stop.h"

using namespace autoloop;

namespace {

int stopIteration(const LoopRun& r) { return r.steps.back().iteration; }

int count(const LoopRun& r, const std::string& kind, int iteration = -1) {
    int n = 0;
    for (const auto& s : r.steps)
        if (s.kind == kind && (iteration < 0 || s.iteration == iteration)) ++n;
    return n;
}

// AC-3: the outcome, the run's counts, the stop step and the last anytime record tell the same story. Returns the
// first disagreement ("" when they agree).
std::string alignment(const Json& run) {
    const std::string outcome = run["outcome"].asString();
    const auto& steps = run["steps"].asArray();
    const auto& anytime = run["anytime"].asArray();
    if (steps.empty() || anytime.empty()) return "no steps or no anytime records";
    const Json& stop = steps.back();
    const Json& last = anytime.back();
    if (stop["kind"].asString() != "stop" || stop["reason"].asString() != outcome) return "the stop step does not name the outcome";
    if (stop["iteration"].asInt() != last["iteration"].asInt()) return "the stop step and the last anytime record differ in iteration";
    if (last["evaluations"].asInt() != run["evaluations"].asInt()) return "the last anytime record does not hold the run's evaluations";
    const std::string fresh = run["fresh_outcome"].asString();
    const bool freshRan = last["phase"].asString() == "fresh";
    if (freshRan != !fresh.empty()) return "a fresh phase ran but the run names no fresh end (or the reverse)";
    if (freshRan) {
        if (outcome.size() <= fresh.size() + 1 || outcome.substr(outcome.size() - fresh.size() - 1) != "+" + fresh)
            return "the outcome does not end with the fresh end";
        int samples = 0;
        for (const auto& a : anytime) samples += a["phase"].asString() == "fresh" ? 1 : 0;
        if (last["iteration"].asInt() != run["iterations"].asInt() + samples) return "the fresh records do not follow the repair iterations";
    } else if (outcome == kFixedPointRule || outcome == kRevisionCapRule) {
        if (last["iteration"].asInt() != run["iterations"].asInt()) return "the last record is not the last repair iteration";
    }
    return {};
}

LoopObjective objectiveOf(const Json& o) {
    LoopObjective x;
    x.satisfied = static_cast<int>(o["satisfied"].asInt());
    x.guardViolations = static_cast<int>(o["guard_violations"].asInt());
    x.chebyshev = o["chebyshev"].asDouble();
    return x;
}

}  // namespace

MG_TEST_MAIN_ARGS(auto_fixed_point_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: auto_fixed_point_check ac01|ac02|ac03 ROOT\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path root = argv[2];
    const auto cases = locatedCases(root, 1);
    CHECK(!cases.empty());
    const LocatedCase& c = cases.front();
    auto unmet = [&]() {
        auto o = frozenOptions(c);
        o.located[0].bound = 0;  // never met: the repair phase never ends with satisfied
        return o;
    };
    auto runWith = [&](World& w, LoopOptions o, const StopRules& rules, LoopRun& out) -> int {
        RuleStopPolicy pol{rules};
        o.stop = &pol;
        auto r = w.loop->run(w.session, o);
        if (!r.ok()) std::fprintf(stderr, "run: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
        CHECK(r.ok());
        out = r.value();
        return 0;
    };
    StopRules loose;
    loose.patience = 64;
    loose.maxIterations = 8;
    // The repair of iteration 2 gives back the song of iteration 1's repair: a fixed point.
    auto fixedPointOptions = [&]() {
        auto o = unmet();
        auto first = std::make_shared<std::optional<mgl::Project>>();
        o.candidateHook = [first](mgl::Project& p, int i) {
            if (i == 1) *first = p;
            if (i == 2 && *first) p = **first;
        };
        return o;
    };

    if (mode == "ac01") {
        World w;
        CHECK(w.ok);
        StopRules rules = loose;
        rules.fixedPoint = true;
        LoopRun r;
        CHECK(runWith(w, fixedPointOptions(), rules, r) == 0);
        std::printf("fixed point: outcome %s, stop at %d, iterations %d, evaluations %d\n", r.outcome.c_str(), stopIteration(r), r.iterations,
                    r.evaluations);
        CHECK(r.outcome == "fixed_point");
        CHECK(stopIteration(r) == 2 && r.iterations == 2);
        CHECK(r.evaluations == 3);              // iteration 0 and two repairs; none after the fixed point
        CHECK(count(r, "repair", 3) == 0);
        CHECK(r.stateCheck && r.stateCheck->status == "ok");
        CHECK(r.mainBefore == r.mainAfter);
        // Without the rule (MG-761 behaviour) the same run goes past the fixed point.
        World w2;
        CHECK(w2.ok);
        LoopRun r2;
        CHECK(runWith(w2, fixedPointOptions(), loose, r2) == 0);
        CHECK(r2.outcome != "fixed_point" && r2.iterations > 2);
        // A run that keeps changing its song never stops with fixed_point.
        World w3;
        CHECK(w3.ok);
        StopRules capped = rules;
        capped.maxIterations = 4;
        LoopRun r3;
        CHECK(runWith(w3, unmet(), capped, r3) == 0);
        CHECK(r3.outcome == "max_iterations");
        // Invalid settings are refused before the run.
        StopRules bad = loose;
        bad.revisionCap = 9;  // above max_iterations 8
        CHECK(validateStopRules(bad).has_value());
        bad.revisionCap = 0;
        CHECK(validateStopRules(bad).has_value());
        bad = loose;
        bad.freshSamples = true;  // no evaluation budget
        CHECK(validateStopRules(bad).has_value());
        bad.evaluationBudget = 5;
        CHECK(!validateStopRules(bad).has_value());
        std::printf("auto_fixed_point_check ac01: OK\n");
        return 0;
    }

    if (mode == "ac02") {
        {  // the cap alone
            World w;
            CHECK(w.ok);
            StopRules rules = loose;
            rules.revisionCap = 3;
            LoopRun r;
            CHECK(runWith(w, unmet(), rules, r) == 0);
            std::printf("cap: outcome %s, iterations %d, evaluations %d\n", r.outcome.c_str(), r.iterations, r.evaluations);
            CHECK(r.outcome == "revision_cap" && r.iterations == 3 && stopIteration(r) == 3);
            CHECK(count(r, "repair") == 3);
        }
        {  // the cap, then fresh samples spend the budget
            World w;
            CHECK(w.ok);
            StopRules rules = loose;
            rules.revisionCap = 3;
            rules.freshSamples = true;
            rules.evaluationBudget = 7;
            LoopRun r;
            CHECK(runWith(w, unmet(), rules, r) == 0);
            std::printf("fresh: outcome %s, fresh %s, evaluations %d\n", r.outcome.c_str(), r.freshOutcome.c_str(), r.evaluations);
            CHECK(r.outcome == "revision_cap+budget_evaluations" && r.freshOutcome == "budget_evaluations");
            CHECK(r.evaluations == 7);
            CHECK(count(r, "fresh") == 3);
            std::vector<std::uint64_t> seeds;
            for (const auto& s : r.steps)
                if (s.kind == "fresh") seeds.push_back(s.seed);
            CHECK((seeds == std::vector<std::uint64_t>{5, 6, 7}));  // T016: run seed 1 + last repair iteration 3 + k
            {  // SC-005: no two evaluated songs share a seed (iteration 0, the repair rounds and the fresh samples)
                std::set<std::uint64_t> used{1};
                for (const auto& s : r.steps)
                    if (s.kind == "repair" || s.kind == "fresh") CHECK(used.insert(s.seed).second);
                CHECK(used.size() == 7);
            }
            int freshRecords = 0;
            for (const auto& a : r.anytime) freshRecords += a.phase == "fresh" ? 1 : 0;
            CHECK(freshRecords == 3);
            CHECK(r.providerRequests == 0);
        }
        {  // the person's cancel ends the fresh phase before its first sample; the best song so far is kept
            World w;
            CHECK(w.ok);
            std::atomic<bool> cancel{false};
            auto o = unmet();
            o.candidateHook = [&cancel](mgl::Project&, int i) {
                if (i == 2) cancel = true;
            };
            StopRules rules = loose;
            rules.revisionCap = 2;
            rules.freshSamples = true;
            rules.evaluationBudget = 7;
            rules.cancel = &cancel;
            LoopRun r;
            CHECK(runWith(w, o, rules, r) == 0);
            std::printf("cancel: outcome %s, evaluations %d\n", r.outcome.c_str(), r.evaluations);
            CHECK(r.outcome == "revision_cap+cancelled" && r.freshOutcome == "cancelled");
            CHECK(count(r, "fresh") == 0 && r.evaluations == 3);
            CHECK(r.stateCheck && r.stateCheck->status == "ok");
        }
        {  // MG-2715 T014: the seconds budget ends the fresh phase; the limit is the elapsed time of the first fresh record
            // of an unbounded run, so the repair phase still ends with revision_cap and fewer than all fresh samples run
            StopRules rules = loose;
            rules.revisionCap = 2;
            rules.freshSamples = true;
            rules.evaluationBudget = 7;
            World w0;
            CHECK(w0.ok);
            LoopRun r0;
            CHECK(runWith(w0, unmet(), rules, r0) == 0);
            CHECK(r0.outcome == "revision_cap+budget_evaluations" && r0.anytime.size() >= 5);
            const std::int64_t limit = r0.anytime[3].elapsedSeconds;  // records 0-2: repair; 3: the first fresh sample
            CHECK(r0.anytime[2].elapsedSeconds < limit);
            World w(AutonomyLimits{10, limit, 0});
            CHECK(w.ok);
            LoopRun r;
            CHECK(runWith(w, unmet(), rules, r) == 0);
            std::printf("seconds: limit %lld, outcome %s, fresh samples %d, evaluations %d\n", static_cast<long long>(limit), r.outcome.c_str(),
                        count(r, "fresh"), r.evaluations);
            CHECK(r.outcome == "revision_cap+budget_seconds" && r.freshOutcome == "budget_seconds");
            CHECK(count(r, "fresh") < 4 && r.evaluations < 7);
            CHECK(r.stateCheck && r.stateCheck->status == "ok");
        }
        {  // the best song of the run is kept, not the last sample (search the run seed where the two differ)
            bool found = false;
            for (std::uint64_t seed = 1; seed <= 8 && !found; ++seed) {
                World w;
                CHECK(w.ok);
                auto o = unmet();
                o.seed = seed;
                o.candidateHook = [](mgl::Project& p, int) { p.score.timeMap.setTempo(0, 200.0); };  // every repair refused
                StopRules rules = loose;
                rules.revisionCap = 1;
                rules.freshSamples = true;
                rules.evaluationBudget = 8;
                LoopRun r;
                CHECK(runWith(w, o, rules, r) == 0);
                CHECK(r.evaluations == 8);
                // the best of every evaluated song: iteration 0 (the repair was refused) and the fresh samples
                const Json j = r.toJson();
                LoopObjective best = objectiveOf(j["anytime"].asArray().front()["objective"]);
                std::string bestRevision = j["anytime"].asArray().front()["best_revision"].asString();
                std::size_t bestAt = 0, lastFresh = 0;
                const auto& steps = j["steps"].asArray();
                std::vector<std::pair<LoopObjective, std::string>> samples;
                for (const auto& a : j["anytime"].asArray())
                    if (a["phase"].asString() == "fresh") samples.push_back({objectiveOf(a["objective"]), ""});
                std::size_t k = 0;
                for (const auto& s : steps)
                    if (s["kind"].asString() == "fresh" && k < samples.size()) samples[k++].second = s["revision_out"].asString();
                for (std::size_t i = 0; i < samples.size(); ++i) {
                    lastFresh = i + 1;
                    if (improves(samples[i].first, best, 0.0)) {
                        best = samples[i].first;
                        bestRevision = samples[i].second;
                        bestAt = i + 1;
                    }
                }
                CHECK(loopObjective(r.final) == best);
                CHECK(r.finalRevision == bestRevision);
                CHECK(r.stateCheck && r.stateCheck->status == "ok");
                CHECK(w.draftRevision() == bestRevision);
                if (bestAt > 0 && bestAt < lastFresh) {
                    found = true;
                    CHECK(count(r, "select", stopIteration(r)) == 1);  // the sample is staged once more
                    std::printf("best kept: seed %llu, sample %zu of %zu is the best and is kept\n", static_cast<unsigned long long>(seed), bestAt,
                                lastFresh);
                }
            }
            CHECK(found);
        }
        {  // T015 (FR-004, SC-003): a repair candidate the selection refused is kept when it is the run's best by the MG-761
            // objective. The selector refuses every candidate and records each one it saw (they passed the recheck and
            // the recurrence guard) together with the draft song; search the run seed where a candidate beats iteration 0.
            struct RefuseAll : CandidateSelector {
                std::vector<LoopEvaluation> seen;
                std::string name() const override { return "refuse_all"; }
                int select(const LoopCandidate& current, const std::vector<LoopCandidate>& pool, std::string& reason) override {
                    if (seen.empty()) seen.push_back(current.evaluation);
                    for (const auto& c : pool) seen.push_back(c.evaluation);
                    reason = "not_better";
                    return -1;
                }
            };
            bool found = false;
            for (std::uint64_t seed = 1; seed <= 8 && !found; ++seed) {
                World w;
                CHECK(w.ok);
                RefuseAll sel;
                auto o = unmet();
                o.seed = seed;
                o.selector = &sel;
                StopRules rules = loose;
                rules.revisionCap = 4;
                LoopRun r;
                CHECK(runWith(w, o, rules, r) == 0);
                CHECK(r.outcome == "revision_cap");
                if (sel.seen.size() < 2) continue;
                std::size_t bestAt = 0;
                for (std::size_t i = 1; i < sel.seen.size(); ++i)
                    if (improves(loopObjective(sel.seen[i]), loopObjective(sel.seen[bestAt]), 0.0)) bestAt = i;
                CHECK(loopObjective(r.final) == loopObjective(sel.seen[bestAt]));
                CHECK(r.finalRevision == sel.seen[bestAt].revision);
                CHECK(w.draftRevision() == sel.seen[bestAt].revision);
                CHECK(r.stateCheck && r.stateCheck->status == "ok");
                CHECK(r.mainBefore == r.mainAfter);
                if (bestAt > 0) {
                    found = true;
                    // The stop's iteration has two: the selector's refusal of its candidate, then the best staged once more.
                    CHECK(count(r, "select", stopIteration(r)) == 2);
                    const auto& kept = r.steps[r.steps.size() - 3];  // before its stage step and the stop
                    std::printf("step kinds at the end: %s, %s, %s\n", kept.kind.c_str(), r.steps[r.steps.size() - 2].kind.c_str(), r.steps.back().kind.c_str());
                    CHECK(kept.kind == "select" && kept.reason.rfind("best objective of the run (", 0) == 0 && kept.revisionOut == r.finalRevision);
                    std::printf("refused best kept: seed %llu, candidate %zu of %zu is the best and is kept\n",
                                static_cast<unsigned long long>(seed), bestAt, sel.seen.size() - 1);
                }
            }
            CHECK(found);
        }
        std::printf("auto_fixed_point_check ac02: OK\n");
        return 0;
    }

    if (mode == "ac03") {
        std::vector<Json> runs;
        {
            World w;
            CHECK(w.ok);
            StopRules rules = loose;
            rules.fixedPoint = true;
            LoopRun r;
            CHECK(runWith(w, fixedPointOptions(), rules, r) == 0);
            CHECK(r.outcome == "fixed_point");
            runs.push_back(r.toJson());
        }
        {
            World w;
            CHECK(w.ok);
            StopRules rules = loose;
            rules.revisionCap = 2;
            LoopRun r;
            CHECK(runWith(w, unmet(), rules, r) == 0);
            CHECK(r.outcome == "revision_cap");
            runs.push_back(r.toJson());
        }
        {
            World w;
            CHECK(w.ok);
            StopRules rules = loose;
            rules.fixedPoint = true;
            rules.freshSamples = true;
            rules.evaluationBudget = 6;
            LoopRun r;
            CHECK(runWith(w, fixedPointOptions(), rules, r) == 0);
            CHECK(r.outcome == "fixed_point+budget_evaluations" || r.outcome == "fixed_point+satisfied");
            runs.push_back(r.toJson());
        }
        for (const auto& j : runs) {
            const std::string why = alignment(j);
            if (!why.empty()) std::fprintf(stderr, "%s: %s\n", j["outcome"].asString().c_str(), why.c_str());
            CHECK(why.empty());
            for (const auto& a : j["anytime"].asArray()) CHECK(a["phase"].isString());  // a new option is on: every record has its phase
        }
        // Planted: the outcome names the fresh end alone after a fixed_point stop (R-e).
        Json planted = runs.back();
        planted["outcome"] = planted["fresh_outcome"];
        planted["steps"].mutArray().back()["reason"] = planted["fresh_outcome"];
        CHECK(!alignment(planted).empty());
        std::printf("planted outcome without its repair rule: rejected (%s)\n", alignment(planted).c_str());
        // Defaults unchanged (R-f): no new field in a default run, and every mock script replays as recorded.
        {
            World w;
            CHECK(w.ok);
            StopRules rules = loose;
            rules.maxIterations = 3;
            LoopRun r;
            CHECK(runWith(w, unmet(), rules, r) == 0);
            CHECK(r.outcome == "max_iterations" && r.iterations == 3);
            const std::string text = r.toJson().dump();
            CHECK(text.find("\"phase\"") == std::string::npos && text.find("fresh_outcome") == std::string::npos);
            CHECK(count(r, "fresh") == 0);
        }
        int scripts = 0;
        for (const auto& e : fs::directory_iterator(root / "tests/r6/autonomy/scripts")) {
            if (e.path().extension() != ".json") continue;
            auto j = Json::parse(readFile(e.path()));
            CHECK(j.ok());
            auto s = mockScriptFromJson(j.value());
            CHECK(s.ok());
            if (s.value().expectOutcome.empty()) continue;
            World w(s.value().limits);
            CHECK(w.ok);
            auto mock = s.value().provider();
            auto r = w.loop->run(w.session, s.value().options(mock.get()));
            CHECK(r.ok());
            if (r.value().outcome != s.value().expectOutcome || r.value().sequence() != s.value().expectSteps)
                std::fprintf(stderr, "script %s replays differently\n", e.path().filename().string().c_str());
            CHECK(r.value().outcome == s.value().expectOutcome && r.value().sequence() == s.value().expectSteps);
            ++scripts;
        }
        CHECK(scripts > 0);
        std::printf("auto_fixed_point_check ac03: OK (%d mock scripts unchanged)\n", scripts);
        return 0;
    }
    std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
    return 2;
}
