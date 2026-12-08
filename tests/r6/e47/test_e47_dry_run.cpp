// research.r6_e47_dry_run (MG-978 Round 7 HD): the bounded dry run of the registered E47 entry, moved out of the old
// tests/r6/e47/test_e47.py (its T009 block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry on a planted root (two songs, 200 resamples) with
// the slot binaries; the bounds go only through test-overrides.json (`entry describe` lists SONGS and RESAMPLES as
// overridable), never by editing the analysis. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e47_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e47");
    mgh::Report r("r6_e47_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E47-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E47");
    // Old: the bounds were the SONGS and RESAMPLES lines of the planted analysis copy; new: overridable constants.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.str("/result/constants/SONGS/overridable") == "true" &&
                d.str("/result/constants/RESAMPLES/overridable") == "true",
            "E47-190", "bounded dry run: SONGS and RESAMPLES are overridable constants: " + d.brief());
    const auto run = r7e::dryRun(a, "E47",
                                 {"tests/fixtures/r6/main/songs/main-01.mgl", "tests/fixtures/r6/main/songs/main-02.mgl",
                                  "tests/r6/e47/frozen-mapping.json", "tests/r6/critique/counterfactual/mapping.json",
                                  "scripts/experiments/validated_methods.json"},
                                 // E47 is a contrast entry recorded before MG-708: the planted root keeps its recorded hash.
                                 {{"scripts/experiments/frozen.json", r7e::recordedFrozen(a, "E47")}},
                                 std::string("{\"SONGS\":[\"main-01\",\"main-02\"],\"RESAMPLES\":200}"));
    const auto* res = run.result ? &*run.result : nullptr;
    const std::string outcome = res ? r7e::text(r7e::pointer(*res, "/outcome")) : std::string();
    r.check(outcome == "support" || outcome == "null" || outcome == "contrary" || outcome == "not_estimable", "E47-196",
            "bounded dry run: a valid result: " + outcome + " " + run.brief());
    int counterfactual = 0;
    for (const auto& args : run.callArgs())
        counterfactual += args.size() >= 2 && args[0] == "critique" && args[1] == "counterfactual";
    r.check(counterfactual == 2, "E47-200", "bounded dry run: two songs: " + std::to_string(counterfactual));
    const std::string pin = res ? r7e::text(r7e::pointer(*res, "/mapping_sha256")) : std::string();
    r.check(outcome == "not_estimable" || pin == "fa00a4e39484b63074d96ecf38a8ffee705990789ac4f40747c15fe0a47ea247",
            "E47-202", "the product's mapping equals the pin: " + pin);
    std::string mode;
    try {
        mode = r7e::text(mgh::parseJson(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    } catch (const std::exception&) {
    }
    r.check(mode == "dry", "E47-204", "never of record: mode " + mode);
    std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
    return r.finish();
}
