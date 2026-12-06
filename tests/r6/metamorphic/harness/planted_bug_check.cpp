// MG-711 (R6-137) core.r6_property_planted_bug: a test-only metric that reads absolute pitch while declared
// transposition-invariant is found below case index 200 from the fixed seed (US1-1); two runs give byte-identical
// reports and counterexample files (US3-2), equal to the committed sample in tests/r6/metamorphic/harness/counterexamples/.
// `--write <dir>` regenerates the sample. Qt-free, offline.
#include "mg_test_main.h"

#include <string>

#include "pbt_test_util.h"

using namespace pbttest;
namespace pbt = mg::analysis::pbt;

namespace {
struct Outputs {
    std::string report;
    pbt::CounterexampleFiles files;
    bool ok = false;
};
Outputs runOnce() {
    Outputs o;
    const auto r = pbt::runProperty(plantedBug(), "transpose", plantedConfig());
    o.report = r.counterexample ? pbt::reportJson(r).dump(2) + "\n" : std::string();
    auto f = pbt::counterexampleFiles(r);
    if (f.ok()) {
        o.files = f.value();
        o.ok = true;
    }
    return o;
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_property_planted_bug_check, int argc, char** argv) {
    const auto first = runOnce();
    if (argc == 3 && std::string(argv[1]) == "--write") {
        const std::filesystem::path d = argv[2];
        if (!first.ok) { std::printf("no counterexample\n"); return 1; }
        bool ok = writeFile(d / "planted_bug_report.json", first.report) && writeFile(d / "planted_bug.mgl", first.files.mgl) &&
                  writeFile(d / "planted_bug.mid", std::string(first.files.smf.begin(), first.files.smf.end())) &&
                  writeFile(d / "planted_bug.json", first.files.json);
        std::printf("wrote planted-bug sample: %s\n", ok ? "ok" : "failed");
        return ok ? 0 : 2;
    }
    if (argc != 2) {
        std::printf("usage: r6_property_planted_bug_check <counterexamples dir> | --write <dir>\n");
        return 2;
    }

    // US1-1: found below index 200 with the case named.
    const auto r = pbt::runProperty(plantedBug(), "transpose", plantedConfig());
    std::printf("planted bug: cases %d, violations %d, first violation at case %d\n", r.cases, r.violations, r.firstViolation);
    check(r.violations >= 1, "planted bug found");
    check(r.firstViolation >= 0 && r.firstViolation < 200, "found below case index 200");
    check(r.counterexample.has_value(), "counterexample recorded");
    if (r.counterexample) {
        const auto& cx = *r.counterexample;
        check(cx.caseIndex == r.firstViolation, "counterexample names the case index");
        check(cx.caseSeed == pbt::caseSeed(r.seed, static_cast<std::uint64_t>(cx.caseIndex)), "counterexample names the case seed");
        check(cx.relationCase.relation == "transpose" && cx.relationCase.params.semitones != 0, "relation parameters named");
        check(cx.before && cx.after && *cx.before != *cx.after, "before and after values recorded and differ");
        check(!r.detectableRateBound, "no detectable-rate bound once a violation is found");
    }
    check(first.ok, "counterexample files written");

    // US3-2: byte-identical across runs.
    const auto second = runOnce();
    check(first.report == second.report, "report byte-identical across two runs");
    check(first.files.mgl == second.files.mgl && first.files.smf == second.files.smf && first.files.json == second.files.json,
          "counterexample files byte-identical across two runs");

    // Committed sample.
    const std::filesystem::path d = argv[1];
    check(noCr(readFile(d / "planted_bug_report.json")) == first.report, "committed planted_bug_report.json matches");
    check(noCr(readFile(d / "planted_bug.mgl")) == noCr(first.files.mgl), "committed planted_bug.mgl matches");
    const std::string mid = readFile(d / "planted_bug.mid");
    check(mid == std::string(first.files.smf.begin(), first.files.smf.end()), "committed planted_bug.mid matches byte for byte");
    check(noCr(readFile(d / "planted_bug.json")) == first.files.json, "committed planted_bug.json matches");

    if (failures) {
        std::printf("r6_property_planted_bug_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_property_planted_bug_check: OK\n");
    return 0;
}
