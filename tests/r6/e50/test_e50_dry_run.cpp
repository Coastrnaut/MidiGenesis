// research.r6_e50_dry_run (MG-979 Round 7 HD): the bounded dry run of the registered E50 entry, moved out of the old
// tests/r6/e50/test_e50.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry on a planted root (three development songs from
// tests/fixtures/mgl/genres as the SONGS folder, the taxonomy and the repairer files, E50 recorded in frozen.json with the
// repository's hash) with the slot binaries, bounded to three codes through test-overrides.json (MAX_CODES is an
// overridable constant), never by editing the analysis. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <system_error>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e50_dry_run, int argc, char** argv) {
    namespace fs = std::filesystem;
    const r7e::Args a = r7e::parseArgs(argc, argv, "e50");
    mgh::Report r("r6_e50_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E50-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E50");
    // Old: the planted analysis copy had the MAX_CODES line to edit; new: MAX_CODES is an overridable constant.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.isNull("/result/constants/MAX_CODES/value") &&
                d.str("/result/constants/MAX_CODES/overridable") == "true",
            "E50-105", "bounded dry run: MAX_CODES (None) is overridable: " + d.brief());
    // E50 was recorded in the repository's frozen.json before the MG-708 margin rule; the planted root carries that record.
    const auto frozen = r7e::parse(mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json"));
    const std::string recorded = r7e::text(r7e::pointer(frozen, "/entries/E50"));
    const std::string plantedFrozen =
        "{\n  \"schema\": \"" + r7e::text(frozen.find("schema")) + "\",\n  \"runner_version\": \"" +
        r7e::text(frozen.find("runner_version")) + "\",\n  \"entries\": {\n    \"E50\": \"" + recorded +
        "\"\n  },\n  \"claim_table_rules\": {\n    \"path\": \"docs/lab/engineering/rounds/round6/claim-table-rules.md\",\n"
        "    \"sha256\": null\n  }\n}";
    std::vector<std::pair<std::string, std::string>> writes = {{"scripts/experiments/frozen.json", plantedFrozen}};
    for (const char* song : {"pop.mgl", "rock.mgl", "trap.mgl"})  // development songs, never the 24 R6-004 songs
        writes.emplace_back(std::string("tests/fixtures/r6/main/songs/") + song,
                            mgh::readBytes(a.src / "tests" / "fixtures" / "mgl" / "genres" / song));
    const auto run = r7e::dryRun(a, "E50",
                                 {"scripts/experiments/validated_methods.json", "tests/r6/mgl/taxonomy/taxonomy.json",
                                  "src/mgl/repair_turn.cpp", "include/midigenesis/mgl/repair_turn.h"},
                                 writes, std::string("{\"MAX_CODES\":3}"), 1500.0);
    std::error_code ec;
    std::string after;
    if (fs::is_regular_file(run.root / "scripts" / "experiments" / "frozen.json", ec))
        after = r7e::text(r7e::pointer(r7e::parse(mgh::readBytes(run.root / "scripts" / "experiments" / "frozen.json")),
                                       "/entries/E50"));
    r.check(recorded.size() == 64 && after == recorded, "E50-114",
            "the repository's frozen.json records E50 with its entry hash (the planted freeze keeps it): " + run.freeze);
    const auto at = [&](const std::string& p) { return run.result ? r7e::text(r7e::pointer(*run.result, p)) : std::string(); };
    r.check(at("/outcome") == "not_estimable" && at("/reason").find("reachable codes") != std::string::npos, "E50-124",
            "bounded dry run: three codes -> not_estimable (fewer than 25): " + at("/outcome") + " " + at("/reason") + " " +
                run.brief());
    std::set<std::string> codes;
    bool pins = false;
    if (fs::is_regular_file(run.outDir / "items.json", ec)) {
        const auto items = r7e::parse(mgh::readBytes(run.outDir / "items.json"));
        if (const auto* v = items.find("items"))
            for (const auto& it : v->items) codes.insert(r7e::text(it.find("code")));
        if (const auto* rp = items.find("repairer")) {
            pins = !rp->members.empty();
            for (const auto& [k, v] : rp->members) pins = pins && !v.text.empty();
        }
    }
    r.check(codes.size() == 3 && pins, "E50-127", "bounded dry run: three reachable codes with the repairer pin");
    std::set<std::string> kinds;
    for (const auto& args : run.callArgs())
        if (args.size() >= 2) kinds.insert(args[0] + " " + args[1]);
    r.check(kinds.count("mgl diagnostics") && kinds.count("mgl validate"), "E50-130",
            "bounded dry run: registry and validate calls made: " + std::to_string(kinds.size()) + " kinds");
    std::string mode;
    if (fs::is_regular_file(run.outDir / "manifest.json", ec))
        mode = r7e::text(r7e::parse(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    r.equal(mode, std::string("dry"), "E50-132");
    std::printf("dry run (not of record): outcome %s: %s\n", at("/outcome").c_str(), at("/reason").c_str());
    return r.finish();
}
