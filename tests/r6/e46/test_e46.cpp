// MG-982 (Round 7 HE) research.r6_e46: the E46 performance scaling census, fixture-fed. Converted from test_e46.py
// (assertion map specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/evidence/test_e46.assertion-map.md).
// The old simulated studio's planted mg.bench.v1 reports (median = c * notes^k gives slope k; census 2 10% slower;
// superlinear, zero, missing, failed and absent cells; no bench run; a timeout) become run folders built here with
// tests/harness/entry_run.h (catalog, then two `bench run` census calls) and are fed to
// `mg_evidence entry analyze --entry E46` as a subprocess. No studio process runs. Offline only, never of record.
//   mg_core_tests r6_e46 --mg-evidence EXE --repo DIR --work DIR [--mutate e46_<group>-inv-<n> or <check id>[,<id>...]]
#include "entry_run.h"
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;
using mgh::readBytes;
using mgh::writeBytes;

namespace {

const std::vector<int> kBars = {8, 16, 32, 64, 128, 256, 512};
const std::vector<int> kTracks = {1, 2, 4, 8, 16};
// T039: STAGES, LOAD and NOT_MEASURABLE are read from `entry describe` (g_stages fills from describe STAGES); the
// hand-written literals below are only the expected values those reads are compared with (E46-22).
const char* const kExpectStages = "[\"mgl_compile\",\"analyze_all\",\"critic\",\"export_smf\",\"export_musicxml\",\"pipeline\"]";
const char* const kExpectLoad = "single-process timings taken without load control";
const std::vector<std::string> kExpectNotMeasurable = {"metric_set_ablation", "peak_working_set_per_cell", "point_160x8", "realism_points"};
std::vector<std::string> g_stages;
const std::map<std::string, double> kExponent = {{"mgl_compile", 1.0}, {"analyze_all", 0.8}, {"critic", 0.5},
                                                 {"export_smf", 1.0}, {"export_musicxml", 0.9}, {"pipeline", 0.95}};
std::string g_mutate;

struct Plant {
    std::map<std::string, double> exp;
    std::tuple<int, int, std::string> drop{0, 0, ""}, fail{0, 0, ""}, zero{0, 0, ""};
    std::pair<int, int> skipCell{0, 0};
    std::string outcome = "ok";
    bool noNotes = false;  // condition 10 (E46-C10-2): every cell without its required `notes` key
};

std::string report(int census, const Plant& p) {
    std::vector<std::string> cells;
    for (const int b : kBars)
        for (const int t : kTracks) {
            if (std::make_pair(b, t) == p.skipCell) continue;
            const int notes = 8 * b * t;
            std::vector<std::pair<std::string, std::string>> stages;
            for (const auto& s : g_stages) {
                if (std::make_tuple(b, t, s) == p.drop) continue;
                const double k = p.exp.count(s) ? p.exp.at(s) : kExponent.count(s) ? kExponent.at(s) : 1.0;
                const double med = std::make_tuple(b, t, s) == p.zero ? 0.0 : 0.01 * std::pow(notes, k) * (census == 2 ? 1.1 : 1.0);
                stages.push_back({s, obj({{"median_ms", num(med)}, {"p95_ms", num(med * 1.2)}, {"samples", "30"},
                                          {"ok", std::make_tuple(b, t, s) == p.fail ? "false" : "true"}})});
            }
            std::vector<std::pair<std::string, std::string>> cell = {{"bars", std::to_string(b)}, {"tracks", std::to_string(t)}};
            if (!p.noNotes) cell.push_back({"notes", std::to_string(notes)});
            cell.push_back({"stages", obj(stages)});
            cells.push_back(obj(cell));
        }
    return obj({{"schema", q("mg.bench.v1")}, {"grid", q("full")}, {"warmup", "2"}, {"iterations", "30"}, {"seed", "20261203"},
                {"build", obj({{"compiler", q("MSVC 19.51")}, {"preset", q("windows-msvc-ninja")}, {"source_commit", q("abc")}})},
                {"host", obj({{"cpu", q("planted cpu")}, {"logical_processors", "32"}, {"ram_bytes", "1"}, {"os", q("Windows")}})},
                {"load", obj({{"recorded", "false"}, {"note", q("no load figure")}})}, {"comparable", "true"}, {"cells", list(cells)},
                {"engines", "[{\"id\":\"e1\",\"median_ms\":0.05,\"ok\":true}]"}, {"peak_working_set_bytes", std::to_string(1000 + census)},
                {"invocation", "1"}, {"invocations", "1"}, {"outcome", q(p.outcome)}, {"failed_stages", "[]"}, {"warnings", "[]"}});
}

struct Case {
    std::string name;
    std::map<int, Plant> plants;
    int crash = 0;  // census number answered by a timeout
    bool bench = true;
    std::string help;  // condition 10 (E46-C10-1): another catalog reply
};

fs::path build(const fs::path& work, const Case& cs) {
    RunFolder run(work, "case-" + cs.name);
    const int help = run.ok({"--help"}, !cs.help.empty() ? cs.help
                                        : cs.bench ? "{\"commands\":[{\"id\":\"bench run\"}]}" : "{\"commands\":[{\"id\":\"export\"}]}");
    std::vector<std::string> calls;
    if (cs.bench)
        for (int n = 1; n <= 2; ++n) {
            const std::vector<std::string> argv = {"bench", "run", "--params", "{\"grid\":\"full\",\"warmup\":2,\"iterations\":30}"};
            const Plant p = cs.plants.count(n) ? cs.plants.at(n) : Plant{};
            calls.push_back(std::to_string(n == cs.crash ? run.raw(argv, "\"timeout\"", "") : run.ok(argv, report(n, p))));
        }
    run.steps(obj({{"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())}, {"entry", q("E46")}, {"release", "true"},
                   {"help_call", std::to_string(help)}, {"census_calls", list(calls)}}));
    run.finish();
    return run.dir();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e46, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    setMutate(g_mutate);  // T036: per-check --mutate <check id>; the group hooks below stay
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e46 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e46");
    try {
        const Evidence dsc = describe(exe, "E46");
        const JsonValue* k = at(dsc.doc, "result.constants");
        bool dev = false;
        if (const JsonValue* d = at(k, "DEVIATIONS.value"))
            for (const auto& x : d->items) dev = dev || contains(x.text, "process invocation per cell");
        check(c, dsc.code() == 0 && size(at(k, "BARS.value")) * size(at(k, "TRACKS.value")) == 35 && same(at(k, "ITERATIONS.value"), "30") &&
                    same(at(k, "WARMUP.value"), "2") && same(at(k, "CENSUSES.value"), "2"),
                "E46-01", "E46 grid 7 x 5, 30 iterations, 2 warm-ups, two censuses: " + dsc.brief());
        check(c, dev, "E46-02", "DEVIATIONS lists the bench mismatch");
        if (const JsonValue* st = at(k, "STAGES.value"))
            for (const auto& x : st->items) g_stages.push_back(x.text);
        const std::string load = str(at(k, "LOAD.value"));
        std::vector<std::string> notMeasurable;
        if (const JsonValue* nmv = at(k, "NOT_MEASURABLE.value"))
            for (const auto& kv : nmv->members) notMeasurable.push_back(kv.first);
        check(c, same(at(k, "STAGES.value"), kExpectStages) && load == kExpectLoad && notMeasurable == kExpectNotMeasurable, "E46-22",
              "describe STAGES, LOAD and NOT_MEASURABLE keys are the registered values: " + str(at(k, "STAGES.value")) + " " + load +
                  " " + str(at(k, "NOT_MEASURABLE.value")));

        Case sup{"support"};
        if (g_mutate == "e46_primary-inv-1") sup.plants[1].exp["pipeline"] = 1.2;
        const fs::path base = build(work, sup);
        Evidence e = analyze(exe, "E46", base);
        const JsonValue* res = e.result();
        check(c, str(at(res, "outcome")) == "support" && near(at(res, "primary.estimate"), 0.95, 1e-6) && same(at(res, "primary.n_units"), "35") &&
                    near(at(res, "primary.range[0]"), 0.95, 1e-6) && near(at(res, "primary.range[1]"), 0.95, 1e-6),
                "E46-03", "US1-1 support, pipeline slope 0.95 with its range over both censuses: " + e.brief());
        bool slopes = true;
        for (const auto& [s, kk] : kExponent) slopes = slopes && near(at(member(at(res, "secondary.stage_slopes"), s), "slopes[0]"), kk, 1e-6);
        check(c, slopes, "E46-04", "US1-1 every stage has its slope");
        std::string tsv;
        try {
            tsv = readBytes(base / "cells.tsv");
        } catch (const std::exception&) {
        }
        int lines = 0;
        for (const char ch : tsv) lines += ch == '\n';
        check(c, fs::exists(base / "bench-census-1.json") && fs::exists(base / "bench-census-2.json") && lines == 2 + 2 * 35 * 6 &&
                    contains(tsv.substr(0, tsv.find('\n')), "without load control"),
                "E46-05", "cells.tsv (labelled, 420 rows) and both raw reports written: " + std::to_string(lines));
        check(c, str(at(res, "secondary.labels.load")) == load &&
                    same(at(res, "secondary.labels.host.logical_processors"), "32") && truthy(at(res, "secondary.labels.build.compiler")) &&
                    same(at(res, "secondary.logical_processors"), "32"),
                "E46-06", "US1-4 labels: no load control, host, build");
        check(c, !at(res, "primary.p_raw") && !at(res, "primary.interval") && str(at(res, "primary.mde")).rfind("not_applicable", 0) == 0,
                "E46-07", "no p, no interval");
        bool shares = size(at(res, "secondary.stage_share")) == 2;
        if (const JsonValue* sh = at(res, "secondary.stage_share"))
            for (const auto& x : sh->items) {
                double sum = 0;
                for (const auto& [n, v] : x.members) sum += std::stod(v.text);
                shares = shares && std::fabs(sum - 1) < 1e-4 && !x.find("pipeline");
            }
        check(c, shares, "E46-08", "US2-1 shares of the five component stages sum to 1 per census");
        bool rr = !g_stages.empty();
        for (const auto& s : g_stages) {
            const JsonValue* r = member(at(res, "secondary.repeat_ratio"), s);
            rr = rr && near(at(r, "median"), 1.1, 1e-6) && same(at(r, "cells"), "35");
        }
        check(c, rr, "E46-09", "US2-1 repeat ratio census 2 / census 1 per stage");
        check(c, same(at(res, "secondary.slope_above_1"), "[]"), "E46-10", "no stage above slope 1");
        bool nm = !notMeasurable.empty();
        for (const auto& key : notMeasurable)
            nm = nm && str(at(member(at(res, "secondary"), key), "status")) == "not_estimable" &&
                 truthy(at(member(at(res, "secondary"), key), "reason"));
        check(c, nm, "E46-11", "US2-3 unmeasurable secondaries not_estimable with reasons");
        check(c, same(at(res, "secondary.peak_working_set_per_invocation"), "[1001,1002]"), "E46-12", "peak working set per invocation");

        Case sl{"superlinear"};
        sl.plants[1].exp["analyze_all"] = 1.3;
        sl.plants[2].exp["analyze_all"] = 1.25;
        e = analyze(exe, "E46", build(work, sl));
        check(c, str(at(e.result(), "outcome")) == "support" && same(at(e.result(), "secondary.slope_above_1"), "[\"analyze_all\"]") &&
                    near(at(e.result(), "secondary.stage_slopes.analyze_all.range[0]"), 1.25, 1e-9) &&
                    near(at(e.result(), "secondary.stage_slopes.analyze_all.range[1]"), 1.3, 1e-9),
                "E46-13", "US2-2 superlinear stage listed, outcome stays support: " + str(at(e.result(), "secondary.slope_above_1")));
        Case one{"one-census"};
        one.plants[2].exp["critic"] = 1.4;
        e = analyze(exe, "E46", build(work, one));
        check(c, same(at(e.result(), "secondary.slope_above_1"), "[]"), "E46-14", "a slope above 1 in one census only is not listed");
        Case zero{"zero"};
        zero.plants[1].zero = {8, 1, "critic"};
        e = analyze(exe, "E46", build(work, zero));
        check(c, str(at(e.result(), "outcome")) == "support" &&
                    size(at(e.result(), "secondary.stage_slopes.critic.left_out")) == 1 &&
                    same(at(e.result(), "secondary.stage_slopes.critic.left_out[0].census"), "1") &&
                    same(at(e.result(), "secondary.stage_slopes.critic.left_out[0].notes"), "64") &&
                    near(at(e.result(), "secondary.stage_slopes.critic.left_out[0].median_ms"), 0.0),
                "E46-15", "a zero median left out of the fit and listed: " + str(at(e.result(), "secondary.stage_slopes.critic.left_out")));
        Case drop{"drop"};
        drop.plants[2].drop = {64, 4, "critic"};
        e = analyze(exe, "E46", build(work, drop));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "census 2: cell 64x4 stage critic"),
                "E46-16", "US1-2 missing stage -> void, named: " + e.brief());
        Case fail{"fail"};
        fail.plants[1].fail = {512, 16, "pipeline"};
        e = analyze(exe, "E46", build(work, fail));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "512x16 stage pipeline"), "E46-17",
                "failed stage -> void: " + e.brief());
        Case sf{"stage-failed"};
        sf.plants[1].outcome = "stage_failed";
        e = analyze(exe, "E46", build(work, sf));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "stage_failed"), "E46-18",
                "bench stage_failed -> void: " + e.brief());
        Case sk{"skip"};
        sk.plants[1].skipCell = {128, 2};
        e = analyze(exe, "E46", build(work, sk));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "cell 128x2 absent"), "E46-19",
                "absent cell -> void: " + e.brief());
        Case nb{"no-bench"};
        nb.bench = false;
        e = analyze(exe, "E46", build(work, nb));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "bench run") &&
                    truthy(at(e.result(), "coverage")),
                "E46-20", "US1-3 no bench run -> not_estimable with coverage: " + e.brief());
        Case to{"timeout"};
        to.crash = 2;
        e = analyze(exe, "E46", build(work, to));
        bool listed = false;
        if (const JsonValue* cv = at(e.result(), "coverage"))
            for (const auto& x : cv->items) listed = listed || same(&x, "{\"census\":2,\"status\":\"excluded:timeout\"}");
        check(c, str(at(e.result(), "outcome")) == "not_estimable" &&
                    same(at(e.record(), "exclusions"), "[{\"unit\":\"census 2\",\"reason\":\"timeout\"}]") && listed,
                "E46-21", "timeout excluded, listed, void: " + e.brief());

        // T037 condition 10 (evidence/contract-check.md, E46 keys): a required studio key removed from a planted reply
        // is exit 5 entry.validation.missing_key naming the key and the recorded file. 1: a catalog command without its
        // `id` (call 1); 2: the census 1 report's cells without `notes` (call 2; read after the void checks).
        Case k1{"c10-catalog-id"};
        k1.help = "{\"commands\":[{\"name\":\"bench run\"}]}";
        e = analyze(exe, "E46", build(work, k1));
        check(c, e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "id") &&
                     contains(e.errorMessage(), "call-0001.json"),
              "E46-C10-1", "condition 10: a catalog command without id exits 5 naming key and file: " + e.brief());
        Case k2{"c10-notes"};
        k2.plants[1].noNotes = true;
        e = analyze(exe, "E46", build(work, k2));
        check(c, e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "notes") &&
                     contains(e.errorMessage(), "call-0002.json"),
              "E46-C10-2", "condition 10: bench cells without notes exit 5 naming key and file: " + e.brief());

        o10Block(c, exe, "E46", [&](const std::string& n) { return build(work, {n}); }, "", "E46", 2);
        raiseBlock(c, exe, "E46", base, work, "E46", "ZeroDivisionError");
        offlineBlock(c, repo, "scripts/experiments/e46/analysis.py", "E46-OFFLINE", g_mutate == "e46_offline-inv-1");
        freezeBlock(c, exe, repo, "E46");
    } catch (const std::exception& ex) {
        check(c, false, "E46-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
