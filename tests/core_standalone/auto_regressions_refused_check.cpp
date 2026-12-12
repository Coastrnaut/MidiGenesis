// MG-1257 core.auto_regressions_refused: each anytime record counts the candidates of its iteration that the MG-758
// re-check refused for breaking a previously satisfied constraint (code orch.recheck.broken).
//   breaking_repair.json  every repair breaks the satisfied tempo: the refused iterations record 1, iteration 0 records 0.
//   regressing_repair.json the repair is refused by selection (not_better), not by the re-check: every record is 0.
//   planted failure: the MG-761 record without the key fails the "count present and equal to the refusals" predicate.
//   mg_core_tests auto_regressions_refused_check SCRIPTS
// mg_core only (Qt-free), mock provider, 0 USD.
#include "mg_test_main.h"

#include "../r6/autonomy/loop/auto_loop_common.h"

using namespace autoloop;

namespace {

int refusalsOf(const LoopRun& r, int iteration) {
    int n = 0;
    for (const auto& s : r.steps)
        if (s.iteration == iteration && s.kind == "recheck" && s.code == kRecheckBrokenCode) ++n;
    return n;
}

// The acceptance predicate on one curve point: the key is present and equals the iteration's refusals.
bool pointOk(const Json& point, int refusals) {
    return point.isObject() && point.asObject().count("regressions_refused") && point["regressions_refused"].isInt() &&
           point["regressions_refused"].asInt() == refusals;
}

}  // namespace

MG_TEST_MAIN_ARGS(auto_regressions_refused_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: auto_regressions_refused_check SCRIPTS\n");
        return 2;
    }
    const fs::path scripts = argv[1];  // the mock script folder of the MG-758 loop checks
    int plantedCaught = 0;
    for (const char* name : {"breaking_repair.json", "regressing_repair.json"}) {
        auto s = mockScriptFromJson(Json::parse(readFile(scripts / name)).take()).take();
        World w(s.limits);
        CHECK(w.ok);
        auto mock = s.provider();
        auto run = w.loop->run(w.session, s.options(mock.get()));
        CHECK(run.ok());
        const LoopRun& r = run.value();
        CHECK(!r.anytime.empty() && r.anytime.front().iteration == 0 && r.anytime.front().regressionsRefused == 0);
        int total = 0;
        for (const auto& a : r.anytime) {
            const int want = refusalsOf(r, a.iteration);
            std::printf("%s iteration %d: regressions_refused %d (recheck refusals %d)\n", name, a.iteration, a.regressionsRefused, want);
            CHECK(a.regressionsRefused == want);
            const Json j = a.toJson();
            CHECK(pointOk(j, want));
            Json planted = j;
            planted.mutObject().erase("regressions_refused");
            if (!pointOk(planted, want)) ++plantedCaught;
            total += a.regressionsRefused;
        }
        if (std::string(name) == "breaking_repair.json") {
            CHECK(total >= 1);
            bool one = false;
            for (const auto& a : r.anytime) one = one || a.regressionsRefused == 1;
            CHECK(one);
        } else {
            CHECK(total == 0);
        }
    }
    CHECK(plantedCaught > 0);
    std::printf("planted failure detected: %d curve points without the key fail the predicate\n", plantedCaught);
    std::printf("auto_regressions_refused_check: OK\n");
    return 0;
}
