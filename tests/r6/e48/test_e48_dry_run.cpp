// research.r6_e48_dry_run (MG-979 Round 7 HD): the bounded dry run of the registered E48 entry, moved out of the old
// tests/r6/e48/test_e48.py (its T011 block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry on a planted root (the frozen plan item 211 set, two songs,
// LIMIT 12 statements) with the slot binaries; the bound goes only through test-overrides.json (`entry describe` lists
// LIMIT as overridable), never by editing the analysis. Never of record.
#include "entry_cases.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e48_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e48");
    mgh::Report r("r6_e48_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E48-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E48");
    // Old: the bound was a line of the planted analysis copy; new: LIMIT is an overridable constant.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.str("/result/constants/LIMIT/overridable") == "true", "E48-162",
            "bounded dry run: LIMIT is an overridable constant: " + d.brief());
    const auto run = r7e::dryRun(a, "E48",
                                 {"tests/r6/e48/stored-fact-map.json", "tests/fixtures/r6/main/songs/main-01.mgl",
                                  "tests/fixtures/r6/main/songs/main-02.mgl",
                                  "tests/r6/critique/validation_set/manifest.json",
                                  "tests/r6/critique/validation_set/statements.jsonl",
                                  "tests/r6/critique/validation_set/facts.json",
                                  "tests/r6/critique/validation_set/README.md",
                                  "scripts/experiments/critique_templates.json"},
                                 {}, std::string("{\"LIMIT\":12}"));
    const std::string outcome = run.result ? r7e::text(r7e::pointer(*run.result, "/outcome")) : std::string();
    r.check(outcome == "support" || outcome == "contrary" || outcome == "not_estimable", "E48-171",
            "bounded dry run: a valid result: " + outcome + " " + run.brief());
    std::printf("dry run (not of record): outcome %s: %s\n", outcome.c_str(),
                run.result ? r7e::text(r7e::pointer(*run.result, "/reason")).c_str() : "");
    int checks = 0, consistency = 0, calls = 0;
    for (const auto& args : run.callArgs()) {
        ++calls;
        if (args.size() >= 2 && args[0] == "critique" && args[1] == "check") ++checks;
        if (args.size() >= 2 && args[0] == "critique" && args[1] == "consistency") ++consistency;
    }
    r.check(checks >= 12 && consistency == 2, "E48-176",
            "bounded dry run: statements checked and two songs measured: " + std::to_string(calls) + " calls");
    return r.finish();
}
