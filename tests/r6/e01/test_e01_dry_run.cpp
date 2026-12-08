// research.r6_e01_dry_run (MG-978 Round 7 HD): the bounded dry run of the registered E01 entry, moved out of the old
// tests/r6/e01/test_e01.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)). The repository's runner runs the entry on a planted root
// (one engine fixture, one song, one seed) with the slot binaries in every arm; the bounds go only through
// test-overrides.json (`entry describe` lists each as overridable), never by editing the analysis. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <filesystem>
#include <set>
#include <string>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e01_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e01");
    mgh::Report r("r6_e01_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E01-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E01");
    // Old: each bound was a line of the planted analysis copy; new: each bound is an overridable constant.
    const r7e::Envelope d = e.describe();
    bool overridable = d.exit == 0;
    for (const char* k : {"ENGINE_DIRS", "SONG_IDS", "N_SEEDS"})
        overridable = overridable && d.str(std::string("/result/constants/") + k + "/overridable") == "true";
    r.check(overridable, "E01-099", "bounded dry run: every bound is an overridable constant: " + d.brief());
    const auto run = r7e::dryRun(a, "E01", {"tests/fixtures/mgl/genres/pop.mgl", "tests/fixtures/r6/main/songs/main-01.mgl"},
                                 {},
                                 std::string("{\"ENGINE_DIRS\":[\"tests/fixtures/mgl/genres\"],\"SONG_IDS\":[\"main-01\"],"
                                             "\"N_SEEDS\":1}"));
    const auto at = [&](const std::string& p) { return run.result ? r7e::pointer(*run.result, p) : nullptr; };
    const std::string outcome = r7e::text(at("/outcome"));
    if (!r.check(outcome == "support", "E01-105",
                 "bounded dry run: support (one build in every arm): " + outcome + " " + r7e::text(at("/reason")) + " " +
                     run.brief()))
        return r.finish();
    r.check(r7e::text(at("/primary/estimate")) == "1.0" || r7e::text(at("/primary/estimate")) == "1",
            "E01-110", "bounded dry run: 2 units identical: estimate " + r7e::text(at("/primary/estimate")));
    r.check(r7e::text(at("/primary/n_units")) == "2", "E01-B10", "bounded dry run: n_units " + r7e::text(at("/primary/n_units")));
    r.check(r7e::text(at("/secondary/rt_c20_1/realisations")) == "10" && r7e::text(at("/secondary/rt_c20_1/upheld")) == "false",
            "E01-112", "bounded dry run: 5 perturbations x 2 units, none changes a byte");
    bool tables = true;
    for (const char* cfg : {"release", "core-release", "fp-fast-probe"}) {
        const auto p = run.outDir / (std::string("hashes-") + cfg + ".tsv");
        std::error_code ec;
        std::vector<std::string> rows;
        if (std::filesystem::is_regular_file(p, ec)) {
            std::string t = mgh::readBytes(p), line;
            for (char ch : t) {
                if (ch == '\r') continue;
                if (ch != '\n') {
                    line += ch;
                    continue;
                }
                if (!line.empty() && line[0] != '#') rows.push_back(line);
                line.clear();
            }
        }
        tables = tables && rows.size() == 3 && rows[0] == "unit\tkind\tseed\tsha256";
    }
    r.check(tables, "E01-118", "hash table per configuration: header + 2 rows");
    std::set<std::string> progs;
    for (const auto& row : run.attempts)
        if (r7e::text(row.find("kind")) == "call") progs.insert(r7e::text(row.find("program")));
    r.check(progs == std::set<std::string>{"midigenesis_ws", "midigenesis_studio_core"}, "E01-120",
            "both studio hosts called: " + r7e::join(std::vector<std::string>(progs.begin(), progs.end())));
    std::string mode;
    try {
        mode = r7e::text(r7e::parse(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    } catch (const std::exception& ex) {
        mode = ex.what();
    }
    r.check(mode == "dry", "E01-122", "never of record: mode " + mode);
    return r.finish();
}
