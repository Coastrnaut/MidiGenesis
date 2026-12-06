// MG-761 (R6-092) core.r6_auto_anytime_curve: every loop run records quality against compute after every iteration
// (0 included) and is checked against state at the end. For frozen-song runs (default and rule policies) and every
// authored mock script: one record per iteration 0..last, evaluations, provider calls, tokens and elapsed seconds never
// decrease, the best-so-far satisfied count and objective never get worse, the last point equals the selected (final)
// revision and its satisfied count, cost is 0 and labelled offline or mock, provider calls equal the mock's calls,
// the state check is ok (not_applicable when nothing was staged); a person's draft edit after the run is reported
// mismatch with both revisions; two runs with the same inputs give identical records.
//   mg_core_tests r6_auto_anytime_curve_check ROOT [EVIDENCE_JSONL]
// mg_core only (Qt-free), offline, 0 USD; writes only the optional evidence file.
#include "mg_test_main.h"

#include "../loop/auto_loop_common.h"
#include "midigenesis/orchestration/autonomy_stop.h"

using namespace autoloop;

namespace {

// 0 when the curve of `r` keeps every MG-761 property.
int curveOk(const LoopRun& r, const std::string& label, int mockCalls) {
    if (r.staged.empty()) {
        CHECK(r.stateCheck && r.stateCheck->status == "not_applicable");
        return 0;
    }
    CHECK(!r.anytime.empty());
    for (std::size_t k = 0; k < r.anytime.size(); ++k) {
        const AnytimeRecord& a = r.anytime[k];
        CHECK(a.iteration == static_cast<int>(k));
        CHECK(a.costMicros == 0 && a.costLabel == r.providerLabel);
        int sat = 0, total = 0;
        for (const auto& [fam, v] : a.families) {
            CHECK(v.first <= v.second);
            sat += v.first;
            total += v.second;
        }
        CHECK(sat == a.bestSatisfied && total == a.hardTotal);
        if (k == 0) continue;
        const AnytimeRecord& b = r.anytime[k - 1];
        CHECK(a.evaluations >= b.evaluations && a.providerCalls >= b.providerCalls && a.elapsedSeconds >= b.elapsedSeconds);
        CHECK(a.inputTokens >= b.inputTokens && a.outputTokens >= b.outputTokens);
        CHECK(a.bestSatisfied >= b.bestSatisfied);
        CHECK(a.objective.satisfied >= b.objective.satisfied);  // the best so far never loses a satisfied hard check
        CHECK(a.objective.satisfied > b.objective.satisfied || a.objective.guardViolations <= b.objective.guardViolations);
        if (a.bestRevision == b.bestRevision) CHECK(a.objective == b.objective);
    }
    const AnytimeRecord& last = r.anytime.back();
    CHECK(last.iteration == r.steps.back().iteration);
    CHECK(last.bestRevision == r.finalRevision && last.bestSatisfied == r.final.satisfiedHard);
    CHECK(last.bestRevision == r.staged.back());
    CHECK(last.evaluations == r.evaluations && last.providerCalls == r.providerRequests);
    if (mockCalls >= 0) CHECK(last.providerCalls == mockCalls);
    CHECK(r.stateCheck && r.stateCheck->status == "ok" && r.stateCheck->stored == r.finalRevision);
    CHECK(r.stateCheck->recheckedSatisfied == r.final.satisfiedHard);
    std::printf("%s: %s, %zu points, best %d/%d, %d evaluations, state %s\n", label.c_str(), r.outcome.c_str(), r.anytime.size(), last.bestSatisfied,
                last.hardTotal, last.evaluations, r.stateCheck->status.c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_anytime_curve_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_anytime_curve_check ROOT [EVIDENCE_JSONL]\n");
        return 2;
    }
    const fs::path root = argv[1];
    std::ofstream evidence;
    if (argc > 2) evidence.open(argv[2], std::ios::binary | std::ios::app);
    auto keep = [&](const std::string& id, const LoopRun& r) {
        if (!evidence) return;
        JsonArray curve;
        for (const auto& a : r.anytime) curve.push_back(a.toJson());
        JsonObject o{{"test", Json("core.r6_auto_anytime_curve")}, {"run", Json(id)}, {"outcome", Json(r.outcome)}, {"anytime", Json(std::move(curve))}};
        if (r.stateCheck) o["state_check"] = r.stateCheck->toJson();
        evidence << Json(std::move(o)).dump() << "\n";
    };
    int runs = 0;

    const auto cases = locatedCases(root, 2);
    CHECK(!cases.empty());
    for (const auto& c : cases) {
        for (int policy = 0; policy < 2; ++policy) {
            std::string first;
            for (int rep = 0; rep < 2; ++rep) {
                World w;
                CHECK(w.ok);
                auto o = frozenOptions(c);
                if (policy == 1) o.located[0].bound = 0;  // never met: the rules stop it (patience or max_iterations)
                RuleStopPolicy rules{StopRules{}};
                if (policy == 1) o.stop = &rules;
                auto run = w.loop->run(w.session, o);
                CHECK(run.ok());
                const std::string label = c.song.id + (policy ? " rules" : " default");
                if (rep == 0) {
                    CHECK(curveOk(run.value(), label, -1) == 0);
                    first = run.value().toJson().dump();
                    keep(label, run.value());
                    ++runs;
                } else {
                    CHECK(run.value().toJson().dump() == first);
                }
            }
        }
    }

    std::vector<fs::path> scripts;
    for (const auto& e : fs::directory_iterator(root / "tests/r6/autonomy/scripts"))
        if (e.path().extension() == ".json") scripts.push_back(e.path());
    std::sort(scripts.begin(), scripts.end());
    CHECK(scripts.size() == 5);
    for (const auto& p : scripts) {
        auto s = mockScriptFromJson(Json::parse(readFile(p)).take()).take();
        std::string first;
        for (int rep = 0; rep < 2; ++rep) {
            World w(s.limits);
            CHECK(w.ok);
            auto mock = s.provider();
            auto run = w.loop->run(w.session, s.options(mock.get()));
            CHECK(run.ok());
            CHECK(run.value().providerLabel == "mock");
            if (rep == 0) {
                CHECK(curveOk(run.value(), s.id, mock->calls()) == 0);
                first = run.value().toJson().dump();
                keep(s.id, run.value());
                ++runs;
            } else {
                CHECK(run.value().toJson().dump() == first);
            }
        }
    }

    {  // planted state mismatch: the person edits the draft after the run
        const LocatedCase& c = cases.front();
        World w;
        CHECK(w.ok);
        auto run = w.loop->run(w.session, frozenOptions(c));
        CHECK(run.ok() && run.value().stateCheck->status == "ok");
        CHECK(checkLoopState(*w.song, "draft-auto", run.value()).take().status == "ok");
        auto person = ws::DocumentBridge::attach(*w.song, "draft-auto").take();
        Composition edited = person.score();
        edited.timeMap.setTempo(0, edited.timeMap.bpmAt(0) + 7.0);
        CHECK(person.edit(std::move(edited), "the person changes the tempo").ok());
        auto sc = checkLoopState(*w.song, "draft-auto", run.value());
        CHECK(sc.ok());
        CHECK(sc.value().status == "mismatch" && sc.value().selected == run.value().finalRevision && sc.value().stored != sc.value().selected);
        std::printf("planted change: state %s (selected %s, stored %s)\n", sc.value().status.c_str(), sc.value().selected.c_str(),
                    sc.value().stored.c_str());
    }
    std::printf("r6_auto_anytime_curve_check: OK (%d runs)\n", runs);
    return 0;
}
