// research.r6_e04_dry_run (MG-980 Round 7 HE): the bounded real-binary runs of the registered E04 entry, moved out of
// the old tests/r6/e04/test_e04.py (its T007 RealCtx run and its planted-root dry run) because they need the Qt studio
// binaries (registered only if(TARGET midigenesis_ws)). The repository's runner runs the entry with the slot binaries
// on a planted root holding dev songs as main-01..24 (research S10: tests/fixtures/mgl/genres, never the 24 plan item 004
// songs), the seed fixture, the genre folder and the recorded-source list (copied as a file only: the recorded
// sources are absent from the planted root, so source c is not estimable; no recorded data is read). The bounds (two
// songs, two transforms, two levels) go only through test-overrides.json, never by editing the analysis. E04 was frozen
// before MG-708, so the planted root keeps its recorded hash. Two runs: with the repository's validated-method registry
// (the real plant, detect and screen replies) and without it (refused at the method gate). Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e04_dry_run, int argc, char** argv) {
    namespace fs = std::filesystem;
    const r7e::Args a = r7e::parseArgs(argc, argv, "e04");
    mgh::Report r("r6_e04_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E04-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E04");
    const r7e::Envelope d = e.describe();
    bool over = d.exit == 0;
    for (const char* k : {"BRIEFS", "USE_TRANSFORMS", "LEVELS", "RESAMPLES"})
        over = over && d.str(std::string("/result/constants/") + k + "/overridable") == "true";
    r.check(over, "E04-190", "bounded runs: BRIEFS, USE_TRANSFORMS, LEVELS and RESAMPLES are overridable: " + d.brief());
    const char* const dev[] = {"pop.mgl", "rock.mgl", "trap.mgl"};
    std::vector<std::pair<std::string, std::string>> writes = {{"scripts/experiments/frozen.json", r7e::recordedFrozen(a, "E04")}};
    for (int i = 0; i < 24; ++i) {
        char name[64];
        std::snprintf(name, sizeof name, "tests/fixtures/r6/main/songs/main-%02d.mgl", i + 1);
        writes.emplace_back(name, mgh::readBytes(a.src / "tests/fixtures/mgl/genres" / dev[i % 3]));
    }
    std::vector<std::string> copies = {"scripts/experiments/corpus_sources.json",
                                       "tests/fixtures/r6/main/planted-transform-seeds.json"};
    std::error_code ec;
    for (const auto& de : fs::directory_iterator(a.src / "tests/fixtures/mgl/genres", ec))
        if (de.path().extension() == ".mgl") copies.push_back("tests/fixtures/mgl/genres/" + de.path().filename().string());
    const std::string ov = "{\"BRIEFS\":[\"main-02\",\"main-13\"],\"USE_TRANSFORMS\":[\"transpose\",\"fragment\"],\"LEVELS\":[1,2]}";
    const auto field = [](const r7e::DryRun& run, const std::string& p) {
        return run.result ? r7e::text(r7e::pointer(*run.result, p)) : std::string();
    };
    // The analysis's own result, before the runner's result checks: what the old in-process `mod.analyze(RealCtx)` call
    // returned. The runner keeps the run folder (steps.json and the files the step list wrote) but drops its state, so
    // `mg_evidence entry analyze --entry E04 --mode dry` runs again on that folder with the planted root and bounds.
    std::optional<r7e::Envelope> own;
    const auto analyseOwn = [&](const r7e::DryRun& run) {
        r7e::Args b = a;
        b.src = run.root;
        own = r7e::Entry(b, "E04").analyze(run.outDir, {"--mode", "dry"}, ov);
    };
    const auto analysisField = [&](const r7e::DryRun&, const std::string& p) {
        return own ? own->str("/result/result" + p) : std::string();
    };

    // Old T007: the bounded real run (2 songs x 2 transforms x 2 levels) on the real studio commands.
    std::vector<std::string> withReg = copies;
    withReg.push_back("scripts/experiments/validated_methods.json");
    auto run = r7e::dryRun(a, "E04", withReg, writes, ov);
    analyseOwn(run);
    if (analysisField(run, "/outcome").empty()) std::printf("entry analyze on the run folder: %s\n", own ? own->brief().c_str() : "");
    // Two songs are two clusters: the runner's cluster-count check (validated_methods.json cluster_bootstrap_ci
    // min_clusters 12, MG-721) refuses the bounded result, which the old in-process call never passed through. The
    // analysis result is checked as the old test did, and the runner's verdict is that result or exactly that refusal.
    const std::string outcome = analysisField(run, "/outcome");
    const std::string verdict = field(run, "/outcome"), runWhy = field(run, "/reason");
    const bool boundRefusal = verdict == "not_run" && runWhy.rfind("method_not_validated: cluster_bootstrap_ci below", 0) == 0;
    r.check((outcome == "support" || outcome == "contrary" || outcome == "null") &&
                analysisField(run, "/primary/n") == "2" && (verdict == outcome || boundRefusal),
            "E04-196", "bounded real run: primary over 2 songs: analysis " + outcome + ", runner " + verdict + " " + runWhy +
                           " " + run.brief());
    std::size_t cases = 0;
    try {
        const auto cj = mgh::parseJson(mgh::readBytes(run.outDir / "cases.json"));
        cases = cj.find("cases") ? cj.find("cases")->items.size() : 0;
    } catch (const std::exception&) {
    }
    std::string bad;
    for (const auto& x : run.attempts)
        if (r7e::text(x.find("kind")) == "exclusion") {
            const std::string why = r7e::text(x.find("reason"));
            if (why.find("crash") != std::string::npos || why.find("adapter") != std::string::npos)
                bad += r7e::text(x.find("unit")) + " " + why + "; ";
        }
    r.check(cases == 8 && bad.empty(), "E04-200",
            "bounded real run: 8 cases, no crash or adapter exclusion: " + std::to_string(cases) + " " + bad);
    std::string mode;
    try {
        mode = r7e::text(mgh::parseJson(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    } catch (const std::exception&) {
    }
    r.check(mode == "dry", "E04-202", "never of record: mode " + mode);
    std::printf("bounded real run (dev, never of record): outcome %s, motif recall %s\n", outcome.c_str(),
                analysisField(run, "/secondary/recall/motif/estimate").c_str());

    // Old planted-root dry run: without validated_methods.json the run is refused at the method gate, and every method
    // it names is validated in the repository's registry (MG-721), so the run of record passes the gate.
    run = r7e::dryRun(a, "E04", copies, writes, ov);
    const std::string reason = field(run, "/reason");
    r.check(field(run, "/outcome") == "not_run" && reason.find("method_not_validated") != std::string::npos, "E04-206",
            "planted dry run without the registry -> not_run: method_not_validated: " + reason + " " + run.brief());
    std::vector<std::string> named;
    const auto colon = reason.find(':');
    std::string rest = colon == std::string::npos ? std::string() : reason.substr(colon + 1);
    for (std::size_t start = 0; start <= rest.size();) {
        const auto comma = rest.find(',', start);
        std::string x = rest.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        const auto b = x.find_first_not_of(' '), t = x.find_last_not_of(' ');
        if (b != std::string::npos) named.push_back(x.substr(b, t - b + 1));
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    std::string unvalidated;
    try {
        const auto vm = mgh::parseJson(mgh::readBytes(a.src / "scripts/experiments/validated_methods.json"));
        for (const auto& m : named) {
            const auto* row = r7e::pointer(vm, "/methods/" + m);
            if (!row || r7e::text(row->find("status")) != "validated") unvalidated += m + " ";
        }
    } catch (const std::exception&) {
        unvalidated = "(no registry)";
    }
    r.check(!named.empty() && unvalidated.empty(), "E04-208",
            "every entry method is validated in validated_methods.json: " + r7e::join(named) + " -> " + unvalidated);
    return r.finish();
}
