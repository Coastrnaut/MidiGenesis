// research.r6_e44_dry_run (MG-978 Round 7 HD): the bounded dry run of the registered E44 entry, moved out of the old
// tests/r6/e44/test_e44.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)). The repository's runner runs the entry on a planted root
// with the slot binaries: MG-897 no-peek, three development songs (tests/fixtures/album 01..03) planted under the plan item 004
// file names main-01..03, so no metric matrix is computed on an plan item 004 realisation; two seeds, 20 resamples, 5 shuffles,
// through test-overrides.json only (`entry describe` lists each bound as overridable). Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e44_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e44");
    mgh::Report r("r6_e44_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E44-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E44");
    // Old: each bound was a line of the planted analysis copy; new: each bound is an overridable constant.
    const r7e::Envelope d = e.describe();
    bool overridable = d.exit == 0;
    for (const char* k : {"SEEDS", "RESAMPLES", "NULL_SHUFFLES"})
        overridable = overridable && d.str(std::string("/result/constants/") + k + "/overridable") == "true";
    r.check(overridable, "E44-254", "bounded dry run: every bound is an overridable constant: " + d.brief());
    std::vector<std::pair<std::string, std::string>> writes;
    int n = 0;
    for (const char* stem : {"01_ignition", "02_long_watch", "03_squall_line"}) {
        char name[64];
        std::snprintf(name, sizeof name, "tests/fixtures/r6/main/songs/main-%02d.mgl", ++n);
        writes.emplace_back(name, mgh::readBytes(a.src / "tests/fixtures/album" / (std::string(stem) + ".mgl")));
    }
    const auto run = r7e::dryRun(a, "E44",
                                 {"scripts/experiments/corpus.py", "scripts/experiments/corpus_sources.json",
                                  "scripts/experiments/validated_methods.json"},
                                 writes, std::string("{\"SEEDS\":[20261203,20261204],\"RESAMPLES\":20,\"NULL_SHUFFLES\":5}"));
    const auto at = [&](const std::string& p) { return run.result ? r7e::pointer(*run.result, p) : nullptr; };
    const auto num = [&](const std::string& p) {
        const auto* v = at(p);
        return v && v->kind == mgh::JsonValue::Kind::Number ? std::stod(v->text) : std::nan("");
    };
    const std::string outcome = r7e::text(at("/outcome"));
    if (!r.check(outcome == "support", "E44-264",
                 "dry run: the real E44 entry completes: " + outcome + " " + r7e::text(at("/reason")) + " " + run.brief()))
        return r.finish();
    r.check(num("/primary/n_realisations") == 24 && num("/primary/n_songs") == 3 && num("/primary/n_metrics") > 20 &&
                num("/primary/n_registry") > 0 && num("/primary/n_columns") <= num("/primary/n_registry"),
            "E44-269", "dry run: 3 songs x 2 seeds x 4 families, metrics kept and registry size");
    bool families = num("/secondary/families/expected_rows") == 24 && num("/secondary/families/planned_rows") == 24 &&
                    num("/secondary/families/observed_rows") == 24 && num("/secondary/families/clusters") == 3 &&
                    num("/secondary/families/per_family/declared/substituted") == 0;
    for (const char* f : {"declared", "primary", "alternate", "contrast"}) {
        const std::string p = std::string("/secondary/families/per_family/") + f + "/";
        families = families && num(p + "observed") == 6 && num(p + "distinct_realisations") == 6;
        if (std::string(f) != "declared") families = families && num(p + "substituted") > 0;
    }
    r.check(families, "E44-276", "dry run (MG-897): four families, 6 distinct realisations each, declared untouched");
    const std::string cen = "/secondary/families/census/";
    r.check(num(cen + "per_family/contrast/per_song/main-01/fallback_cells") == 10 && num(cen + "hashed") == 24 &&
                num(cen + "distinct") <= 24 && r7e::text(at("/secondary/dedup_sensitivity/label")).rfind("exploratory", 0) == 0,
            "E44-282", "dry run (chore C19): census on the real binary, 01_ignition contrast 5 fallback cells per seed");
    r.check(1.0 <= num("/primary/estimate") && num("/primary/estimate") <= num("/primary/n_metrics") &&
                r7e::text(at("/secondary/control/holds")) == "true" && std::fabs(num("/secondary/fast_minus_toolkit")) <= 1e-9,
            "E44-287", "dry run: ratio in range, control holds");
    const auto* missing = at("/secondary/recorded_plans/missing_sources");
    r.check(r7e::text(at("/secondary/recorded_plans/status")) == "not_estimable" && missing && !missing->items.empty(),
            "E44-289", "dry run: recorded sources absent -> stratum not_estimable with the sources, primary unaffected");
    std::error_code ec;
    r.check(std::filesystem::is_regular_file(run.outDir / "realisations.json", ec) &&
                std::filesystem::is_regular_file(run.outDir / "matrix.json", ec),
            "E44-292", "dry run: realisations.json and matrix.json written");
    std::set<std::string> progs;
    for (const auto& row : run.attempts)
        if (r7e::text(row.find("kind")) == "call") progs.insert(r7e::text(row.find("program")));
    r.check(progs == std::set<std::string>{"midigenesis_ws"}, "E44-294",
            "only the release studio host is called: " + r7e::join(std::vector<std::string>(progs.begin(), progs.end())));
    std::string mode;
    try {
        mode = r7e::text(r7e::parse(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    } catch (const std::exception& ex) {
        mode = ex.what();
    }
    r.check(mode == "dry", "E44-296", "never of record: mode " + mode);
    return r.finish();
}
