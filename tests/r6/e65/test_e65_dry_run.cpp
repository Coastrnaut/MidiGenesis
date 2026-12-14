// MG-982 (Round 7 HE) research.r6_e65_dry_run: the dry runs of the real E65 entry that test_e65.py ran after its
// simulated cases (old lines 70-113 and 175-186; assertion map
// specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/evidence/test_e65.assertion-map.md, rows E65D-*).
// Where this build's studio catalog lists `song create` (old has_song_create), the bounded dry run: a planted root
// (tests/harness/entry_root.h) holds the real E65 entry, its step list scripts/experiments/e65/*.py, the two plan item 004
// briefs main-01 and main-02 (sidecar and song) and the planted test overrides
// scripts/experiments/e65/test-overrides.json with the old two bounds (BRIEFS main-01 and main-02; PRESET_LIMIT 1, the
// old `[:1]` of the non-default presets; the old test edited those two lines of a planted analysis copy, both are
// declared overridable now). Otherwise the registered entry on a planted root without overrides (old 181-186): without
// `song create` the analysis is not_estimable after the catalog. The repository's runner runs each in dry mode with the
// slot's binaries (T4: run_experiment.py and freeze.py as subprocesses, `--dev-bin`; the catalog probe runs
// midigenesis_ws). Registered only where midigenesis_ws exists (the Qt-free core build has no studio CLI; the old test
// printed a skip line there). Never of record.
//   mg_core_tests r6_e65_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR [--mutate <check id>[,<id>...]]
#include "entry_root.h"
#include "files.h"
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

// Old BOUNDS (test_e65.py:85-87): BRIEFS -> ["main-01", "main-02"], the non-default presets cut to the first one.
const char* const kOverrides = "{\"BRIEFS\":[\"main-01\",\"main-02\"],\"PRESET_LIMIT\":1}";
const char* const kSidecars = "tests/fixtures/r6/main/sidecars";
const char* const kSongs = "tests/fixtures/r6/main/songs";

std::string tail(const std::string& s, std::size_t n) { return s.substr(s.size() > n ? s.size() - n : 0); }

// Old has_song_create: `midigenesis_ws studio --help --json` lists the command id `song create`.
bool hasSongCreate(const fs::path& devBin) {
    const fs::path ws = exe(devBin, "midigenesis_ws");
    if (!fs::is_regular_file(ws)) return false;
    mgh::RunSpec s;
    s.program = ws.string();
    s.args = {"studio", "--help", "--json"};
    s.timeoutSeconds = 120.0;
    const mgh::RunResult r = mgh::run(s);
    try {
        const JsonValue doc = mgh::parseJson(r.out);
        if (const JsonValue* cmds = at(doc, "result.commands"))
            for (const auto& x : cmds->items)
                if (str(x.find("id")) == "song create") return true;
    } catch (const std::exception&) {
    }
    return false;
}

