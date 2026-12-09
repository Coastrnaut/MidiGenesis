// MG-982 (Round 7 HD) research.r6_e35_dry_run: the bounded dry run of the real E35 entry that test_e35.py ran after its
// simulated cases (bounded_dry_run, old lines 83-106; assertion map
// specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/evidence/test_e35.assertion-map.md, rows E35D-*). A
// planted root (tests/harness/entry_root.h) holds the real E35 entry, its step list scripts/experiments/e35/analysis.py
// and the planted test override PER_TOOL 2 (the old test edited `PER_TOOL = 200` to `PER_TOOL = 2` in a planted copy of
// the analysis; PER_TOOL is the entry's declared overridable constant, so the bound now comes from the planted
// scripts/experiments/e35/test-overrides.json, read back by `entry describe`). The repository's runner runs it in dry
// mode with the slot's binaries (`--dev-bin`) as a subprocess (T4). Registered only where midigenesis_ws exists (the
// Qt-free core build has no studio CLI); run without it, the program prints the old skip line and exits 0 without the
// OK line. Never the real holdout, never of record.
//   mg_core_tests r6_e35_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR [--mutate <check id>[,<id>...]]
#include "entry_root.h"
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

std::string tail(const std::string& s, std::size_t n) { return s.substr(s.size() > n ? s.size() - n : 0); }

}  // namespace

MG_TEST_MAIN_ARGS(r6_e35_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e35_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR\n");
        return 2;
    }
    // Mutation run: `--mutate <check id>` inverts that check (tests/harness/entry_run.h, MG-982 T036).
    setMutate(option(argc, argv, "--mutate"));
    if (!fs::is_regular_file(exe(t.devBin, "midigenesis_ws"))) {  // the old skip line, word for word
        std::printf("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have\n");
        return 0;
    }
    mgh::Report c("r6_e35_dry_run");
    try {
        // Old line 85: the planted analysis copy had the one line to bound; the step list takes the bound from the
        // planted test override instead, read back here.
        const std::string ovRel = "scripts/experiments/e35/test-overrides.json";
        EntryRoot root(t, work / "e35", "E35", {{ovRel, "{\"PER_TOOL\":2}"}}, false);
        const Evidence dsc = runEvidence(exe(t.devBin, "mg_evidence"),
                                         {"entry", "describe", "--entry", "E35", "--test-overrides", (root.root() / ovRel).string()});
        check(c, root.frozen() && dsc.code() == 0 && same(at(dsc.doc, "result.constants.PER_TOOL.value"), "2"), "E35D-01",
              "bounded dry run: the planted root is frozen and the bound applies (PER_TOOL 2 by the override file): " +
                  root.freezeMessage() + " " + dsc.brief());
        std::optional<JsonValue> res;
        const mgh::RunResult r = root.run(res);
        const std::string outcome = res ? str(res->find("outcome")) : "(none)";
        const std::string reason = res ? str(res->find("reason")) : "(none)";
        const bool ok = res && (outcome == "support" || outcome == "contrary" || outcome == "not_estimable");
        check(c, ok, "E35D-02", "bounded dry run: a verdict: " + outcome + " " + reason + " " + tail(r.out, 400) + " " + tail(r.err, 600));
        if (ok) {
            std::vector<std::string> gaps;
            if (const JsonValue* cov = res->find("coverage"))
                for (const auto& x : cov->items)
                    if (str(x.find("status")) != "fuzzed") gaps.push_back(str(x.find("tool")));
            std::string gapText;
            for (const auto& g : gaps) gapText += (gapText.empty() ? "" : ", ") + g;
            if (outcome == "not_estimable") {  // a real coverage gap of the build is reported, never hidden
                std::printf("dry run: census incomplete on this build, not fuzzed: [%s]\n", gapText.c_str());
                check(c, !gaps.empty() && contains(reason, "incomplete census"), "E35D-03", "bounded dry run: gap rows listed: " + reason);
            } else {
                check(c, outcome == "support" && same(at(*res, "primary.false_passes"), "0") && number(at(*res, "primary.n_units")) > 0 &&
                             gaps.empty(),
                      "E35D-04", "bounded dry run: the shipped validator rejects every oracle-invalid input: " + reason + " " +
                                     str(at(*res, "primary")));
            }
            for (const char* name : {"per-class.json", "counterexamples.json", "coverage.json"})
                check(c, fs::is_regular_file(root.out() / name), "E35D-05", std::string("bounded dry run: ") + name + " written");
            JsonValue man;
            try {
                man = mgh::parseJson(mgh::readBytes(root.out() / "manifest.json"));
            } catch (const std::exception&) {
            }
            check(c, str(man.find("mode")) == "dry", "E35D-06", "never of record: mode " + str(man.find("mode")));
        }
    } catch (const std::exception& ex) {
        c.check(false, "E35D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
