// research.r6_e56_dry_run (MG-979 Round 7 HD): the bounded dry run of the registered E56 entry, moved out of the old
// tests/r6/e56/test_e56.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry with the slot binaries on a planted root holding a
// two-cell synthetic corpus in the MG-286 cell schema (one accepted Claude plan, the development song
// tests/fixtures/mgl/genres/pop.mgl with LF line ends, and one failed cell), corpus.py and the attribute sidecar; never X38
// data, never of record. E56 has no overridable constant, so no test-overrides.json is written.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <system_error>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e56_dry_run, int argc, char** argv) {
    namespace fs = std::filesystem;
    const r7e::Args a = r7e::parseArgs(argc, argv, "e56");
    mgh::Report r("r6_e56_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E56-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    std::string pop = mgh::readBytes(a.src / "tests" / "fixtures" / "mgl" / "genres" / "pop.mgl");
    for (std::size_t at = 0; (at = pop.find("\r\n", at)) != std::string::npos;) pop.erase(at, 1);
    const std::string cla = "ev/MG-286/fx-claude";
    const std::string base = "\"model\": \"claude-fixture-model\", \"prompt\": \"P001\", \"repairs\": 0, \"requests\": 1, "
                             "\"seed\": 2026, ";
    const std::string cells =
        "{\"arm\": \"claude-direct-mgl\", \"mgl_sha256\": \"" + mgh::sha256Hex(pop) + "\", \"midi_sha256\": \"" +
        std::string(64, '1') + "\", " + base + "\"status\": \"ok\", \"stop_reasons\": [\"end_turn\"]}\n" +
        "{\"arm\": \"claude-tools\", \"mgl_sha256\": null, \"midi_sha256\": null, " + base +
        "\"status\": \"failed\", \"stop_reasons\": [\"end_turn\"]}\n";
    const std::string sources =
        "{\"schema\": \"midigenesis.r6.corpus_sources.v1\", \"sources\": [{\"id\": \"fx-claude\", \"kind\": \"mg286_run\", "
        "\"path\": \"" + cla + "\", \"provider\": \"claude\", \"date\": \"2026-12-01\"}]}";
    const auto run = r7e::dryRun(a, "E56", {"scripts/experiments/corpus.py", "scripts/experiments/prompt_attributes.json"},
                                 {{cla + "/mgl/claude-direct-mgl_P001_2026.mgl", pop},
                                  {cla + "/cells.jsonl", cells},
                                  {"ev/MG-286/fx-local/cells.jsonl", ""},
                                  {"scripts/experiments/corpus_sources.json", sources}},
                                 std::nullopt, 1500.0);
    const auto at = [&](const std::string& p) { return run.result ? r7e::text(r7e::pointer(*run.result, p)) : std::string(); };
    const std::string outcome = at("/outcome");
    r.check(outcome == "support" || outcome == "contrary", "E56-156",
            "bounded dry run: a description with its X8 verdict: " + outcome + " " + at("/reason") + " " + run.brief());
    std::error_code ec;
    std::size_t rows = 0, accepted = 0;
    bool realised = false;
    std::set<std::string> verdicts;
    if (fs::is_regular_file(run.outDir / "cells.json", ec)) {
        const auto doc = r7e::parse(mgh::readBytes(run.outDir / "cells.json"));
        rows = doc.items.size();
        for (const auto& x : doc.items) {
            if (r7e::text(x.find("status")) != "accepted") continue;
            ++accepted;
            const auto* rk = x.find("realised_key");
            realised = rk && rk->kind != mgh::JsonValue::Kind::Null && !(rk->kind == mgh::JsonValue::Kind::String && rk->text.empty());
            if (const auto* v = x.find("verdicts"))
                for (const auto& [k, val] : v->members) verdicts.insert(k);
        }
    }
    r.check(rows == 2 && accepted == 1 && realised && verdicts == std::set<std::string>{"tempo", "key", "metre"}, "E56-162",
            "bounded dry run: the accepted plan realised and scored by the real adherence command");
    r.check(outcome == "contrary" && at("/reason").find("claude-tools accepted cells") != std::string::npos, "E56-165",
            "bounded dry run: a two-cell corpus differs from X8 and says so: " + at("/reason"));
    std::string mode;
    if (fs::is_regular_file(run.outDir / "manifest.json", ec))
        mode = r7e::text(r7e::parse(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    r.equal(mode, std::string("dry"), "E56-168");
    std::printf("dry run (not of record): outcome %s: %s\n", outcome.c_str(), at("/reason").c_str());
    return r.finish();
}
