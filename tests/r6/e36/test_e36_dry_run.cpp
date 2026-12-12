// MG-982 (Round 7 HD) research.r6_e36_dry_run: the bounded dry run of the real E36 entry that test_e36.py ran after its
// simulated cases (bounded_dry_run, old lines 143-162; assertion map
// specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/evidence/test_e36.assertion-map.md, rows E36D-*). A
// planted root (tests/harness/entry_root.h) holds the real E36 entry and its step list scripts/experiments/e36/analysis.py
// unchanged (the old dry run edited nothing and planted no other file); the repository's runner runs it in dry mode with
// the slot's binaries (`--dev-bin`) as a subprocess (T4). Registered only where midigenesis_ws exists (the Qt-free core
// build has no studio CLI); run without it, the program prints the old skip line and exits 0 without the OK line.
// Never of record.
//   mg_core_tests r6_e36_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR [--mutate <check id>[,<id>...]]
#include "entry_root.h"
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

std::string tail(const std::string& s, std::size_t n) { return s.substr(s.size() > n ? s.size() - n : 0); }

}  // namespace

MG_TEST_MAIN_ARGS(r6_e36_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e36_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR\n");
        return 2;
    }
    // Mutation run: `--mutate <check id>` inverts that check (tests/harness/entry_run.h, MG-982 T036).
    setMutate(option(argc, argv, "--mutate"));
    if (!fs::is_regular_file(exe(t.devBin, "midigenesis_ws"))) {  // the old skip line, word for word
        std::printf("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have\n");
        return 0;
    }
    mgh::Report c("r6_e36_dry_run");
    try {
        EntryRoot root(t, work / "e36", "E36", {}, false);
        std::optional<JsonValue> res;
        const mgh::RunResult r = root.run(res, 540.0);  // inside the CTest TIMEOUT 600
        const std::string outcome = res ? str(res->find("outcome")) : "(none)";
        const bool good = root.frozen() && res && (outcome == "support" || outcome == "contrary");
        check(c, good, "E36D-01", "dry run: the real E36 entry completes the census: " + outcome + " " +
                                      (res ? str(res->find("reason")) : "") + " " + root.freezeMessage() + " " + tail(r.out, 400) +
                                      " " + tail(r.err, 600));
        if (good) {
            const JsonValue* sec = res->find("secondary");
            check(c, number(at(*res, "primary.n_cases")) > 100 && same(at(sec, "cases_by_source.limits"), "9")  /* MG-1101: + final_turn_tool_call */ &&
                         number(at(sec, "cases_by_source.grant")) >= 1,
                  "E36D-02", "dry run: distinct cases counted: " + str(at(sec, "cases_by_source")));
            int probed = 0, missing = 0;
            std::string statuses;
            if (const JsonValue* roles = at(sec, "roles"))
                for (const auto& x : roles->items) {
                    const std::string st = str(x.find("status"));
                    probed += st == "probed";
                    missing += st == "missing";
                    statuses += (statuses.empty() ? "" : ", ") + st;
                }
            check(c, probed >= 10 && missing == 0, "E36D-03", "dry run: every role with tools probed: [" + statuses + "]");
            check(c, near(at(sec, "determinism.cases_identical_share"), 1.0), "E36D-04", "dry run: seed repeats identical");
            check(c, fs::is_regular_file(root.out() / "cases.json"), "E36D-05", "dry run: cases.json written");
            std::set<std::string> kinds;
            for (const auto& a : root.callArgs())
                if (a.size() >= 2) kinds.insert(a[0] + " " + a[1]);
                else if (a.size() == 1) kinds.insert(a[0]);
            std::string kindText;
            for (const auto& k : kinds) kindText += (kindText.empty() ? "" : ", ") + k;
            check(c, kinds.count("toolsafety audit") && kinds.count("toolsafety propose-only") && kinds.count("toolsafety limits"),
                  "E36D-06", "dry run: the three probes called: {" + kindText + "}");
            JsonValue man;
            try {
                man = mgh::parseJson(mgh::readBytes(root.out() / "manifest.json"));
            } catch (const std::exception&) {
            }
            check(c, str(man.find("mode")) == "dry", "E36D-07", "never of record: mode " + str(man.find("mode")));
        }
    } catch (const std::exception& ex) {
        c.check(false, "E36D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
