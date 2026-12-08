// research.r6_e52_dry_run (MG-977 Round 7 HE): the bounded dry run of the registered E52 entry, moved out of the old
// tests/r6/e52/test_e52.py (its T008 block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry with the slot binaries on a planted root holding
// the committed dev split (key- and contra- files) and the theory fixture manifest; the bounds (dev split, LIMIT 2, K1
// at 4 bars, 200 resamples, follow bar 0.90) go only through test-overrides.json, never by editing the analysis. Three
// runs as before: no validated-method registry (not_run), the repository's registry (not_run: the seed clusters are
// below the validated minimum 12) and a planted registry (test only) with every method validated. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e52_dry_run, int argc, char** argv) {
    namespace fs = std::filesystem;
    const r7e::Args a = r7e::parseArgs(argc, argv, "e52");
    mgh::Report r("r6_e52_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E52-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E52");
    // Old: five planted analysis line edits; new: the overridable constants.
    const r7e::Envelope d = e.describe();
    bool over = d.exit == 0;
    for (const char* k : {"SPLIT", "LIMIT", "PRIMARY_BARS", "RESAMPLES", "FOLLOW_BAR"})
        over = over && d.str(std::string("/result/constants/") + k + "/overridable") == "true";
    r.check(over, "E52-240", "bounded dry run: SPLIT, LIMIT, PRIMARY_BARS, RESAMPLES and FOLLOW_BAR are overridable: " + d.brief());
    const std::string dev = "tests/r6/theory/fixtures/dev";
    std::vector<std::string> copies = {"tests/r6/theory/fixtures/manifest.json"};
    std::error_code ec;
    for (const auto& de : fs::directory_iterator(a.src / dev, ec)) {
        const std::string n = de.path().filename().string();
        if (n.rfind("key-", 0) == 0 || n.rfind("contra-", 0) == 0) copies.push_back(dev + "/" + n);
    }
    const std::string ov = "{\"SPLIT\":\"dev\",\"LIMIT\":2,\"PRIMARY_BARS\":4,\"RESAMPLES\":200,\"FOLLOW_BAR\":0.9}";
    const auto field = [](const r7e::DryRun& run, const std::string& p) {
        return run.result ? r7e::text(r7e::pointer(*run.result, p)) : std::string();
    };
    // E52 was frozen before the MG-708 margin rule: every planted root keeps its recorded hash.
    const std::pair<std::string, std::string> frozen = {"scripts/experiments/frozen.json", r7e::recordedFrozen(a, "E52")};
    auto run = r7e::dryRun(a, "E52", copies, {frozen}, ov);
    r.check(field(run, "/outcome") == "not_run" && field(run, "/reason").find("method_not_validated") != std::string::npos,
            "E52-252", "method gate: no validated methods -> not_run: " + field(run, "/reason") + " " + run.brief());
    // The repository's registry (MG-721): cluster_bootstrap_ci is validated from 12 clusters; the bounded run has fewer.
    const std::string real = mgh::readBytes(a.src / "scripts" / "experiments" / "validated_methods.json");
    if (!real.empty()) {
        run = r7e::dryRun(a, "E52", copies, {frozen, {"scripts/experiments/validated_methods.json", real}}, ov);
        r.check(field(run, "/outcome") == "not_run" && field(run, "/reason").find("below 12 clusters") != std::string::npos,
                "E52-258", "MG-721 registry: the seed clusters are below the validated minimum 12: " + field(run, "/reason"));
    }
    // Planted registry (test only): every method of the entry and of the repository's registry validated; the bounded
    // run has few clusters, so cluster_bootstrap_ci needs one.
    std::vector<std::string> methods = d.strings("/result/methods");
    if (!real.empty()) {
        const auto doc = r7e::parse(real);
        if (const auto* m = doc.find("methods"))
            for (const auto& [k, v] : m->members) methods.push_back(k);
    }
    std::string planted = "{\"schema\": \"midigenesis.r6.validated_methods.v1\", \"methods\": {";
    std::vector<std::string> seen;
    for (const auto& m : methods) {
        bool dup = false;
        for (const auto& s : seen) dup = dup || s == m;
        if (dup) continue;
        planted += std::string(seen.empty() ? "" : ", ") + "\"" + m + "\": {\"status\": \"validated\", \"evidence\": \"planted (test only)\"" +
                   (m == "cluster_bootstrap_ci" ? ", \"min_clusters\": 1" : "") + "}";
        seen.push_back(m);
    }
    planted += "}}";
    run = r7e::dryRun(a, "E52", copies, {frozen, {"scripts/experiments/validated_methods.json", planted}}, ov);
    const std::string outcome = field(run, "/outcome");
    r.check(outcome == "support" || outcome == "null" || outcome == "contrary" || outcome == "not_estimable", "E52-268",
            "bounded dry run: a valid result: " + outcome + " " + run.brief());
    int keyCalls = 0;
    for (const auto& args : run.callArgs()) keyCalls += args.size() >= 2 && args[0] == "theory" && args[1] == "key";
    r.check(keyCalls >= 20, "E52-271", "bounded dry run: passages estimated: " + std::to_string(keyCalls) + " calls");
    std::printf("dry run (not of record): outcome %s: %s\n", outcome.c_str(), field(run, "/reason").c_str());
    return r.finish();
}
