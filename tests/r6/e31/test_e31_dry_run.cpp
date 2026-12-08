// research.r6_e31_dry_run (MG-977 Round 7 HE): the bounded dry run of the registered E31 entry, moved out of the old
// tests/r6/e31/test_e31.py (its dry() block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry on a planted root (one album brief, one seed) with
// the slot binaries; the bounds go only through test-overrides.json (`entry describe` lists ALBUMS and SEEDS_USED as
// overridable), never by editing the analysis. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <string>

MG_TEST_MAIN_ARGS(r6_e31_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e31");
    mgh::Report r("r6_e31_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E31-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E31");
    // Old: the bound was the ALBUMS, TRACKS, SEEDS_USED line of the planted analysis copy; new: overridable constants.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.str("/result/constants/ALBUMS/overridable") == "true" &&
                d.str("/result/constants/SEEDS_USED/overridable") == "true",
            "E31-210", "bounded dry run: ALBUMS and SEEDS_USED are overridable constants: " + d.brief());
    const auto run = r7e::dryRun(a, "E31",
                                 {"tests/fixtures/r6/main/songs/", "scripts/experiments/stats.py",
                                  "scripts/experiments/validated_methods.json"},
                                 {{"scripts/experiments/frozen.json", r7e::recordedFrozen(a, "E31")}},  // the recorded hash
                                 std::string("{\"ALBUMS\":1,\"SEEDS_USED\":1}"), 1500.0, {"--seeds", "20261203"});
    const auto* res = run.result ? &*run.result : nullptr;
    const std::string outcome = res ? r7e::text(r7e::pointer(*res, "/outcome")) : std::string();
    const bool valid = outcome == "support" || outcome == "null" || outcome == "contrary" || outcome == "not_estimable";
    r.check(valid, "E31-216", "bounded dry run: an outcome word: " + outcome + " " + run.brief());
    if (!valid) return r.finish();
    const std::string reason = r7e::text(r7e::pointer(*res, "/reason"));
    r.check(outcome != "not_estimable" || reason.find("cross-track link command") != std::string::npos, "E31-220",
            "one album brief: only the link-command blocker may make it not_estimable: " + reason);
    bool allOk = true;
    if (const auto* cov = r7e::pointer(*res, "/coverage"))
        for (const auto& c : cov->items) allOk = allOk && r7e::text(c.find("status")) == "ok";
    r.check(allOk, "E31-223", "every arm ran on the real studio commands");
    bool written = true;
    for (const char* name : {"albums.json", "conformance.json", "orders.json"})
        written = written && std::filesystem::is_regular_file(run.outDir / name);
    r.check(written, "E31-225", "bounded dry run wrote albums.json, conformance.json and orders.json");
    std::string mode, songs;
    try {
        const auto man = mgh::parseJson(mgh::readBytes(run.outDir / "manifest.json"));
        mode = r7e::text(man.find("mode"));
        songs = r7e::text(r7e::pointer(man, "/songs/count"));
    } catch (const std::exception&) {
    }
    r.check(mode == "dry", "E31-228", "never of record: mode " + mode);
    r.check(songs == "18", "E31-229", "FR-008 18 songs kept: " + songs);
    std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
    return r.finish();
}
