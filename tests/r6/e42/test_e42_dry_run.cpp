// research.r6_e42_dry_run (MG-978 Round 7 HD): the bounded dry run of the registered E42 entry, moved out of the old
// tests/r6/e42/test_e42.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The old run bounded BRIEFS to two briefs by editing the analysis; MG-941 makes BRIEFS
// non-overridable, so this run takes the 24 frozen briefs (offline parser, mock provider for the mock pipeline check)
// with RESAMPLES lowered through test-overrides.json; the missing BRIEFS override is a gap reported to the lead, never
// added here. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e42_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e42");
    mgh::Report r("r6_e42_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E42-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E42");
    // Old: the bound was the BRIEFS line of the planted analysis copy; new: RESAMPLES is overridable, BRIEFS is frozen.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.str("/result/constants/RESAMPLES/overridable") == "true" &&
                d.str("/result/constants/BRIEFS/overridable") == "false",
            "E42-098", "bounded dry run: RESAMPLES overridable, BRIEFS frozen (gap reported): " + d.brief());
    std::vector<std::string> copies = {"tests/fixtures/r6/main/songs/main-01.mgl",
                                       "tests/r6/metamorphic/briefs/manifest.json",
                                       "tests/r6/metamorphic/briefs/README.md"};
    for (int n = 1; n <= 24; ++n) {
        char name[64];
        std::snprintf(name, sizeof name, "tests/r6/metamorphic/briefs/main-%02d.json", n);
        copies.push_back(name);
    }
    const auto run = r7e::dryRun(a, "E42", copies, {}, std::string("{\"RESAMPLES\":1000}"), 840.0);
    const auto* res = run.result ? &*run.result : nullptr;
    const std::string outcome = res ? r7e::text(r7e::pointer(*res, "/outcome")) : std::string();
    const bool ok = outcome == "support" || outcome == "null" || outcome == "contrary";
    r.check(ok, "E42-105", "bounded dry run: a check verdict: " + outcome + " " + run.brief());
    if (!ok) return r.finish();
    r.check(r7e::text(r7e::pointer(*res, "/primary/n_clusters")) == "24" &&
                r7e::text(r7e::pointer(*res, "/primary/n_units")) == "240",
            "E42-109", "bounded dry run: 24 briefs x 10 pairs observed (old: 2 x 10 with BRIEFS edited)");
    bool written = true;
    for (const char* name : {"pairs.json", "agreement.json"})
        written = written && std::filesystem::is_regular_file(run.outDir / name);
    r.check(written, "E42-112", "bounded dry run: pairs.json and agreement.json written");
    bool mock = false;
    try {
        const auto pairs = mgh::parseJson(mgh::readBytes(run.outDir / "pairs.json"));
        const auto* m = pairs.find("mock");
        mock = m && m->items.size() == 2;
        if (mock)
            for (const auto& row : m->items)
                mock = mock && r7e::text(row.find("label")) == "mock" && row.find("is_model_result") &&
                       row.find("is_model_result")->kind == mgh::JsonValue::Kind::Bool &&
                       !row.find("is_model_result")->boolean;
    } catch (const std::exception&) {
    }
    r.check(mock, "E42-114", "bounded dry run: mock pipeline rows labelled");
    std::string mode;
    try {
        mode = r7e::text(mgh::parseJson(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    } catch (const std::exception&) {
    }
    r.check(mode == "dry", "E42-117", "never of record: mode " + mode);
    std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
    return r.finish();
}
