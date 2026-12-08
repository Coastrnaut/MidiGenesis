// research.r6_e49_dry_run (MG-979 Round 7 HD): the bounded dry run of the registered E49 entry, moved out of the old
// tests/r6/e49/test_e49.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry on a planted root (two seed songs, TARGET 40 cases
// per arm) with the slot binaries; the bound goes only through test-overrides.json (`entry describe` lists TARGET as
// overridable), never by editing the analysis. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <string>

MG_TEST_MAIN_ARGS(r6_e49_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e49");
    mgh::Report r("r6_e49_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E49-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E49");
    // Old: the bound was the TARGET line of the planted analysis copy; new: TARGET is an overridable constant.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.str("/result/constants/TARGET/overridable") == "true", "E49-100",
            "bounded dry run: TARGET is an overridable constant: " + d.brief());
    const auto run = r7e::dryRun(a, "E49",
                                 {"tests/fixtures/r6/main/songs/main-01.mgl", "tests/fixtures/r6/main/songs/main-02.mgl"},
                                 {}, std::string("{\"TARGET\":40,\"SEED_SHIFT\":10000000}"));
    const auto* res = run.result ? &*run.result : nullptr;
    const std::string outcome = res ? r7e::text(r7e::pointer(*res, "/outcome")) : std::string();
    const bool good = outcome == "support" || outcome == "contrary";
    r.check(good, "E49-107", "bounded dry run: a census outcome: " + outcome + " " + run.brief());
    if (!good) return r.finish();
    auto num = [&](const char* p) { return r7e::text(r7e::pointer(*res, p)); };
    r.check(num("/secondary/arms/bytes/cases") == "40" && std::stoll("0" + num("/secondary/arms/grammar/cases")) >= 40 &&
                num("/secondary/roundtrip/documents") == "2",
            "E49-112", "bounded dry run: arms and round-trip ran: bytes " + num("/secondary/arms/bytes/cases") +
                           ", grammar " + num("/secondary/arms/grammar/cases"));
    bool written = true;
    for (const char* name : {"calls.json", "counterexamples.json"})
        written = written && std::filesystem::is_regular_file(run.outDir / name);
    r.check(written, "E49-115", "bounded dry run: calls.json and counterexamples.json written");
    const std::string dev = std::filesystem::is_regular_file(run.outDir / "deviations.md")
                                ? mgh::readBytes(run.outDir / "deviations.md")
                                : std::string();
    r.check(dev.find("5000") != std::string::npos && dev.find("10 s") != std::string::npos, "E49-117",
            "bounded dry run: deviations.md lists the method notes");
    std::string mode;
    try {
        mode = r7e::text(mgh::parseJson(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    } catch (const std::exception&) {
    }
    r.check(mode == "dry", "E49-119", "never of record: mode " + mode);
    // D16 (research ruling 2026-12-08): the dry run's fuzz seeds are off every registered seed list (SEED_SHIFT 10000000
    // in test mode); the override is written into result.json and the run manifest.
    std::string shiftManifest;
    try {
        shiftManifest = r7e::text(r7e::pointer(mgh::parseJson(mgh::readBytes(run.outDir / "manifest.json")),
                                               "/overrides/SEED_SHIFT"));
    } catch (const std::exception&) {
    }
    r.check(num("/overrides/SEED_SHIFT") == "10000000" && shiftManifest == "10000000", "E49-D16",
            "bounded dry run: SEED_SHIFT 10000000 recorded in result.json (" + num("/overrides/SEED_SHIFT") +
                ") and manifest.json (" + shiftManifest + ")");
    bool offList = true;
    for (const auto& callArgv : run.callArgs())
        for (std::size_t i = 0; i + 1 < callArgv.size(); ++i)
            if (callArgv[i] == "--seed") {
                const long long s = std::stoll("0" + callArgv[i + 1]);
                offList = offList && s >= 30261203;  // SEED0 20261203 + SEED_SHIFT 10000000; run_seeds end at 20261212
            }
    r.check(offList, "E49-D16b", "bounded dry run: every mgl fuzz --seed is SEED0 + SEED_SHIFT + k (>= 30261203)");
    std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
    return r.finish();
}
