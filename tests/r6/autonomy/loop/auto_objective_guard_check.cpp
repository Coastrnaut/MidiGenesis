// MG-758 (R6-091) core.r6_auto_objective_guard: the loop's objective set and the E29 held-out guard set share no
// seam.* metric id (red-team M3 on MG-756). The clean sets pass; a planted seam id (exact, bare name or `seam.*`
// pattern) in the objective fails with orch.auto.objective_guard_overlap; the guard set holds all six seam metric ids
// of the seam metric API; every check id a real evaluation produces matches the declared objective set and is no guard
// metric; the registered E29 text still names the seam metrics as held-out guards not in the objective.
//   mg_core_tests r6_auto_objective_guard_check ROOT
// mg_core only (Qt-free), offline, 0 USD.
#include "mg_test_main.h"

#include "auto_loop_common.h"
#include "midigenesis/analysis/seam_metrics.h"

using namespace autoloop;

namespace {

bool matches(const std::string& pattern, const std::string& id) {
    if (!pattern.empty() && pattern.back() == '*') return id.rfind(pattern.substr(0, pattern.size() - 1), 0) == 0;
    return id == pattern;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_objective_guard_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_objective_guard_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const auto objective = loopObjectiveMetricIds();
    const auto guards = e29HeldOutGuardIds();
    // the guard set holds every seam metric id
    CHECK(analysis::seamMetricIds().size() == 6);
    for (const auto& id : analysis::seamMetricIds()) CHECK(std::find(guards.begin(), guards.end(), id) != guards.end());
    // clean sets pass
    CHECK(objectiveGuardOverlap(objective, guards).empty());
    CHECK(checkObjectiveGuardDisjoint(objective, guards).ok());
    for (const auto& id : objective) CHECK(!isHeldOutGuardMetric(id));
    // planted overlaps fail
    int planted = 0;
    for (const auto& [add, expect] : std::vector<std::pair<std::string, std::size_t>>{
             {"seam.pitch_jump", 1}, {"closing_tonic", 1}, {"seam.closing_*", 2}, {"seam.*", 6}}) {
        auto o = objective;
        o.push_back(add);
        const auto both = objectiveGuardOverlap(o, guards);
        CHECK(both.size() == expect);
        const Status st = checkObjectiveGuardDisjoint(o, guards);
        CHECK(!st.ok() && st.error().code == kObjectiveGuardOverlapCode);
        std::printf("planted %s: overlap %zu, refused (%s)\n", add.c_str(), both.size(), st.error().message.c_str());
        ++planted;
    }
    // the declared objective set is the real one: every check id of real evaluations matches it
    int checks = 0;
    for (const auto& c : locatedCases(root, 2)) {
        auto parsed = mgl::parseText(c.song.text);
        CHECK(parsed.ok());
        auto r1 = mgl::compile(*parsed.document, mgl::CompileOptions{});
        CHECK(r1.ok());
        auto e = evaluateLoopSong(mgl::Project{*parsed.document, *r1.composition}, c.song.brief, {c.constraint}, 0.9);
        CHECK(e.ok());
        for (const auto& ch : e.value().checks) {
            bool declared = false;
            for (const auto& p : objective) declared = declared || matches(p, ch.id);
            if (!declared) {
                std::fprintf(stderr, "check %s is not in the declared objective set\n", ch.id.c_str());
                return 1;
            }
            CHECK(!isHeldOutGuardMetric(ch.id));
            ++checks;
        }
    }
    CHECK(checks > 0);
    // the registered E29 entry still names the seam metrics as held-out guards not in the objective
    const std::string doc = readFile(root / "docs/lab/round6/experiments-r6.md");
    const auto e29 = doc.find("held-out guards not in the objective");
    CHECK(e29 != std::string::npos);
    CHECK(doc.find("R6-014 seam metrics", e29) != std::string::npos && doc.find("R6-014 seam metrics", e29) - e29 < 200);
    std::printf("r6_auto_objective_guard_check: OK (%d planted overlaps refused, %d real checks in the declared set)\n", planted, checks);
    return 0;
}
