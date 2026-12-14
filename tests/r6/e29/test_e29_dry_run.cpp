// MG-976 (Round 7 HD) research.r6_e29_dry_run: the bounded dry run of the real E29 entry that test_e29.py ran with
// `--dry` (assertion map specs/976-.../evidence/test_e29.assertion-map.md, rows E29D-*). A planted root
// (tests/harness/entry_root.h) holds the real E29 entry, its recorded frozen hash, one plan item 004 brief (main-01 plan and
// targets sidecar), the step list's corpus files and the planted test overrides (SONG_IDS one brief); the repository's
// runner runs it in dry mode with the slot's binaries and one seed as a subprocess (T4). Registered only where
// midigenesis_ws exists (the Qt-free core build has no studio CLI). Never of record.
//   mg_core_tests r6_e29_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR [--mutate e29_dry_run-inv-1]
#include "entry_root.h"
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

// The runner with one seed (the old `p.run("--seeds", "20261203", dev_bin=...)`); EntryRoot::run takes no seeds.
mgh::RunResult runOneSeed(const EntryRoot::Tools& t, const EntryRoot& root) {
    mgh::RunSpec s;
    s.program = t.python;
    s.args = {"-I", (t.repo / "scripts/experiments/run_experiment.py").string(), "E29", "--root", root.root().string(),
              "--dev-bin", t.devBin.string(), "--seeds", "20261203"};
    s.workingDir = root.root().parent_path().string();
    s.timeoutSeconds = 860;
    return mgh::run(s);
}

JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(mgh::readBytes(p));
    } catch (const std::exception&) {
        return JsonValue();
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e29_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e29_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR\n");
        return 2;
    }
    // Mutation run: `--mutate e29_dry_run-inv-1` bounds the run to two briefs with only main-01 planted, as the old
    // test's mutated BOUNDS line does.
    const bool mutate = option(argc, argv, "--mutate") == "e29_dry_run-inv-1";
    mgh::Report c("r6_e29_dry_run");
    try {
        // The old test bounded the planted analysis by editing its SONG_IDS line; the step list takes the same bound
        // from the planted test overrides.
        const std::string ov = mutate ? "{\"SONG_IDS\":[\"main-01\",\"main-02\"]}" : "{\"SONG_IDS\":[\"main-01\"]}";
        std::map<std::string, std::string> files = {{"scripts/experiments/e29/test-overrides.json", ov},
                                                    {"tests/fixtures/r6/main/songs/main-01.mgl", EntryRoot::kCopy},
                                                    {"tests/fixtures/r6/main/sidecars/main-01.targets.json", EntryRoot::kCopy}};
        for (const char* rel : {"scripts/experiments/stats.py", "scripts/experiments/corpus.py", "scripts/experiments/corpus_sources.json",
                                "scripts/experiments/prompt_attributes.json", "scripts/experiments/validated_methods.json"})
            files[rel] = EntryRoot::kCopy;
        EntryRoot root(t, work / "e29", "E29", files, true);  // the recorded hash (freeze never re-judges it)
        const Evidence dsc = runEvidence(exe(t.devBin, "mg_evidence"), {"entry", "describe", "--entry", "E29", "--test-overrides",
                                                                    (root.root() / "scripts/experiments/e29/test-overrides.json").string()});
        c.check(root.frozen() && dsc.code() == 0 && same(at(dsc.doc, "result.constants.SONG_IDS.value"), "[\"main-01\"]"), "E29D-01",
                "bounded dry run: the planted root is frozen and the one-brief bound applies: " + root.freezeMessage() + " " + dsc.brief());
        const mgh::RunResult r = runOneSeed(t, root);
        const JsonValue res = readJson(root.out() / "result.json");
        const std::string outcome = str(res.find("outcome"));
        const std::string reason = str(res.find("reason"));
        c.check(outcome == "support" || outcome == "null" || outcome == "contrary" || outcome == "not_estimable", "E29D-02",
                "bounded dry run: an outcome word: " + outcome + " " + reason + " " + r.out.substr(r.out.size() > 400 ? r.out.size() - 400 : 0) +
                    " " + r.err.substr(r.err.size() > 800 ? r.err.size() - 800 : 0));
        std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
        c.check(!outcome.empty() && (outcome != "not_estimable" || contains(reason, "not testable on this fixture set")), "E29D-03",
                "one brief: only the census can make it not_estimable: " + reason);
        bool all = true;
        for (const char* f : {"anytime-curves.json", "stop-rules.json", "repair-vs-resample.json", "traces.jsonl", "objective-seam-ids.json"})
            all = all && fs::is_regular_file(root.out() / f);
        c.check(all, "E29D-04", "bounded dry run wrote the anytime curves, stop rules, repair-vs-resample, traces and seam ids");
        std::set<std::string> arms;
        bool okAll = true;
        long long oEvals = -1, nonO = 0;
        if (fs::is_regular_file(root.out() / "traces.jsonl")) {
            std::istringstream in(mgh::readBytes(root.out() / "traces.jsonl"));
            std::string l;
            while (std::getline(in, l)) {
                if (l.empty()) continue;
                const JsonValue tr = mgh::parseJson(l);
                const std::string arm = str(tr.find("arm"));
                arms.insert(arm);
                okAll = okAll && str(tr.find("status")) == "ok" && number(tr.find("evaluations")) >= 1;
                if (arm == "O") oEvals = static_cast<long long>(number(tr.find("evaluations")));
                else ++nonO;
            }
        }
        c.check(arms == std::set<std::string>{"L", "R", "G", "S", "O", "L24"} && okAll, "E29D-05",
                "every arm ran on the real studio auto commands");
        c.check(oEvals == 12, "E29D-06", "O holds 12 realisations: " + std::to_string(oEvals));
        const JsonValue man = readJson(root.out() / "manifest.json");
        c.check(str(man.find("mode")) == "dry", "E29D-07", "never of record: mode " + str(man.find("mode")));
        const long long runs = nonO + 11 + 1;  // O: S plus 11 single runs; 1 rerun-census cell
        c.check(same(at(man, "songs.count"), std::to_string(runs)), "E29D-08",
                "FR-009 one exported song kept per realised run: " + std::to_string(runs));
        // The old simulated host's assertions, read from the real run's attempts (the step list's calls)
        int calls = 0, release = 0, setups = 0, setupRelease = 0, exports = 0, exportOk = 0, verbs = 0;
        for (const auto& a : root.attempts()) {
            const std::string kind = str(a.find("kind"));
            if (kind == "setup") {
                ++setups;
                setupRelease += str(a.find("config")) == "release";
            }
            if (kind != "call") continue;
            ++calls;
            release += str(a.find("program")) == "midigenesis_ws" && str(a.find("config")) == "release";
            std::vector<std::string> args;
            if (const JsonValue* x = a.find("args"))
                for (const auto& i : x->items) args.push_back(i.text);
            if (args.empty()) continue;
            const bool autoVerb = args.size() > 1 && args[0] == "auto" && (args[1] == "run" || args[1] == "log" || args[1] == "curve");
            verbs += autoVerb || args[0] == "export";
            if (args[0] == "export") {
                ++exports;
                std::string format, branch;
                for (std::size_t i = 0; i + 1 < args.size(); ++i) {
                    if (args[i] == "--format") format = args[i + 1];
                    if (args[i] == "--branch") branch = args[i + 1];
                }
                exportOk += format == "mid" && branch.rfind("auto/run-", 0) == 0;
            }
        }
        c.check(setups > 0 && setupRelease == setups, "E29D-10",
                "every workspace import is a release setup call: " + std::to_string(setupRelease) + " of " + std::to_string(setups));
        c.check(calls > 0 && release == calls, "E29D-11",
                "every studio call is midigenesis_ws of the release build: " + std::to_string(release) + " of " + std::to_string(calls));
        c.check(exports == runs && exportOk == exports, "E29D-12",
                "every song export is `export --format mid --branch auto/run-N`: " + std::to_string(exportOk) + " of " + std::to_string(exports));
        c.check(calls > 0 && verbs == calls, "E29D-13",
                "every studio call is auto run, auto log, auto curve or the song export: " + std::to_string(verbs) + " of " + std::to_string(calls));
    } catch (const std::exception& ex) {
        c.check(false, "E29D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
