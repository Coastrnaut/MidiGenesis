// MG-982 (Round 7 HE) research.r6_e65: the E65 preset check, fixture-fed. Converted from test_e65.py (assertion map
// specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/evidence/test_e65.assertion-map.md). Each simulated
// studio case of the old test (support, silent fallback, announced fallback, a preset below the default, no genre
// block, a crash, no `song create`) becomes a run folder built here with tests/harness/entry_run.h in the step list's
// call order (catalog, the probe realisation and its adherence, then `song create` and `adherence` per preset and
// brief) and is fed to `mg_evidence entry analyze --entry E65` (and `entry step --step presets`) as a subprocess.
// The plan's test size: two briefs (BRIEFS override). No studio process runs. Offline only, never of record.
//   mg_core_tests r6_e65 --mg-evidence EXE --repo DIR --work DIR [--mutate e65_<group>-inv-<n> or <check id>[,<id>...]]
#include "entry_run.h"
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;
using mgh::readBytes;
using mgh::writeBytes;

namespace {

const std::vector<std::string> kBriefs = {"main-01", "main-02"};
const std::vector<std::string> kPresets = {"pop", "lofi", "progressive_trance"};  // default first
const char* const kOverrides = "{\"BRIEFS\":[\"main-01\",\"main-02\"]}";
std::string g_mutate;

struct Case {
    std::string name;
    bool create = true;
    std::string silent, announced, crash, fail;  // "preset|brief"
    bool noBlock = false;
    std::string help;      // condition 10 (E65-C10-1): another catalog reply
    bool noProbe = false;  // condition 10 (E65-C10-2): steps.json without its required `probe` row
};

// One realisation (song create) and, when it succeeded, its adherence call; returns the steps.json row.
std::string cell(RunFolder& run, const Case& cs, const std::string& preset, const std::string& brief) {
    const std::string unit = preset + "|" + brief;
    const std::string bf = "briefs/" + brief + "-" + preset + ".json";
    const std::vector<std::string> create = {"song", "create", "--brief", bf, "--seed", "20261203", "--until", "generate"};
    int cc = 0;
    if (unit == cs.crash) {
        cc = run.raw(create, "3221225477", "");
        return obj({{"preset", q(preset)}, {"brief", q(brief)}, {"create_call", std::to_string(cc)}, {"adherence_call", "null"}});
    }
    if (cs.noBlock) {
        cc = run.ok(create, "{\"step\":\"generate\"}");
    } else {
        const std::string used = unit == cs.silent || unit == cs.announced ? "pop" : preset;
        cc = run.ok(create, obj({{"genre", obj({{"requested", q(preset)}, {"used", q(used)}, {"default", q("pop")},
                                                {"available", strs(kPresets)},
                                                {"fallback_announced", unit == cs.announced ? "true" : "false"}})}}));
    }
    const int ac = run.ok({"adherence", "--plan", "songs/" + brief + ".mgl", "--brief", bf},
                          obj({{"outcome", q(unit == cs.fail ? "fail" : "pass")}}));
    return obj({{"preset", q(preset)}, {"brief", q(brief)}, {"create_call", std::to_string(cc)}, {"adherence_call", std::to_string(ac)}});
}

fs::path build(const fs::path& work, const Case& cs) {
    RunFolder run(work, "case-" + cs.name);
    const int help = run.ok({"--help"}, !cs.help.empty() ? cs.help
                                        : cs.create ? "{\"commands\":[{\"id\":\"song create\"}]}" : "{\"commands\":[{\"id\":\"info\"}]}");
    std::vector<std::pair<std::string, std::string>> top = {{"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())},
                                                            {"entry", q("E65")}, {"help_call", std::to_string(help)}};
    if (cs.create) {
        Case probeCase = cs;
        probeCase.crash = probeCase.silent = probeCase.announced = probeCase.fail = "";
        const std::string probe = cell(run, probeCase, "pop", kBriefs[0]);
        if (!cs.noProbe) top.push_back({"probe", probe});
        std::vector<std::string> cells;
        const bool limited = g_mutate == "e65_cells-inv-1";
        for (std::size_t p = 0; p < (limited ? 2 : kPresets.size()); ++p)
            for (const auto& b : kBriefs) cells.push_back(cell(run, cs, kPresets[p], b));
        top.push_back({"cells", list(cells)});
    }
    run.steps(obj(top));
    run.finish();
    return run.dir();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e65, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    setMutate(g_mutate);  // T036: per-check --mutate <check id>; the group hooks below stay
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e65 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e65");
    const std::string ov = overridesFile(work, "e65", kOverrides);
    try {
        const Evidence dsc = describe(exe, "E65");
        const JsonValue* k = at(dsc.doc, "result.constants");
        check(c, dsc.code() == 0 && size(at(k, "BRIEFS.value")) == 24 && same(at(k, "PRESETS_EXPECTED.value"), "23") &&
                    same(at(k, "SEED.value"), "20261203"),
                "E65-01", "E65 sizes and seed: " + dsc.brief());

        const fs::path base = build(work, {"support"});
        Evidence e = analyze(exe, "E65", base, ov);
        const JsonValue* res = e.result();
        check(c, str(at(res, "outcome")) == "support" && same(at(res, "primary.estimate"), "0") &&
                    same(at(res, "primary.n_cells"), g_mutate == "e65_cells-inv-2" ? "6" : "4"),
                "E65-02", "US1-1 support, 0 silent, 2 x 2 cells: " + e.brief());
        const JsonValue pp = runFile(base, "per-preset.json");
        check(c, same(at(pp, "presets_found"), "2") && str(at(pp, "presets[0].preset")) == "pop" &&
                    str(at(pp, "presets[1].preset")) == "lofi" && str(at(pp, "presets[2].preset")) == "progressive_trance" &&
                    size(at(pp, "presets")) == 3,
                "E65-03", "per-preset.json: default first, then the non-default presets: " + str(at(pp, "presets")));
        check(c, str(at(res, "secondary.deviation")).rfind("2 non-default", 0) == 0, "E65-04",
                "a preset count other than 23 is a deviation: " + str(at(res, "secondary.deviation")));
        check(c, str(at(res, "primary.mde")).rfind("not_applicable", 0) == 0 && !at(res, "primary.interval") &&
                    !at(res, "primary.p_raw"),
                "E65-05", "check: no interval, no p");
        const Evidence st = step(exe, "E65", "presets", base, ov);
        check(c, st.code() == 0 && contains(st.r.out, "\"progressive_trance\"") && contains(st.r.out, "\"lofi\""),
                "E65-06", "step presets answers the default and the non-default presets from the probe: " + st.brief());

        Case sil{"silent"};
        sil.silent = "lofi|main-02";
        e = analyze(exe, "E65", build(work, sil), ov);
        check(c, str(at(e.result(), "outcome")) == "contrary" &&
                    same(at(e.result(), "primary.silent_cells"), "[{\"preset\":\"lofi\",\"brief\":\"main-02\",\"used\":\"pop\"}]"),
                "E65-07", "US1-2 silent fallback named: " + e.brief());
        Case ann{"announced"};
        ann.announced = "lofi|main-01";
        const fs::path annRun = build(work, ann);
        e = analyze(exe, "E65", annRun, ov);
        const JsonValue app = runFile(annRun, "per-preset.json");
        check(c, str(at(e.result(), "outcome")) == "support" && same(at(app, "presets[1].announced"), "1") &&
                    same(at(app, "presets[1].silent"), "0"),
                "E65-08", "US1-3 announced fallback counted, not silent: " + str(at(app, "presets[1]")));
        Case fl{"fail"};
        fl.fail = "progressive_trance|main-01";
        e = analyze(exe, "E65", build(work, fl), ov);
        check(c, same(at(e.result(), "secondary.below_default"), "[\"progressive_trance\"]"), "E65-09",
                "a preset below the default's rate is named: " + e.brief());
        Case nb{"no-block"};
        nb.noBlock = true;
        e = analyze(exe, "E65", build(work, nb), ov);
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && truthy(at(e.result(), "coverage")), "E65-10",
                "US1-4 no genre block -> not_estimable: " + e.brief());
        Case cr{"crash"};
        cr.crash = "lofi|main-01";
        e = analyze(exe, "E65", build(work, cr), ov);
        int bad = 0;
        if (const JsonValue* cov = at(e.result(), "coverage"))
            for (const auto& x : cov->items) bad += str(x.find("status")) != "observed";
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && size(at(e.record(), "exclusions")) >= 1 && bad == 1, "E65-11",
                "crash excluded and listed: " + e.brief());
        Case nc{"no-create"};
        nc.create = false;
        e = analyze(exe, "E65", build(work, nc), ov);
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "song create"), "E65-12",
                "no song create -> not_estimable after the catalog only: " + e.brief());

        // T037 condition 10 (evidence/contract-check.md, E65 keys): a required key removed is exit 5
        // entry.validation.missing_key naming the key and the file. 1: a catalog command without its `id` (call 1);
        // 2: steps.json without the `probe` row (read before any cell).
        Case k1{"c10-catalog-id"};
        k1.help = "{\"commands\":[{\"name\":\"song create\"}]}";
        e = analyze(exe, "E65", build(work, k1), ov);
        check(c, e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "id") &&
                     contains(e.errorMessage(), "call-0001.json"),
              "E65-C10-1", "condition 10: a catalog command without id exits 5 naming key and file: " + e.brief());
        Case k2{"c10-probe"};
        k2.noProbe = true;
        e = analyze(exe, "E65", build(work, k2), ov);
        check(c, e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "probe") &&
                     contains(e.errorMessage(), "steps.json"),
              "E65-C10-2", "condition 10: steps.json without probe exits 5 naming key and file: " + e.brief());

        o10Block(c, exe, "E65", [&](const std::string& n) { return build(work, {n}); }, ov, "E65", 2);
        raiseBlock(c, exe, "E65", base, work, "E65", "KeyError");
        offlineBlock(c, repo, "scripts/experiments/e65/analysis.py", "E65-OFFLINE", g_mutate == "e65_offline-inv-1");
        freezeBlock(c, exe, repo, "E65");
    } catch (const std::exception& ex) {
        check(c, false, "E65-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
