// research.r6_e51_dry_run (MG-978 Round 7 HD): the bounded dry run of the registered E51 entry, moved out of the old
// tests/r6/e51/test_e51.py (its T008 block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry on a planted root (development split, LIMIT 2
// passages per rule and polarity, one song, one seed, 200 resamples) with the slot binaries; the bounds go only through
// test-overrides.json (`entry describe` lists each as overridable), never by editing the analysis. Never of record.
#include "entry_cases.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <string>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e51_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e51");
    mgh::Report r("r6_e51_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E51-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E51");
    // Old: each bound was a line of the planted analysis copy; new: each bound is an overridable constant.
    const r7e::Envelope d = e.describe();
    bool overridable = d.exit == 0;
    for (const char* k : {"SPLIT", "LIMIT", "SONGS", "SONG_SEEDS", "RESAMPLES"})
        overridable = overridable && d.str(std::string("/result/constants/") + k + "/overridable") == "true";
    r.check(overridable, "E51-172", "bounded dry run: every bound is an overridable constant: " + d.brief());
    const auto run = r7e::dryRun(a, "E51",
                                 {"tests/fixtures/r6/main/songs/main-01.mgl", "tests/r6/theory/fixtures/manifest.json",
                                  "tests/r6/theory/fixtures/dev/"},
                                 {},
                                 std::string("{\"SPLIT\":\"dev\",\"LIMIT\":2,\"SONGS\":[\"main-01\"],"
                                             "\"SONG_SEEDS\":[20261203],\"RESAMPLES\":200}"));
    const std::string outcome = run.result ? r7e::text(r7e::pointer(*run.result, "/outcome")) : std::string();
    r.check(outcome == "support" || outcome == "null" || outcome == "contrary" || outcome == "not_estimable", "E51-180",
            "bounded dry run: a valid result: " + outcome + " " + run.brief());
    std::printf("dry run (not of record): outcome %s: %s\n", outcome.c_str(),
                run.result ? r7e::text(r7e::pointer(*run.result, "/reason")).c_str() : "");
    int checks = 0, exports = 0;
    for (const auto& args : run.callArgs()) {
        if (args.size() >= 2 && args[0] == "theory" && args[1] == "check") ++checks;
        if (args.size() >= 2 && args[0] == "theory" && args[1] == "export-notes") ++exports;
    }
    r.check(checks >= 9 && exports == 1, "E51-184",
            "bounded dry run: passages checked and one song exported: " + std::to_string(checks) + " checks, " +
                std::to_string(exports) + " exports");
    return r.finish();
}
