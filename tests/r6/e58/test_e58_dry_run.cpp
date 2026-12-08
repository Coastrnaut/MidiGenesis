// research.r6_e58_dry_run (MG-979 Round 7 HD): the bounded dry run of the registered E58 entry, moved out of the old
// tests/r6/e58/test_e58.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry with the slot binaries on a planted root holding a
// two-cell synthetic corpus in the MG-286 cell schema (one accepted Claude plan, the development song
// tests/fixtures/mgl/genres/pop.mgl with LF line ends, its recorded midi_sha256 planted different, and one failed cell),
// corpus.py and the grammar file. N_SEEDS is not overridable: the bound is a one-seed runner seed list (--seeds), so the
// analysis takes the first min(5, 1) seeds. Never X38 data, never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <system_error>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e58_dry_run, int argc, char** argv) {
    namespace fs = std::filesystem;
    const r7e::Args a = r7e::parseArgs(argc, argv, "e58");
    mgh::Report r("r6_e58_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E58-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E58");
    // Old: the planted analysis copy had the N_SEEDS line to edit; new: N_SEEDS (5) is fixed and the runner's seed list
    // holds one seed.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.integer("/result/constants/N_SEEDS/value") == 5 &&
                d.str("/result/constants/N_SEEDS/overridable") == "false",
            "E58-111", "bounded dry run: N_SEEDS 5 is fixed; the bound is the one-seed runner list: " + d.brief());
    std::string pop = mgh::readBytes(a.src / "tests" / "fixtures" / "mgl" / "genres" / "pop.mgl");
    for (std::size_t at = 0; (at = pop.find("\r\n", at)) != std::string::npos;) pop.erase(at, 1);
    const std::string cla = "ev/MG-286/fx-claude";
    const std::string base = "\"model\": \"claude-fixture-model\", \"prompt\": \"P00";
    const std::string cells =
        "{\"arm\": \"claude-direct-mgl\", \"mgl_sha256\": \"" + mgh::sha256Hex(pop) + "\", \"midi_sha256\": \"" +
        mgh::sha256Hex("recorded elsewhere") + "\", " + base + "1\", \"repairs\": 0, \"requests\": 1, \"seed\": 2026, " +
        "\"status\": \"ok\", \"stop_reasons\": [\"end_turn\"]}\n" +
        "{\"arm\": \"claude-tools\", \"mgl_sha256\": null, \"midi_sha256\": null, " + base +
        "2\", \"repairs\": 0, \"requests\": 1, \"seed\": 7, \"status\": \"failed\", \"stop_reasons\": [\"end_turn\"]}\n";
    const std::string sources =
        "{\"schema\": \"midigenesis.r6.corpus_sources.v1\", \"sources\": [{\"id\": \"fx-claude\", \"kind\": \"mg286_run\", "
        "\"path\": \"" + cla + "\", \"provider\": \"claude\", \"date\": \"2026-12-01\"}]}";
    const auto run = r7e::dryRun(a, "E58", {"scripts/experiments/corpus.py", "docs/mgl/grammar/mgl-1.grammar.json"},
                                 {{cla + "/mgl/claude-direct-mgl_P001_2026.mgl", pop},
                                  {cla + "/cells.jsonl", cells},
                                  {"ev/MG-286/fx-local/cells.jsonl", ""},
                                  {"scripts/experiments/corpus_sources.json", sources}},
                                 std::nullopt, 1500.0, {"--seeds", "20261203"});
    const auto at = [&](const std::string& p) { return run.result ? r7e::text(r7e::pointer(*run.result, p)) : std::string(); };
    const std::string outcome = at("/outcome");
    r.check(outcome == "support" || outcome == "contrary", "E58-120",
            "bounded dry run: a census verdict: " + outcome + " " + at("/reason") + " " + run.brief());
    r.check(at("/primary/n_units") == "1" && at("/primary/mismatches") == "1", "E58-124",
            "bounded dry run: one accepted plan, recorded hash planted different");
    std::error_code ec;
    bool all = true;
    for (const char* name : {"drift-causes.json", "constructs.json", "funnel.json", "variance.json"})
        all = all && fs::is_regular_file(run.outDir / name, ec);
    r.check(all, "E58-127", "bounded dry run: drift-causes, constructs, funnel and variance written");
    std::string accepted, status;
    if (fs::is_regular_file(run.outDir / "funnel.json", ec)) {
        const auto fun = r7e::parse(mgh::readBytes(run.outDir / "funnel.json"));
        accepted = r7e::text(r7e::pointer(fun, "/claude-direct-mgl/accepted"));
        if (const auto* s = r7e::pointer(fun, "/claude-tools/status")) status = r7e::dump(*s);
    }
    r.check(accepted == "1" && status == "{\"failed\":1}", "E58-129", "bounded dry run: funnel from the cells: " + status);
    std::string mode;
    if (fs::is_regular_file(run.outDir / "manifest.json", ec))
        mode = r7e::text(r7e::parse(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    r.equal(mode, std::string("dry"), "E58-132");
    std::printf("dry run (not of record): outcome %s: %s\n", outcome.c_str(), at("/reason").c_str());
    return r.finish();
}
