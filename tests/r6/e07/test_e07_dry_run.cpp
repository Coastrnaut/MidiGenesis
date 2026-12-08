// research.r6_e07_dry_run (MG-978 Round 7 HD): the bounded dry run of the registered E07 entry, moved out of the old
// tests/r6/e07/test_e07.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)). The repository's runner runs the entry on a planted root
// (one engine fixture and one song; the recorded sources are absent) with the slot binaries; the bounds go only through
// test-overrides.json (`entry describe` lists each as overridable), never by editing the analysis. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <filesystem>
#include <set>
#include <string>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e07_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e07");
    mgh::Report r("r6_e07_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E07-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E07");
    // Old: each bound was a line of the planted analysis copy; new: each bound is an overridable constant.
    const r7e::Envelope d = e.describe();
    bool overridable = d.exit == 0;
    for (const char* k : {"ENGINE_DIRS", "SONG_IDS"})
        overridable = overridable && d.str(std::string("/result/constants/") + k + "/overridable") == "true";
    r.check(overridable, "E07-155", "bounded dry run: every bound is an overridable constant: " + d.brief());
    const auto run = r7e::dryRun(a, "E07",
                                 {"scripts/experiments/corpus.py", "scripts/experiments/corpus_sources.json",
                                  "tests/fixtures/mgl/genres/pop.mgl", "tests/fixtures/r6/main/songs/main-01.mgl"},
                                 {}, std::string("{\"ENGINE_DIRS\":[\"tests/fixtures/mgl/genres\"],\"SONG_IDS\":[\"main-01\"]}"));
    const auto at = [&](const std::string& p) { return run.result ? r7e::pointer(*run.result, p) : nullptr; };
    const std::string outcome = r7e::text(at("/outcome"));
    if (!r.check(outcome == "support" || outcome == "contrary", "E07-163",
                 "bounded dry run: both units observed, a census verdict: " + outcome + " " + r7e::text(at("/reason")) +
                     " " + run.brief()))
        return r.finish();
    const std::string notes = r7e::text(at("/primary/notes"));
    r.check(r7e::text(at("/primary/n_units")) == "2" && !notes.empty() && notes != "0", "E07-167",
            "bounded dry run: 2 units with notes: " + notes);
    r.check(r7e::text(at("/secondary/paths/decompile/status")) == "not_estimable", "E07-169",
            "bounded dry run: decompile not_estimable");
    const auto* missing = at("/secondary/recorded/missing_sources");
    r.check(r7e::text(at("/secondary/recorded/status")) == "not_estimable" && missing && !missing->items.empty(), "E07-170",
            "bounded dry run: recorded sources absent -> recorded part not_estimable with the sources");
    std::error_code ec;
    r.check(std::filesystem::is_regular_file(run.outDir / "units.json", ec) &&
                std::filesystem::is_regular_file(run.outDir / "roundtrip-paths.json", ec),
            "E07-173", "bounded dry run: units.json and roundtrip-paths.json written");
    const std::string dev = std::filesystem::is_regular_file(run.outDir / "deviations.md", ec)
                                ? mgh::readBytes(run.outDir / "deviations.md") : std::string();
    r.check(dev.find("RP-169 U1") != std::string::npos, "E07-175", "bounded dry run: deviations.md names RP-169 U1");
    std::set<std::string> progs;
    for (const auto& row : run.attempts)
        if (r7e::text(row.find("kind")) == "call") progs.insert(r7e::text(row.find("program")));
    r.check(progs == std::set<std::string>{"midigenesis_ws"}, "E07-177",
            "only the release studio host is called: " + r7e::join(std::vector<std::string>(progs.begin(), progs.end())));
    std::string mode;
    try {
        mode = r7e::text(r7e::parse(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    } catch (const std::exception& ex) {
        mode = ex.what();
    }
    r.check(mode == "dry", "E07-179", "never of record: mode " + mode);
    return r.finish();
}