std::string argAfter(const std::vector<std::string>& args, const std::string& name) {
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == name) return args[i + 1];
    return std::string();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e65_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e65_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR\n");
        return 2;
    }
    setMutate(option(argc, argv, "--mutate"));
    mgh::Report c("r6_e65_dry_run");
    try {
        if (hasSongCreate(t.devBin)) {
            // T015: the bounded dry run on a planted root with this build's `studio song create`.
            std::map<std::string, std::string> files = {{"scripts/experiments/e65/test-overrides.json", kOverrides}};
            for (const char* b : {"main-01", "main-02"}) {
                files[std::string(kSidecars) + "/" + b + ".targets.json"] = EntryRoot::kCopy;
                files[std::string(kSongs) + "/" + b + ".mgl"] = EntryRoot::kCopy;
            }
            EntryRoot root(t, work / "e65", "E65", files, false);
            // Old line 93: the planted analysis had each line to bound; the step list takes the same two bounds from the
            // planted test overrides, read back through `entry describe`.
            const Evidence dsc = runEvidence(exe(t.devBin, "mg_evidence"),
                                             {"entry", "describe", "--entry", "E65", "--test-overrides",
                                              (root.root() / "scripts/experiments/e65/test-overrides.json").string()});
            check(c, root.frozen() && dsc.code() == 0 &&
                         same(at(dsc.doc, "result.constants.BRIEFS.value"), "[\"main-01\",\"main-02\"]") &&
                         same(at(dsc.doc, "result.constants.PRESET_LIMIT.value"), "1"),
                  "E65D-01", "bounded dry run: the planted root is frozen and the two bounds apply: " + root.freezeMessage() + " " +
                                 dsc.brief());
            std::optional<JsonValue> res;
            const mgh::RunResult r = root.run(res);
            check(c, res && str(res->find("outcome")) == "support", "E65D-02",
                  "bounded dry run: support (0 silent fallbacks): " + (res ? str(res->find("outcome")) : "(none)") + " " +
                      (res ? str(res->find("reason")) : "") + " " + tail(r.out, 400) + " " + tail(r.err, 400));
            const JsonValue per = runFile(root.out(), "per-preset.json");
            bool rowsOk = size(at(per, "presets")) == 2 && truthy(at(per, "presets[0].default"));
            if (const JsonValue* rows = at(per, "presets"))
                for (const auto& row : rows->items) rowsOk = rowsOk && same(row.find("observed"), "2");
            check(c, rowsOk, "E65D-03", "bounded dry run: two presets x two briefs observed: " + str(at(per, "presets")));
            check(c, res && near(at(*res, "primary.estimate"), 0.0, 0.0) && same(at(*res, "primary.n_cells"), "2"), "E65D-04",
                  "bounded dry run: 0 silent fallbacks over the 2 non-default cells");
            const std::vector<std::vector<std::string>> calls = root.callArgs();
            int creates = 0, adherences = 0;
            std::string seen;
            for (const auto& a : calls) {
                if (a.size() >= 2 && a[0] == "song" && a[1] == "create") ++creates;
                if (a.size() >= 2 && a[0] == "adherence" && a[1] == "--plan") ++adherences;
                seen += (seen.empty() ? "" : ", ") + (a.empty() ? std::string("()") : a[0] + (a.size() > 1 ? " " + a[1] : ""));
            }
            check(c, creates == 5 && adherences == 5, "E65D-05",
                  "bounded dry run: probe + 4 realisations, each scored with adherence: " + seen);
            // Old line 146 (T035): every re-targeted brief the real step list wrote differs from its plan item 004 sidecar only
            // in hints.genre, which names the cell's preset (the probe's `<brief>-none.json` has no genre).
            int retargeted = 0;
            bool genreOnly = true;
            std::string why;
            const fs::path briefs = root.out() / "briefs";
            if (fs::is_directory(briefs))
                for (const auto& de : fs::directory_iterator(briefs)) {
                    const std::string name = de.path().filename().string();
                    if (name.size() < 13 || name.compare(name.size() - 5, 5, ".json") != 0 || name.compare(7, 1, "-") != 0) continue;
                    const std::string brief = name.substr(0, 7);
                    const std::string preset = name.substr(8, name.size() - 13);
                    if (preset == "none") continue;
                    ++retargeted;
                    JsonValue got, orig;
                    try {
                        got = mgh::parseJson(mgh::readBytes(de.path()));
                        orig = mgh::parseJson(mgh::readBytes(t.repo / kSidecars / (brief + ".targets.json")));
                    } catch (const std::exception& ex) {
                        genreOnly = false;
                        why += " " + name + ": " + ex.what();
                        continue;
                    }
                    bool same1 = str(at(got, "hints.genre")) == preset && got.kind == JsonValue::Kind::Object &&
                                 orig.kind == JsonValue::Kind::Object;
                    for (const auto& kv : got.members)
                        if (kv.first != "hints")
                            same1 = same1 && orig.find(kv.first) && mgh::canonical(*orig.find(kv.first)) == mgh::canonical(kv.second);
                    for (const auto& kv : orig.members)
                        if (kv.first != "hints") same1 = same1 && got.find(kv.first) != nullptr;
                    if (!same1) why += " " + name;
                    genreOnly = genreOnly && same1;
                }
            check(c, retargeted == 4 && genreOnly, "E65D-08",
                  "re-targeting replaces the genre only: " + std::to_string(retargeted) + " re-targeted briefs;" + why);
            // Old line 149 (T035): every realisation is one seed of the 20261203 family, realised to generate.
            bool seeds = creates > 0;
            for (const auto& a : calls)
                if (a.size() >= 2 && a[0] == "song" && a[1] == "create")
                    seeds = seeds && argAfter(a, "--seed") == "20261203" && argAfter(a, "--until") == "generate";
            check(c, seeds, "E65D-09", "one seed of the 20261203 family, realised to generate: " + seen);
        } else {
            // Old lines 181-186: the registered entry on this build (dry run, never of record), no `song create`.
            EntryRoot root(t, work / "e65-registered", "E65", {}, false);
            std::optional<JsonValue> res;
            const mgh::RunResult r = root.run(res);
            check(c, root.frozen() && res && str(res->find("outcome")) == "not_estimable" && contains(str(res->find("reason")), "song create"),
                  "E65D-06", "dry run without song create -> not_estimable: " + root.freezeMessage() + " " + tail(r.out, 400) + " " +
                                 tail(r.err, 400));
            const std::vector<std::vector<std::string>> calls = root.callArgs();
            check(c, calls.size() == 1 && calls[0] == std::vector<std::string>{"--help"}, "E65D-07",
                  "the catalog is the only studio call: " + std::to_string(calls.size()) + " calls");
        }
    } catch (const std::exception& ex) {
        check(c, false, "E65D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
