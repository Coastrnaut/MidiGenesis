// research.r6_e15_entry_1..4 (MG-981 Round 7 HE): the AC3 real-entry dry run of the registered E15 entry, moved out of
// the old tests/r6/e15/test_e15.py --part entry<K> (chore C31: one dev song and brief per shard, in parallel). The
// repository's runner runs the entry with the slot binaries and the endpoint poller on a planted root holding the K-th
// song and brief in name order (dry runs skip the fixture-set check; the run of record uses all 24 of each). The
// expectation follows the catalog this build reports, split into arms by the entry's own plan step on the run's
// recorded catalog: arm A = every catalogued command on the song, the flow and mock arms = the brief when the catalog
// offers them; an arm the catalog lacks is one coverage row. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <set>
#include <string>
#include <system_error>
#include <vector>

namespace {

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

std::vector<std::string> sortedNames(const std::filesystem::path& dir, const std::string& ext) {
    std::vector<std::string> v;
    std::error_code ec;
    for (const auto& de : std::filesystem::directory_iterator(dir, ec))
        if (de.path().extension() == ext) v.push_back(de.path().filename().string());
    std::sort(v.begin(), v.end());
    return v;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e15_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e15");
    mgh::Report r("r6_e15");  // the old shards' pass line (r6_e15: OK)
    int k = 0;
    for (int i = 1; i + 1 < argc; ++i)
        if (std::strcmp(argv[i], "--part") == 0) k = std::atoi(argv[i + 1]);
    if (!r.check(a.error.empty() && !a.devBin.empty() && k >= 1 && k <= 4, "E15-DARGS",
                 a.error + " (--dev-bin and --part 1..4 required)"))
        return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E15");
    const auto songs = sortedNames(a.src / "tests/fixtures/r6/main/songs", ".mgl");
    const auto briefs = sortedNames(a.src / "tests/fixtures/r6/main/briefs", ".md");
    if (!r.check(songs.size() >= 4 && briefs.size() >= 4, "E15-D00", "four dev songs and briefs to plant"))
        return r.finish();
    const std::string song = songs[static_cast<std::size_t>(k - 1)], brief = briefs[static_cast<std::size_t>(k - 1)];
    const std::vector<std::string> copies = {"tests/fixtures/r6/main/songs/" + song,
                                             "tests/fixtures/r6/main/briefs/" + brief};
    const auto run = r7e::dryRun(a, "E15", copies, {}, std::nullopt, 3300.0);
    const auto field = [&](const std::string& p) {
        return run.result ? r7e::text(r7e::pointer(*run.result, p)) : std::string();
    };

    // The arms of this build's catalog (the entry's plan step on the run's recorded catalog).
    const r7e::Envelope plan = e.evidence({"entry", "step", "--entry", "E15", "--step", "plan", "--run",
                                           run.outDir.string(), "--mode", "dry", "--root", run.root.string()});
    std::size_t nA = 0, measured = 0;
    for (std::size_t i = 0; i < plan.count("/result/result/units"); ++i) {
        const std::string unit = plan.str("/result/result/units/" + std::to_string(i) + "/unit");
        if (unit.rfind("catalog:", 0) == 0) ++nA;
        else ++measured;
    }
    std::set<std::string> wantMissing;
    for (std::size_t i = 0; i < plan.count("/result/result/missing"); ++i)
        wantMissing.insert(plan.str("/result/result/missing/" + std::to_string(i) + "/status"));
    const std::set<std::string> missingKinds = {"no_song_flow_command", "no_provider_command"};

    std::size_t gotMissing = 0;
    std::set<std::string> gotKinds;
    bool onlyMissingCatalog = true;
    const auto* cov = run.result ? r7e::pointer(*run.result, "/coverage") : nullptr;
    const std::size_t covN = cov ? cov->items.size() : 0;
    for (std::size_t i = 0; i < covN; ++i) {
        const std::string st = r7e::text(cov->items[i].find("status")), unit = r7e::text(cov->items[i].find("unit"));
        if (missingKinds.count(st)) {
            ++gotMissing;
            gotKinds.insert(st);
        } else if (unit.rfind("catalog:", 0) == 0) {
            onlyMissingCatalog = false;
        }
    }
    r.check(run.result && plan.exit == 0 && nA > 0 && gotMissing == wantMissing.size() && gotKinds == wantMissing &&
                field("/outcome") == (covN ? "not_estimable" : "support") && onlyMissingCatalog,
            "E15-D01", "AC3 coverage follows the catalog (" + std::to_string(nA) + " commands, missing " +
                           r7e::join(std::vector<std::string>(wantMissing.begin(), wantMissing.end())) + "): " + run.brief());
    std::size_t armA = 0;
    if (const auto* arms = run.result ? r7e::pointer(*run.result, "/primary/by_arm") : nullptr)
        for (const auto& [name, v] : arms->members)
            if (name.rfind("catalog:", 0) == 0) armA += static_cast<std::size_t>(std::atoll(r7e::text(v.find("units")).c_str()));
    r.check(field("/primary/endpoints_owned") == "0" && field("/primary/canary_egress") == "0" && armA == nA, "E15-D02",
            "arm A measured on 1 song x " + std::to_string(nA) + " commands with 0 endpoints: " + std::to_string(armA));
    std::size_t calls = 0, polled = 0, quiet = 0;
    for (const auto& x : run.attempts) {
        if (r7e::text(x.find("kind")) != "call") continue;
        const auto* args = x.find("args");
        if (args && args->items.size() == 1 && args->items[0].text == "--help") continue;
        ++calls;
        const auto* poll = x.find("poll");
        const auto* eps = x.find("endpoints");
        if (eps && poll && r7e::text(poll->find("interval_ms")) == "100" &&
            std::atoll(r7e::text(poll->find("bound_sweeps")).c_str()) >= 1)
            ++polled;
        if (eps && eps->items.empty()) ++quiet;
    }
    r.check(calls == nA + measured && polled == calls, "E15-D03",
            "every product call polled (100 ms tables and the Bound sweep): " + std::to_string(polled) + " of " +
                std::to_string(nA + measured));
    r.check(calls > 0 && quiet == calls, "E15-D04", "no studio CLI process owned an endpoint");
    std::error_code ec;
    const std::string text = std::filesystem::is_regular_file(run.outDir / "result.json", ec)
                                 ? mgh::readBytes(run.outDir / "result.json") : std::string();
    r.check(!text.empty() && !contains(text, "Summer Signal") && !contains(text, "radio-friendly"), "E15-D05",
            "FR-008 on the real run");
    const std::string dev = std::filesystem::is_regular_file(run.outDir / "deviations.md", ec)
                                ? mgh::readBytes(run.outDir / "deviations.md") : std::string();
    r.check(contains(dev, "GetExtendedTcpTable") && contains(dev, "preregistration deviation") &&
                contains(dev, "-State Bound") && contains(dev, "svchost"),
            "E15-D06", "method note in deviations.md");
    r.check(run.result && r7e::pointer(*run.result, "/secondary/diagnostic_imports/binaries/midigenesis_ws.exe"),
            "E15-D07", "import-table diagnostic line for the studio CLI");
    return r.finish();
}
