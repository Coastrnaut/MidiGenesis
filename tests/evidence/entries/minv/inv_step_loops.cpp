// evidence.r8_inv_step_loops (Round 8 MG-1016, F31-B, R8F31-AC02): a failed iteration of an entry's step loop is kept,
// never skipped. Fixture-fed: E17 recorded dev cases (tests/r6/e17/recorded.tar.gz, extracted in the build tree and
// checked against their manifest), analysed by `mg_evidence entry analyze` as a subprocess. No studio, no provider, no
// registered run, no out/. Expected values are hand-written from the recorded cases:
//   crash-seed       one seed attempt timed out: the attempt stays in the call listing, the song is valued over its
//                    paired seeds, 24 units counted and none excluded;
//   crash-song       every seed of main-12 failed: main-12 is the one excluded technical unit, 23 units counted;
//   void-crash-song  the raw table keeps main-12 as a technical_failure row.
// --mutate drop-timeout removes the timed-out attempt from the built listing before analysis (the mutant test must
// fail: a skipped attempt is caught).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <sstream>
#include <string>

namespace {

using r7e::Envelope;

bool hasTimeoutAttempt(const r7e::fs::path& run) {
    for (const auto& row : r7e::Entry::listing(run))
        if (r7e::text(row.find("exit")) == "timeout") return true;
    return false;
}

// Removes every listing row whose exit is "timeout" (mutation only).
void dropTimeoutRows(const r7e::fs::path& run) {
    const auto index = run / "recorded" / "index.jsonl";
    std::istringstream in(mgh::readBytes(index));
    std::string line, kept;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (r7e::text(r7e::parse(line).find("exit")) == "timeout") continue;
        kept += line + "\n";
    }
    mgh::writeBytes(index, kept);
}

}  // namespace

MG_TEST_MAIN_ARGS(r8_inv_step_loops, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e17");
    mgh::Report r("r8_inv_step_loops");
    if (!r.check(a.error.empty(), "INV-SL.ARGS", a.error)) return r.finish();
    if (!r.check(a.mutate.empty() || a.mutate == "drop-timeout", "INV-SL.ARGS", "unknown --mutate " + a.mutate))
        return r.finish();
    r7e::Work work(a.work);
    r7e::Entry(a, "E17").verifyFixtures(r, "INV-SL.F");

    {  // INV-SL1: the timed-out attempt is listed and the record counts every unit.
        const r7e::Entry e = r7e::rootedEntry(a, "E17", "crash-seed");
        const auto run = e.build("crash-seed", "out");
        if (a.mutate == "drop-timeout") dropTimeoutRows(run);
        const bool listed = hasTimeoutAttempt(run);
        const Envelope res = e.analyzeCase("crash-seed", run);
        r.check(res.exit == 0 && listed && res.integer("/result/result/primary/n_units") == 24 &&
                    res.count("/result/result/excluded_technical") == 0,
                "INV-SL1", "crash-seed: timed-out attempt listed, 24 units, none excluded: " + res.brief());
    }
    {  // INV-SL2: the failed song is named, not dropped.
        const r7e::Entry e = r7e::rootedEntry(a, "E17", "crash-song");
        const Envelope res = e.run("crash-song", "out");
        r.check(res.exit == 0 && r7e::join(res.strings("/result/result/excluded_technical")) == "main-12" &&
                    res.integer("/result/result/primary/n_units") == 23,
                "INV-SL2", "crash-song: main-12 excluded by name, 23 units: " + res.brief());
    }
    {  // INV-SL3: the raw table keeps the failed unit as a row.
        const r7e::Entry e = r7e::rootedEntry(a, "E17", "void-crash-song");
        const Envelope res = e.run("void-crash-song", "out");
        const auto raw = res.file("raw.json");
        bool kept = false;
        if (raw)
            if (const auto* rows = raw->find("rows"))
                for (const auto& x : rows->items)
                    kept = kept || (r7e::text(x.find("unit")) == "main-12" &&
                                    r7e::text(x.find("status")) == "technical_failure");
        r.check(kept, "INV-SL3", "void-crash-song: raw.json keeps main-12 as technical_failure: " + res.brief());
    }
    return r.finish();
}
