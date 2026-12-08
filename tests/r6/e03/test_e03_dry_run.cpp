// research.r6_e03_dry_run (MG-977 Round 7 HE): the bounded dry run of the registered E03 entry, moved out of the old
// tests/r6/e03/test_e03.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry on a planted root (main-01 with drums, main-10
// without, one seed) with the slot binaries; the bounds go only through test-overrides.json (`entry describe` lists
// SONGS and SEEDS as overridable), never by editing the analysis. E03 was frozen before the MG-709 support-predicate
// lint, so the planted root keeps its recorded hash. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <string>

MG_TEST_MAIN_ARGS(r6_e03_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e03");
    mgh::Report r("r6_e03_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E03-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E03");
    // Old: two planted analysis line edits (SONGS, SEEDS); new: overridable constants.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.str("/result/constants/SONGS/overridable") == "true" &&
                d.str("/result/constants/SEEDS/overridable") == "true",
            "E03-190", "bounded dry run: SONGS and SEEDS are overridable constants: " + d.brief());
    const auto run = r7e::dryRun(a, "E03",
                                 {"tests/fixtures/r6/main/songs/main-01.mgl", "tests/fixtures/r6/main/songs/main-10.mgl",
                                  "scripts/experiments/validated_methods.json"},
                                 {{"scripts/experiments/frozen.json", r7e::recordedFrozen(a, "E03")}},
                                 std::string("{\"SONGS\":[\"main-01\",\"main-10\"],\"SEEDS\":[20261203]}"), 1500.0);
    const std::string outcome = run.result ? r7e::text(r7e::pointer(*run.result, "/outcome")) : std::string();
    r.check(outcome == "support" || outcome == "null" || outcome == "contrary", "E03-196",
            "bounded dry run: every cell observed, an outcome: " + outcome + " " + run.brief());
    std::map<std::string, double> rho;
    std::size_t units = 0;
    try {
        const auto ps = mgh::parseJson(mgh::readBytes(run.outDir / "per-song.json"));
        if (const auto* u = ps.find("units")) {
            units = u->items.size();
            for (const auto& x : u->items) {
                const auto* v = x.find("rho");
                rho[r7e::text(x.find("param")) + "/" + r7e::text(x.find("song"))] =
                    v && v->kind == mgh::JsonValue::Kind::Number ? std::stod(v->text) : 0.0;
            }
        }
    } catch (const std::exception&) {
    }
    r.check(units == 10, "E03-200", "bounded dry run: 5 parameters x 2 songs: " + std::to_string(units));
    bool follows = true;
    std::string seen;
    for (const char* q : {"swing", "velocity", "density"})
        for (const char* s : {"main-01", "main-10"}) {
            const std::string k = std::string(q) + "/" + s;
            follows = follows && rho.count(k) && rho[k] > 0.9;
            seen += k + "=" + (rho.count(k) ? std::to_string(rho[k]) : std::string("-")) + " ";
        }
    r.check(follows, "E03-202", "bounded dry run: swing, velocity and density follow the set value on this build: " + seen);
    int exports = 0;
    for (const auto& args : run.callArgs()) exports += !args.empty() && args[0] == "export";
    r.check(exports == 2 * (5 * 11 + 9), "E03-204", "bounded dry run: 128 realisations: " + std::to_string(exports));
    std::string mode;
    try {
        mode = r7e::text(mgh::parseJson(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    } catch (const std::exception&) {
    }
    r.check(mode == "dry", "E03-206", "never of record: mode " + mode);
    std::printf("dry run (never of record): outcome %s; rho %s\n", outcome.c_str(), seen.c_str());
    return r.finish();
}
