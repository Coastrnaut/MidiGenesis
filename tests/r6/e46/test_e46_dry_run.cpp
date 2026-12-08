// MG-982 (Round 7 HE) research.r6_e46_dry_run: the bounded dry run of the real E46 entry that test_e46.py ran after its
// simulated cases (bounded_dry_run, old lines 84-110; assertion map
// specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/evidence/test_e46.assertion-map.md, rows E46D-*). A
// planted root (tests/harness/entry_root.h) holds the real E46 entry, its step list scripts/experiments/e46/*.py and the
// planted test overrides scripts/experiments/e46/test-overrides.json with the old four bounds (GRID smoke, 2 iterations,
// BARS 8 and 16, TRACKS 1 and 2; the old test edited those four lines of a planted analysis copy, they are declared
// overridable now). The repository's runner runs it in dry mode with the slot's binaries (T4: run_experiment.py and
// freeze.py as subprocesses, `--dev-bin`). Registered only where midigenesis_ws exists (the Qt-free core build has no
// studio CLI; the old test printed a skip line there). Never of record.
//   mg_core_tests r6_e46_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR [--mutate <check id>[,<id>...]]
#include "entry_root.h"
#include "files.h"
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

// Old BOUNDS (test_e46.py:84-85): GRID "full" -> "smoke", ITERATIONS 30 -> 2, BARS -> (8, 16), TRACKS -> (1, 2).
const char* const kOverrides = "{\"GRID\":\"smoke\",\"ITERATIONS\":2,\"BARS\":[8,16],\"TRACKS\":[1,2]}";

std::string tail(const std::string& s, std::size_t n) { return s.substr(s.size() > n ? s.size() - n : 0); }

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e46_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e46_dry_run --repo DIR --python EXE --dev-bin DIR --work DIR\n");
        return 2;
    }
    setMutate(option(argc, argv, "--mutate"));
    mgh::Report c("r6_e46_dry_run");
    try {
        // Old line 91: the planted analysis had each line to bound; the step list takes the same four bounds from the
        // planted test overrides, read back through `entry describe`.
        EntryRoot root(t, work / "e46", "E46", {{"scripts/experiments/e46/test-overrides.json", kOverrides}}, false);
        const Evidence dsc = runEvidence(exe(t.devBin, "mg_evidence"), {"entry", "describe", "--entry", "E46", "--test-overrides",
                                                                    (root.root() / "scripts/experiments/e46/test-overrides.json").string()});
        check(c, root.frozen() && dsc.code() == 0 && str(at(dsc.doc, "result.constants.GRID.value")) == "smoke" &&
                     same(at(dsc.doc, "result.constants.ITERATIONS.value"), "2") &&
                     same(at(dsc.doc, "result.constants.BARS.value"), "[8,16]") &&
                     same(at(dsc.doc, "result.constants.TRACKS.value"), "[1,2]"),
              "E46D-01", "bounded dry run: the planted root is frozen and the four bounds apply: " + root.freezeMessage() + " " +
                             dsc.brief());
        std::optional<JsonValue> res;
        const mgh::RunResult r = root.run(res);
        const bool ok = res && str(res->find("outcome")) == "support";
        check(c, ok, "E46D-02", "bounded dry run: support on the smoke grid: " + (res ? str(res->find("outcome")) : "(none)") + " " +
                                    (res ? str(res->find("reason")) : "") + " " + tail(r.out, 400) + " " + tail(r.err, 600));
        if (ok) {
            const JsonValue* est = at(*res, "primary.estimate");
            const bool isFloat = est && est->kind == JsonValue::Kind::Number && est->text.find_first_of(".eE") != std::string::npos;
            check(c, same(at(*res, "primary.n_units"), "4") && isFloat, "E46D-03",
                  "bounded dry run: 4 cells, a pipeline slope: " + str(at(*res, "primary")));
            check(c, endsWith(str(at(*res, "secondary.labels.load")), "without load control") &&
                         truthy(at(*res, "secondary.labels.host.logical_processors")),
                  "E46D-04", "bounded dry run: labelled without load control with the logical processor count");
            bool files = true;
            std::string missing;
            for (const char* n : {"cells.tsv", "bench-census-1.json", "bench-census-2.json"})
                if (!fs::is_regular_file(root.out() / n)) {
                    files = false;
                    missing += std::string(" ") + n;
                }
            check(c, files, "E46D-05", "bounded dry run: cells.tsv and both raw reports written; missing:" + missing);
            std::string dev;
            try {
                dev = mgh::readBytes(root.out() / "deviations.md");
            } catch (const std::exception&) {
            }
            check(c, contains(dev, "process invocation per cell"), "E46D-06", "bounded dry run: deviations.md lists the bench mismatch");
            const JsonValue man = runFile(root.out(), "manifest.json");
            check(c, str(man.find("mode")) == "dry", "E46D-07", "never of record: mode " + str(man.find("mode")));
        }
    } catch (const std::exception& ex) {
        check(c, false, "E46D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
