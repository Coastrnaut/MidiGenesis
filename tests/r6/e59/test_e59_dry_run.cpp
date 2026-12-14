// MG-976 (Round 7 HD) research.r6_e59_dry_run: the bounded dry run of the real E59 entry that test_e59.py ran after its
// simulated cases (assertion map specs/976-.../evidence/test_e59.assertion-map.md, rows E59D-*). A planted root
// (tests/harness/entry_root.h) holds the real E59 entry, its recorded frozen hash, two plan item 004 songs and the planted test
// overrides (two songs, one seed); the repository's runner runs it in dry mode with the slot's binaries as a subprocess
// (T4). Registered only where midigenesis_ws exists (the Qt-free core build has no studio CLI). Never of record.
//   mg_core_tests r6_e59_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR
#include "entry_root.h"
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

MG_TEST_MAIN_ARGS(r6_e59_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e59_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR\n");
        return 2;
    }
    // Mutation run: `--mutate e59_dry_run-inv-1` bounds the run to three songs, as the old test's mutated BOUNDS line does.
    const bool mutate = option(argc, argv, "--mutate") == "e59_dry_run-inv-1";
    mgh::Report c("r6_e59_dry_run");
    try {
        // The old test bounded the planted analysis by editing three lines; the step list takes the same bounds from
        // the planted test overrides (SONGS, SEEDS; RESAMPLES is not overridable and runs at its registered 10,000).
        const std::string ov = mutate ? "{\"SONGS\":[\"main-01\",\"main-02\",\"main-03\"],\"SEEDS\":[20261203]}"
                                      : "{\"SONGS\":[\"main-01\",\"main-02\"],\"SEEDS\":[20261203]}";
        EntryRoot root(t, work / "e59", "E59",
                       {{"scripts/experiments/e59/test-overrides.json", ov},
                        {"scripts/experiments/validated_methods.json", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/songs/main-01.mgl", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/songs/main-02.mgl", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/songs/main-03.mgl", EntryRoot::kCopy}},
                       true);
        const Evidence dsc = runEvidence(exe(t.devBin, "mg_evidence"), {"entry", "describe", "--entry", "E59", "--test-overrides",
                                                                    (root.root() / "scripts/experiments/e59/test-overrides.json").string()});
        c.check(root.frozen() && dsc.code() == 0 && same(at(dsc.doc, "result.constants.SONGS.value"), "[\"main-01\",\"main-02\"]"),
                "E59D-01", "bounded dry run: the planted root is frozen and the bounds apply: " + root.freezeMessage() + " " + dsc.brief());
        std::optional<JsonValue> res;
        const mgh::RunResult r = root.run(res);
        const std::string outcome = res ? str(res->find("outcome")) : "(none)";
        c.check(res && (outcome == "support" || outcome == "null" || outcome == "contrary" || outcome == "not_estimable") &&
                    at(*res, "primary.by_generator") != nullptr,
                "E59D-02", "bounded dry run: an outcome with the composite primary (D9: the composite is read from studio "
                           "analyze --composite): " + outcome + " " + r.out.substr(r.out.size() > 400 ? r.out.size() - 400 : 0) +
                           " " + r.err.substr(r.err.size() > 600 ? r.err.size() - 600 : 0));
        std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
        int snaps = 0, controls = 0, scored = 0, input = 0;
        for (const auto& a : root.callArgs()) {
            if (!a.empty() && a[0] == "snapshot") ++snaps;
            if (a.size() > 1 && a[0] == "lab" && a[1] == "control") ++controls;
            if (a.size() > 1 && a[0] == "analyze" && a[1] == "--all") {
                ++scored;
                for (std::size_t i = 0; i + 1 < a.size(); ++i)
                    if (a[i] == "--input" && a[i + 1].size() > 4 && a[i + 1].compare(a[i + 1].size() - 4, 4, ".mid") == 0) ++input;
            }
        }
        c.check(snaps == 2 && controls == 6 && scored == 8 && input == 8, "E59D-03",
                "bounded dry run: 2 songs + 6 controls, every one scored from SMF through --input: snapshot " + std::to_string(snaps) +
                    " control " + std::to_string(controls) + " analyze " + std::to_string(scored) + " --input " + std::to_string(input));
        int calls = 0, release = 0, composite = 0;
        for (const auto& a : root.attempts()) {
            if (str(a.find("kind")) != "call") continue;
            ++calls;
            release += str(a.find("program")) == "midigenesis_ws" && str(a.find("config")) == "release";
            const JsonValue* args = a.find("args");
            if (args && args->items.size() > 3 && args->items[0].text == "analyze")
                composite += args->items[1].text == "--all" && args->items[2].text == "--composite" && args->items[3].text == "--input";
        }
        c.check(calls > 0 && release == calls, "E59D-06", "every studio call is midigenesis_ws of the release build: " +
                std::to_string(release) + " of " + std::to_string(calls));
        c.check(composite == 8, "E59D-07", "every analyze call is `analyze --all --composite --input FILE` (D9 adds --composite): " +
                std::to_string(composite));
        JsonValue per;
        try {
            per = mgh::parseJson(mgh::readBytes(root.out() / "per-metric.json"));
        } catch (const std::exception&) {
        }
        int songs = 0;
        if (const JsonValue* rows = at(per, "rows"))
            for (const auto& x : rows->items) songs += str(x.find("reference_set")) == "songs" && !isNull(x.find("auc")) && x.find("auc");
        c.check(songs > 30 && str(at(per, "recorded.status")) == "not_estimable", "E59D-04",
                "bounded dry run: per-metric rows from the real registry (" + std::to_string(songs) + "); recorded sets not_estimable");
        JsonValue cj;
        try {
            cj = mgh::parseJson(mgh::readBytes(root.out() / "controls.json"));
        } catch (const std::exception&) {
        }
        c.check(size(at(cj, "controls")) == 6, "E59D-05", "bounded dry run: six controls listed with sha256");
    } catch (const std::exception& ex) {
        c.check(false, "E59D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
