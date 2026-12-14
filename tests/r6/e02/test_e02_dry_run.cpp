// MG-976 (Round 7 HD) research.r6_e02_dry_run: the bounded dry run of the real E02 entry that test_e02.py ran after
// its simulated cases (assertion map specs/976-.../evidence/test_e02.assertion-map.md, rows E02D-*). A planted root
// (tests/harness/entry_root.h) holds the real E02 entry, its recorded frozen hash, two plan item 004 songs with their sidecars,
// the tuning prompt attributes, absent MG-286 sources and the planted test override MAX_UNITS 2; the repository's runner
// runs it in dry mode with the slot's binaries and one run seed (`--seeds`; N_SEEDS is not overridable and keeps its
// registered 5, of which the run's one seed is used) as a subprocess (T4). Registered only where midigenesis_ws exists
// (the Qt-free core build has no studio CLI). Never of record.
//   mg_core_tests r6_e02_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR [--mutate e02_dry_run-inv-1]
#include "entry_root.h"
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

MG_TEST_MAIN_ARGS(r6_e02_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e02_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR\n");
        return 2;
    }
    // Mutation run: `--mutate e02_dry_run-inv-1` runs two seeds, as the old test's mutated N_SEEDS bound does.
    const bool mutate = option(argc, argv, "--mutate") == "e02_dry_run-inv-1";
    mgh::Report c("r6_e02_dry_run");
    try {
        // absent MG-286 sources (the old corpus_files(False)): S1/S2 are not_estimable
        const std::string sources =
            "{\"schema\":\"midigenesis.r6.corpus_sources.v1\",\"sources\":["
            "{\"id\":\"fx-claude\",\"kind\":\"mg286_run\",\"path\":\"ev/absent\",\"provider\":\"claude\",\"date\":\"2026-12-01\"},"
            "{\"id\":\"fx-local\",\"kind\":\"mg286_run\",\"path\":\"ev/MG-286/fx-local\",\"provider\":\"local\",\"date\":\"2026-12-02\"}]}";
        EntryRoot root(t, work / "e02", "E02",
                       {{"scripts/experiments/e02/test-overrides.json", "{\"MAX_UNITS\":2}"},
                        {"scripts/experiments/validated_methods.json", EntryRoot::kCopy},
                        {"scripts/experiments/prompt_attributes.json", EntryRoot::kCopy},
                        {"scripts/experiments/corpus_sources.json", sources},
                        {"tests/fixtures/r6/main/songs/main-01.mgl", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/songs/main-02.mgl", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/sidecars/main-01.targets.json", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/sidecars/main-02.targets.json", EntryRoot::kCopy}},
                       true);
        const Evidence dsc = runEvidence(exe(t.devBin, "mg_evidence"), {"entry", "describe", "--entry", "E02", "--test-overrides",
                                                                    (root.root() / "scripts/experiments/e02/test-overrides.json").string()});
        c.check(root.frozen() && dsc.code() == 0 && same(at(dsc.doc, "result.constants.MAX_UNITS.value"), "2"), "E02D-01",
                "bounded dry run: the planted root is frozen and the bounds apply (MAX_UNITS 2 by the override file, one run "
                "seed by --seeds): " + root.freezeMessage() + " " + dsc.brief());
        // the repository's runner on the planted root (EntryRoot::run takes no --seeds)
        mgh::RunSpec s;
        s.program = t.python;
        s.args = {"-I", (t.repo / "scripts/experiments/run_experiment.py").string(), "E02", "--root", root.root().string(), "--dev-bin",
                  t.devBin.string(), "--seeds", mutate ? "20261203,20261204" : "20261203"};
        s.workingDir = (work / "e02").string();
        s.timeoutSeconds = 840;
        const mgh::RunResult r = mgh::run(s);
        JsonValue res;
        bool haveRes = false;
        try {
            res = mgh::parseJson(mgh::readBytes(root.out() / "result.json"));
            haveRes = true;
        } catch (const std::exception&) {
        }
        const std::string outcome = haveRes ? str(res.find("outcome")) : "(none)";
        const bool ok = outcome == "support" || outcome == "null" || outcome == "contrary";
        c.check(ok, "E02D-02", "bounded dry run: a primary outcome on two songs: " + outcome + " " +
                                   r.out.substr(r.out.size() > 400 ? r.out.size() - 400 : 0) + " " +
                                   r.err.substr(r.err.size() > 800 ? r.err.size() - 800 : 0));
        std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
        JsonValue abl, rows, man;
        try {
            abl = mgh::parseJson(mgh::readBytes(root.out() / "ablations.json"));
            rows = mgh::parseJson(mgh::readBytes(root.out() / "realisations.json"));
            man = mgh::parseJson(mgh::readBytes(root.out() / "manifest.json"));
        } catch (const std::exception&) {
        }
        bool allAblated = size(at(abl, "plans")) == 10;
        if (const JsonValue* p = at(abl, "plans"))
            for (const auto& x : p->items) allAblated = allAblated && str(x.find("status")) == "ablated";
        c.check(allAblated, "E02D-03", "bounded dry run: every ablation of both songs written by the real `mgl ablate` and compiled by "
                                       "the real reproduce: " + std::to_string(size(at(abl, "plans"))));
        bool scored = rows.items.size() == 10;
        for (const auto& x : rows.items) scored = scored && str(x.find("status")) == "scored" && truthy(x.find("realised_key"));
        c.check(scored, "E02D-04", "bounded dry run: 10 realisations segmented and read by the real adherence command: " +
                                       std::to_string(rows.items.size()));
        const JsonValue* pr = haveRes ? at(res, "primary.p_raw") : nullptr;
        c.check(haveRes && same(at(res, "primary.n_units"), "2") && pr && pr->kind == JsonValue::Kind::Number &&
                    str(at(res, "secondary.strata.S1.status")) == "not_estimable",
                "E02D-05", "bounded dry run: primary on 2 units; S1 absent sources not_estimable");
        c.check(str(at(man, "mode")) == "dry", "E02D-06", "never of record: mode " + str(at(man, "mode")));
        const fs::path raw = root.out() / "raw.json";
        c.check(fs::is_regular_file(raw) && same(at(man, "raw_tables"), "{\"raw.json\":" + q(mgh::sha256Hex(mgh::readBytes(raw))) + "}"),
                "E02D-07", "C13: the manifest lists the raw table's sha256: " + str(at(man, "raw_tables")));
        int calls = 0, release = 0;
        std::string target01;
        for (const auto& a : root.attempts()) {
            if (str(a.find("kind")) != "call") continue;
            ++calls;
            release += str(a.find("program")) == "midigenesis_ws" && str(a.find("config")) == "release";
            const JsonValue* args = a.find("args");
            if (args && args->items.size() > 5 && args->items[0].text == "analyze" && args->items[1].text == "form-score" &&
                contains(args->items[3].text, "main-01") && target01.empty())
                target01 = args->items[5].text;
        }
        c.check(calls > 0 && release == calls, "E02D-08", "every studio call is midigenesis_ws of the release build: " +
                std::to_string(release) + " of " + std::to_string(calls));
        // the step list's brief_order (scripts/experiments/e02/analysis.py) on the main-01 sidecar, as the form-score target
        c.check(target01 == "0,1,2,1,2,3", "E02D-09", "brief order relabelled from the main-01 sidecar: --target " + target01);
    } catch (const std::exception& ex) {
        c.check(false, "E02D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
