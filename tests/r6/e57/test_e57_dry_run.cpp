// research.r6_e57_dry_run (MG-977 Round 7 HE): the bounded dry run of the registered E57 entry, moved out of the old
// tests/r6/e57/test_e57.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry with the slot binaries on a planted root holding a
// one-cell synthetic corpus in the MG-286 cell schema (claude-direct-mgl P001 at 2026: the development song
// tests/fixtures/mgl/genres/pop.mgl with LF line ends), corpus.py, the tuning sidecar (prompt_attributes.json) and prompts and the grammar file;
// the bound RANDOM_PLANS 2 goes only through test-overrides.json (`entry describe` lists it as overridable). Never X38
// data, never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <system_error>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e57_dry_run, int argc, char** argv) {
    namespace fs = std::filesystem;
    const r7e::Args a = r7e::parseArgs(argc, argv, "e57");
    mgh::Report r("r6_e57_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E57-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E57");
    // Old: the planted analysis copy had the RANDOM_PLANS line to bound; new: RANDOM_PLANS is an overridable constant.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.str("/result/constants/RANDOM_PLANS/overridable") == "true", "E57-160",
            "bounded dry run: RANDOM_PLANS is an overridable constant: " + d.brief());
    std::string pop = mgh::readBytes(a.src / "tests" / "fixtures" / "mgl" / "genres" / "pop.mgl");
    for (std::size_t at = 0; (at = pop.find("\r\n", at)) != std::string::npos;) pop.erase(at, 1);
    const std::string cla = "ev/MG-286/fx-claude";
    const std::string cells = "{\"arm\": \"claude-direct-mgl\", \"mgl_sha256\": \"" + mgh::sha256Hex(pop) +
                              "\", \"midi_sha256\": \"" + std::string(64, '1') +
                              "\", \"model\": \"claude-fixture-model\", \"prompt\": \"P001\", \"repairs\": 0, "
                              "\"requests\": 1, \"seed\": 2026, \"status\": \"ok\", \"stop_reasons\": [\"end_turn\"]}\n";
    const std::string sources =
        "{\"schema\": \"midigenesis.r6.corpus_sources.v1\", \"sources\": [{\"id\": \"fx-claude\", \"kind\": \"mg286_run\", "
        "\"path\": \"" + cla + "\", \"provider\": \"claude\", \"date\": \"2026-12-01\"}]}";
    const auto run = r7e::dryRun(a, "E57",
                                 {"scripts/experiments/corpus.py", "docs/mgl/grammar/mgl-1.grammar.json",
                                  "docs/lab/engineering/protocol/prompts/tuning.json",
                                  "scripts/experiments/prompt_attributes.json"},
                                 {{cla + "/mgl/claude-direct-mgl_P001_2026.mgl", pop},
                                  {cla + "/cells.jsonl", cells},
                                  {"scripts/experiments/corpus_sources.json", sources}},
                                 std::string("{\"RANDOM_PLANS\":2}"));
    const auto* res = run.result ? &*run.result : nullptr;
    const auto at = [&](const std::string& p) { return res ? r7e::text(r7e::pointer(*res, p)) : std::string(); };
    const std::string outcome = at("/outcome");
    const bool ok = outcome == "support" || outcome == "contrary";
    r.check(ok, "E57-168", "bounded dry run: a description with the decisive X8 row: " + outcome + " " + at("/reason") + " " +
                               run.brief());
    if (!ok) return r.finish();
    std::error_code ec;
    int standIns = 0;
    bool ran = true;
    if (fs::is_regular_file(run.outDir / "realisations.json", ec)) {
        const auto rows = r7e::parse(mgh::readBytes(run.outDir / "realisations.json"));
        for (const auto& x : rows.items) {
            if (r7e::text(x.find("kind")) != "stand_in") continue;
            ++standIns;
            ran = ran && r7e::text(x.find("status")) == "ran" && !r7e::text(r7e::pointer(x, "/realised/key")).empty();
        }
    }
    const std::string grammar = res && r7e::pointer(*res, "/primary/grammar") ? r7e::dump(*r7e::pointer(*res, "/primary/grammar"))
                                                                              : std::string();
    r.check(standIns == 6 && ran && at("/primary/n_units") == "1" && grammar == "{\"P-hint\":[\"current\"],\"P-text\":[\"current\"]}",
            "E57-174", "bounded dry run: six stand-ins realised and read by the real commands: " + grammar);
    std::string k2026, k7;
    if (fs::is_regular_file(run.outDir / "controls.json", ec)) {
        const auto ctl = r7e::parse(mgh::readBytes(run.outDir / "controls.json"));
        k2026 = r7e::text(r7e::pointer(ctl, "/random/2026/kept"));
        k7 = r7e::text(r7e::pointer(ctl, "/random/7/kept"));
    }
    r.check(k2026 == "2" && k7 == "2", "E57-178", "bounded dry run: random plans kept after the reproduce compile check");
    std::string mode;
    if (fs::is_regular_file(run.outDir / "manifest.json", ec))
        mode = r7e::text(r7e::parse(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    r.equal(mode, std::string("dry"), "E57-181");
    std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
    return r.finish();
}
