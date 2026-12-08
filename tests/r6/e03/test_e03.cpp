// research.r6_e03 (MG-784, R6-054; MG-977 Round 7 HE): the E03 parameter controllability grid, fixture-fed.
// Converted from tests/r6/e03/test_e03.py (assertion map specs/977-*/evidence/test_e03.assertion-map.md). Each planted
// case of the old simulated studio (every parameter monotone with a planted TENSION x ENERGY interaction, a flat energy,
// a reversed swing, dead density zones, a crashed and a refused realisation, a build without `studio export`, the
// runner's sign-test fallback) is a recorded run folder built from tests/r6/e03/recorded/ and analysed by
// `mg_evidence entry analyze --entry E03` as a subprocess. The recorded replies came from the old simulated `export`,
// with the `plan set` and `smf dump` replies made by the slot Release studio (the new step list calls those real
// commands; the old Sim never did). Six songs (SONGS override), so the smallest exact one-sided p is 2^-6 (the old test
// ran 24 songs for its support case, p 2^-24, and 5 for the planted ones). No studio process runs. Expected values are
// hand-written constants. The bounded real-binary dry run is research.r6_e03_dry_run (test_e03_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;
namespace fs = std::filesystem;

// Old sites with no new assertion: the pure-function checks of the old analysis helpers (edit_plan per parameter, the
// probe tracks, measure and tension_index), which the step list no longer has: the plan edits are `studio plan set`
// (tested by the studio plan suites) and the measures are part of the C++ analysis graded by the cases below.
[[maybe_unused]] const char* const kRetired[] = {"E03-edit-energy",  "E03-edit-tension", "E03-edit-density", "E03-edit-velocity",
                                "E03-probe-drums",  "E03-probe-swing",  "E03-edit-cross",   "E03-measure-swing",
                                "E03-measure-velocity", "E03-tension-index"};
const char* const kParams[] = {"density", "energy", "swing", "velocity", "tension"};
const char* const kSongs = "[\"main-01\",\"main-02\",\"main-03\",\"main-04\",\"main-05\",\"main-06\"]";

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    bool eleven = d.count(c + "PARAMS/value") == 5;
    for (const char* p : kParams) eleven = eleven && d.count(c + "PARAMS/value/" + p) == 11;
    r.check(d.exit == 0 && d.count(c + "SONGS/value") == 24 && d.count(c + "SEEDS/value") == 3 && eleven &&
                d.count(c + "CROSS/value") == 3,
            "E03-001", "FR-002 grid: 5 x 24 x 11 x 3 and 3 x 3 x 24 x 3: " + d.brief());
    std::string seeds;
    try {
        const auto man = mgh::parseJson(mgh::readBytes(e.args().src / "tests/fixtures/r6/manifest.json"));
        const auto* rs = man.find("run_seeds");
        for (std::size_t i = 0; rs && i < 3 && i < rs->items.size(); ++i) seeds += (i ? "," : "") + r7e::text(&rs->items[i]);
    } catch (const std::exception&) {
    }
    r.check(!seeds.empty() && r7e::join(d.strings(c + "SEEDS/value")) == seeds, "E03-002",
            "the 3 seeds are the first run seeds of the fixture manifest: " + seeds);
    bool fractional = false, half = false;
    for (std::size_t i = 0; i < d.count(c + "PARAMS/value/velocity"); ++i) {
        const double v = d.num(c + "PARAMS/value/velocity/" + std::to_string(i));
        fractional = fractional || (std::fmod(v, 1.0) != 0 && std::fmod(v * 10, 1.0) > 1e-9);
    }
    for (std::size_t i = 0; i < d.count(c + "PARAMS/value/energy"); ++i)
        half = half || r7e::near(d.num(c + "PARAMS/value/energy/" + std::to_string(i)), 0.5);
    r.check(fractional && half, "E03-003", "fractional levels on the grid");
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e03/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E03-180", "no network or process module imported by the step list");
    r.check(!steps.empty() && !contains(steps, std::string("r6-") + "holdout"), "E03-181", "FR-009 the step list never names the holdout");
}

void supportBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("support");  // US1-1
    if (!r.check(res.exit == 0, "E03-B00", "support: analyze exit 0: " + res.brief())) return;
    r.check(rr(res, "outcome") == "support" && r7e::near(rn(res, "primary/p_raw"), 1.0 / 64) &&
                rn(res, "primary/estimate") == 1.0,
            "E03-010", "US1-1 all monotone -> support, p 2^-6 over 6 songs: " + rr(res, "outcome") + " " + rr(res, "primary/p_raw"));
    // The result passes the runner's p-value rules (one primary p, ids, no adjusted value), through freeze result-p.
    const fs::path f = e.args().work / "e03-result-p.json";
    const auto* result = res.at("/result/result");
    mgh::writeBytes(f, result ? mgh::canonical(*result) : std::string("{}"));
    const Envelope rp = e.evidence({"freeze", "result-p", f.string(), "--entry", "E03", "--root", e.args().src.string()});
    r.check(rp.exit == 0 && rp.count("/result/problems") == 0, "E03-011",
            "the result passes the runner's check (one primary p, ids, no adjusted value): " + rp.brief());
    r.check(res.integer("/result/result/primary/n") == 6 && rn(res, "primary/mde") > 0 &&
                contains(rr(res, "primary/test"), "Wilcoxon"),
            "E03-012", "MDE stated at the achieved n 6: " + rr(res, "primary/mde") + " " + rr(res, "primary/test"));
    const auto rows = r7e::Entry::listing(res.run);
    int exports = 0, dumps = 0, plans = 0;
    for (const auto& row : rows) {
        const auto* argv = row.find("argv");
        if (!argv || argv->items.size() < 3) continue;
        const std::string a0 = argv->items[2].text;
        exports += a0 == "export";
        dumps += a0 == "smf";
        plans += a0 == "plan";
    }
    r.check(rows.size() == 1 + 6 * (64 + 192 + 192) && exports == 6 * (5 * 11 * 3 + 9 * 3) && dumps == exports &&
                plans == 6 * (5 * 11 + 9),
            "E03-013", "catalog + 384 plans + 1152 realisations, each dumped: " + std::to_string(rows.size()));
    const auto ps = res.file("per-song.json");
    std::string seeds;
    if (ps && ps->find("seeds"))
        for (const auto& s : ps->find("seeds")->items) seeds += (seeds.empty() ? "" : ",") + r7e::text(&s);
    r.check(ps && ps->find("units") && ps->find("units")->items.size() == 30 && seeds == "20261203,20261204,20261205",
            "E03-014", "per-song.json: 5 x 6 units at the three seeds: " + seeds);
    std::vector<std::string> ids;
    for (std::size_t i = 0; i < res.count("/result/result/secondaries"); ++i)
        ids.push_back(rr(res, "secondaries/" + std::to_string(i) + "/id"));
    r.check(ids.size() == 10 && std::find(ids.begin(), ids.end(), "E03.permutation.swing") != ids.end() &&
                std::find(ids.begin(), ids.end(), "E03.wilcoxon.tension") != ids.end(),
            "E03-015", "secondary ids: " + r7e::join(ids));
    r.check(rn(res, "secondary/interaction/estimate") == 2.0 && res.integer("/result/result/secondary/interaction/songs") == 6,
            "E03-016", "US2-1 planted interaction 8/4 = 2 over 6 songs: " + rr(res, "secondary/interaction/estimate"));
    bool none = res.count("/result/result/secondary/rt_c16_2") == 5;
    for (const char* p : kParams) none = none && rr(res, std::string("secondary/rt_c16_2/") + p) == "not upheld";
    r.check(none, "E03-017", "no dead zone: RT-C16-2 not upheld for every parameter");
    // The six main songs all hold drums, so no velocity probe track is added (the old 24-song case had some without).
    r.check(res.integer("/result/result/primary/by_param/swing/probe_songs") == 6 &&
                res.integer("/result/result/primary/by_param/velocity/probe_songs") == 0,
            "E03-018", "probe tracks counted (swing always; velocity only for songs without drums, none of these six)");
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("flat-energy");  // US1-2
    r.check(rr(res, "outcome") == "null" && contains(rr(res, "reason"), "energy") && rn(res, "primary/p_raw") > 0.05,
            "E03-020", "US1-2 flat parameter -> null naming it: " + rr(res, "reason"));
    res = e.run("reverse-swing");  // US1-3
    r.check(rr(res, "outcome") == "contrary" && contains(rr(res, "reason"), "swing"), "E03-023",
            "US1-3 reversed -> contrary: " + rr(res, "reason"));
    res = e.run("dead-density");  // US1-4, US2-2
    r.check(rr(res, "outcome") == "null" && contains(rr(res, "reason"), "dead zones") &&
                rr(res, "secondary/rt_c16_2/density") == "upheld",
            "E03-026", "US1-4 dead zones block support; share 0.4 > 0.25 upholds RT-C16-2: " + rr(res, "reason"));
    res = e.run("crash");  // US1-5
    r.check(rr(res, "outcome") == "not_estimable" && res.count("/result/result/coverage") == 1 &&
                rr(res, "coverage/0/status").rfind("excluded", 0) == 0 && res.count("/result/exclusions") == 1 &&
                res.str("/result/exclusions/0/unit") == "velocity|main-05-0.5|20261204",
            "E03-029", "crash excluded, counted and listed: " + rr(res, "coverage/0/status"));
    res = e.run("refuse");
    r.check(rr(res, "outcome") == "not_estimable" && rr(res, "coverage/0/status") == "refused:exit 5", "E03-032",
            "a refused realisation is an unobserved cell: " + rr(res, "coverage/0/status"));
    res = e.run("no-export");
    r.check(rr(res, "outcome") == "not_estimable" && r7e::Entry::listing(res.run).size() == 1, "E03-035",
            "no export -> not_estimable after the catalog: " + rr(res, "reason"));
    res = e.run("fallback");
    bool sign = false;
    for (std::size_t i = 0; i < res.count("/result/result/secondaries"); ++i)
        sign = sign || rr(res, "secondaries/" + std::to_string(i) + "/id") == "E03.sign.energy";
    r.check(rr(res, "outcome") == "support" && contains(rr(res, "primary/test"), "sign test") && sign, "E03-038",
            "FR-006 runner fallback -> sign test: " + rr(res, "primary/test"));
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the first `plan set` reply (call 2) without its required probe_track.
    e.missingKey(r, "support", 2, "{\"ok\": true, \"result\": {}}", "E03-K01");
    Envelope res = e.analyze(e.build("support", "raise"), {"--mode", "dry"},
                             std::string("{\"SONGS\":") + kSongs + ",\"__raise\":\"KeyError\"}");
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E03-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.analyze(e.build("support", "registered"), {"--mode", "registered"}, std::string("{\"SONGS\":") + kSongs + "}");
    r.check(res.exit == 7, "E03-R02", "test overrides are refused in registered mode: " + res.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e03, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e03");
    mgh::Report r("r6_e03");
    if (!r.check(a.error.empty(), "E03-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E03");
    e.verifyFixtures(r, "E03-F");
    settingsBlock(r, e);
    supportBlock(r, e);
    plantedBlock(r, e);
    e.o10(r, "support", "E03-O10");
    conditionBlocks(r, e);
    std::printf("retired old sites (pure Python helpers removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E03-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E03-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
