// MG-976 (Round 7 HD) research.r6_e06_dry_run: the bounded dry run of the real E06 entry that test_e06.py ran after
// its simulated cases (assertion map specs/976-.../evidence/test_e06.assertion-map.md, rows E06D-*). A planted root
// (tests/harness/entry_root.h) holds the real E06 entry with its recorded frozen hash, the frozen cases.json, the songs
// main-01 and main-02, the validated-methods list and the planted test override CASE_IDS naming four frozen pairs on
// those songs (adjacent locks on and disjoint, CLI and MCP: the old SIZES and SONG_IDS edit of a planted analysis copy,
// which the step list no longer holds); the repository's runner runs it in dry mode with the slot's binaries as a
// subprocess (T4). Registered only where midigenesis_ws and midigenesis_ws_mcp exist (the Qt-free core build has
// neither). Never of record.
//   mg_core_tests r6_e06_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR [--mutate e06_dry_run-inv-1]
#include "entry_root.h"
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

MG_TEST_MAIN_ARGS(r6_e06_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e06_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR\n");
        return 2;
    }
    // Mutation run: `--mutate e06_dry_run-inv-1` adds a second disjoint pair, as the old test's mutated bound does.
    const bool mutate = option(argc, argv, "--mutate") == "e06_dry_run-inv-1";
    mgh::Report c("r6_e06_dry_run");
    try {
        // adjacent locks on CLI and MCP, disjoint CLI and MCP, all on main-01 or main-02 (cases.json order)
        std::vector<std::string> ids = {"E06-0002", "E06-0152", "E06-0607", "E06-0795"};
        if (mutate) ids.push_back("E06-0618");
        const std::string ov = "{\"CASE_IDS\":" + strs(ids) + "}";
        EntryRoot root(t, work / "e06", "E06",
                       {{"scripts/experiments/e06/test-overrides.json", ov},
                        {"scripts/experiments/e06/cases.json", EntryRoot::kCopy},
                        {"scripts/experiments/validated_methods.json", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/songs/main-01.mgl", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/songs/main-02.mgl", EntryRoot::kCopy}},
                       true);
        const Evidence dsc = runEvidence(exe(t.devBin, "mg_evidence"), {"entry", "describe", "--entry", "E06", "--test-overrides",
                                                                    (root.root() / "scripts/experiments/e06/test-overrides.json").string()});
        c.check(root.frozen() && dsc.code() == 0 && size(at(dsc.doc, "result.constants.CASE_IDS.value")) == 4, "E06D-01",
                "bounded dry run: the planted root is frozen and the bound applies (CASE_IDS names four frozen pairs on main-01 "
                "and main-02): " + root.freezeMessage() + " " + dsc.brief().substr(0, 400));
        std::optional<JsonValue> res;
        const mgh::RunResult r = root.run(res, 840);
        JsonValue rows;
        try {
            rows = mgh::parseJson(mgh::readBytes(root.out() / "cases-result.json"));
        } catch (const std::exception&) {
        }
        const std::string outcome = res ? str(res->find("outcome")) : "(none)";
        bool observed = rows.items.size() == 4;
        std::string statuses;
        for (const auto& x : rows.items) {
            observed = observed && str(x.find("status")) == "observed";
            statuses += " " + str(x.find("status"));
        }
        c.check((outcome == "support" || outcome == "null" || outcome == "contrary") && observed, "E06D-02",
                "bounded dry run: 4 pairs observed: " + outcome + (res ? " " + str(res->find("reason")) : "") + statuses + " " +
                    r.out.substr(r.out.size() > 400 ? r.out.size() - 400 : 0) + " " + r.err.substr(r.err.size() > 800 ? r.err.size() - 800 : 0));
        std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
        bool intact = !rows.items.empty();
        for (const auto& x : rows.items)
            intact = intact && truthy(x.find("committed")) && truthy(x.find("concurrent_present")) && truthy(x.find("own_present")) &&
                     truthy(x.find("locked_intact"));
        c.check(intact, "E06D-03", "bounded dry run: adjacent and disjoint proposals commit, nothing lost, locks intact");
        bool propose = false, promote = false, grants = true, lockAdd = false;
        int calls = 0, release = 0, removeOverride = 0, removes = 0;
        for (const auto& a : root.attempts()) {
            const std::string kind = str(a.find("kind"));
            if (kind == "mcp") {
                propose = propose || str(a.find("tool")) == "song.propose";
                promote = promote || str(a.find("tool")) == "song.promote";
                grants = grants && same(a.find("grants"), "[\"--grant-propose\",\"--grant-merge\",\"main\"]");
            } else if (kind == "call") {
                ++calls;
                release += str(a.find("program")) == "midigenesis_ws" && str(a.find("config")) == "release";
                const JsonValue* args = a.find("args");
                if (args && args->items.size() >= 2 && args->items[0].text == "lock") {
                    lockAdd = lockAdd || args->items[1].text == "add";
                    if (args->items[1].text == "remove") {
                        ++removes;
                        for (const auto& x : args->items) removeOverride += x.text == "--allow-lock-override";
                    }
                }
            }
        }
        c.check(propose && promote && grants, "E06D-04", "bounded dry run: MCP calls logged with the launch grants");
        c.check(lockAdd, "E06D-05", "bounded dry run: the person's lock step logged");
        c.check(calls > 0 && release == calls && removeOverride == removes, "E06D-06",
                "every studio call is midigenesis_ws of the release build (" + std::to_string(release) + " of " + std::to_string(calls) +
                    ") and every lock remove passes --allow-lock-override (" + std::to_string(removeOverride) + " of " +
                    std::to_string(removes) + ")");
        JsonValue man;
        try {
            man = mgh::parseJson(mgh::readBytes(root.out() / "manifest.json"));
        } catch (const std::exception&) {
        }
        c.check(str(at(man, "mode")) == "dry", "E06D-07", "never of record: mode " + str(at(man, "mode")));
    } catch (const std::exception& ex) {
        c.check(false, "E06D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
