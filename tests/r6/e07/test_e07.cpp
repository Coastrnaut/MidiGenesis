// research.r6_e07 (MG-774, R6-028; MG-978 Round 7 HD): the E07 MIDI export roundtrip census analysis, fixture-fed.
// Converted from tests/r6/e07/test_e07.py (assertion map specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/
// evidence/test_e07.assertion-map.md). Each scenario of the old simulated studio (package export, re-import, planted
// reported and unreported differences, crash, a duration-only difference, a synthetic recorded corpus read through the
// R6-220 loader) is a recorded run folder of the E07 step list built from tests/r6/e07/recorded/ and analysed by
// `mg_evidence entry analyze --entry E07` as a subprocess; the `smf diff --what notes` replies were made by the real
// studio on the old test's planted SMF files and drop reports. No studio process runs here. Expected values are
// hand-written constants. The bounded real-binary dry run is research.r6_e07_dry_run.
#include "files.h"
#include "entry_cases.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

// Old sites with no new assertion: the simulated studio's own stub and call-shape asserts (the fake studio is removed;
// the call options are the step list's).
[[maybe_unused]] const char* const kRetired[] = {"E07-084", "E07-091", "E07-096", "E07-106"};
const std::string kRes = "/result/result/";

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

std::string canon(const Envelope& e, const std::string& ptr) {
    const auto* v = e.at(ptr);
    return v ? mgh::canonical(*v) : std::string("(missing)");
}

void describeBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.count(c + "SONG_IDS/value") == 24 && d.integer(c + "SEED/value") == 20261203, "E07-186",
            "E07 sizes: 24 songs, seed 20261203: " + d.brief());
    int fixtures = 0;
    for (const auto& dir : d.strings(c + "ENGINE_DIRS/value")) {
        std::error_code ec;
        for (const auto& f : std::filesystem::directory_iterator(e.args().src / dir, ec))
            fixtures += f.path().extension() == ".mgl";
    }
    r.check(fixtures == 26, "E07-187", "26 engine fixtures in ENGINE_DIRS: " + std::to_string(fixtures));
    bool named = false;
    for (const auto& dv : d.strings(c + "DEVIATIONS/value")) named = named || contains(dv, "RP-169 U1");
    r.check(named, "E07-188", "DEVIATIONS names RP-169 U1");
}

void identicalBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("identical");  // US1-1
    if (!r.check(res.exit == 0, "E07-B00", "identical: analyze exit 0: " + res.brief())) return;
    r.check(res.str(kRes + "outcome") == "support" && res.num(kRes + "primary/estimate") == 1.0 &&
                res.integer(kRes + "primary/n_units") == 2 && res.integer(kRes + "primary/notes") == 6,
            "E07-199", "US1-1 support, 2 units, 6 notes exact: " + res.str(kRes + "outcome"));
    r.check(res.integer(kRes + "secondary/drop_report/unreported") == 0 &&
                canon(res, kRes + "secondary/tempo_metre") == "{\"metre_identical\":2,\"tempo_identical\":2,\"units\":2}",
            "E07-201", "US1-1 no unreported difference, tempo and metre identical");
    r.check(!res.has(kRes + "primary/p_raw") && !res.has(kRes + "primary/interval") &&
                res.str(kRes + "primary/mde").rfind("not_applicable", 0) == 0,
            "E07-204", "check: no p, no interval");
    const auto units = res.file("units.json");
    r.check(r7e::join(res.keys("/result/written")) == "roundtrip-paths.json,units.json" && units && units->items.size() == 2,
            "E07-206", "units.json (both units) and roundtrip-paths.json written: " + r7e::join(res.keys("/result/written")));
    r.check(res.str(kRes + "secondary/rt_c19_2/status") == "not_estimable" && !res.str(kRes + "secondary/rt_c19_2/reason").empty(),
            "E07-208", "RT-C19-2 not_estimable with its reason");
    // US2-3: the default source list names an absent source; no cell is synthesised (no recorded-plan call).
    bool localCall = false;
    for (const auto& row : r7e::Entry::listing(res.run))
        for (const auto& x : row.find("argv")->items) localCall = localCall || contains(x.text, "local-llm");
    r.check(res.str(kRes + "secondary/recorded/status") == "not_estimable" &&
                canon(res, kRes + "secondary/recorded/missing_sources") == "[\"ev/MG-286/absent\"]" && !localCall,
            "E07-240", "US2-3 recorded sources absent -> not_estimable with the sources; no cell synthesised");
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("lost-reported");  // US1-2
    r.check(res.str(kRes + "outcome") == "support" && res.integer(kRes + "secondary/drop_report/reported") == 1 &&
                r7e::near(res.num(kRes + "primary/estimate"), 5.0 / 6.0, 1e-6),
            "E07-212", "US1-2 lost note covered by an SMF drop item -> reported, support, 5/6: " + res.str(kRes + "reason"));
    res = e.run("unreported");  // US1-3
    const std::string un = kRes + "secondary/drop_report/unreported_list";
    std::vector<std::string> kinds;
    bool allMain = res.count(un) == 3;
    for (std::size_t i = 0; i < res.count(un); ++i) {
        const std::string p = un + "/" + std::to_string(i) + "/";
        kinds.push_back(res.str(p + "kind") + ":" + (res.isNull(p + "track") ? std::string("None") : res.str(p + "track")));
        allMain = allMain && res.str(p + "unit") == "main-01";
    }
    r.check(res.str(kRes + "outcome") == "contrary" && r7e::join(kinds) == "metre:None,notes:LEAD,tempo:None" && allMain,
            "E07-218", "US1-3 note, tempo and metre differences with only a MusicXML item -> 3 unreported, contrary: " +
                           canon(res, un));
    r.check(res.integer(kRes + "secondary/tempo_metre/tempo_identical") == 1, "E07-221", "US1-3 tempo identity 1 of 2");
    res = e.run("no-export-command");  // US1-4
    r.check(res.str(kRes + "outcome") == "not_estimable" && contains(res.str(kRes + "reason"), "export") &&
                res.count(kRes + "coverage") > 0,
            "E07-223", "US1-4 no export command -> not_estimable with coverage: " + res.str(kRes + "reason"));
    res = e.run("snapshot-crash");
    int nobs = 0;
    for (std::size_t i = 0; i < res.count(kRes + "coverage"); ++i)
        nobs += res.str(kRes + "coverage/" + std::to_string(i) + "/status") != "observed";
    r.check(res.str(kRes + "outcome") == "not_estimable" && res.count("/result/exclusions") == 1 && nobs == 1,
            "E07-227", "crash excluded, listed, incomplete census: " + canon(res, "/result/exclusions"));
    res = e.run("duration-only");  // RT-C08-2
    r.check(res.str(kRes + "secondary/rt_c08_2/upheld") == "true" &&
                canon(res, kRes + "secondary/rt_c08_2/counterexamples") ==
                    "[{\"exact_diff\":2,\"onset_pitch_unmatched\":0,\"seed\":20261203,\"unit\":\"pop\"}]",
            "E07-232", "RT-C08-2 upheld on a duration-only difference (method 1: 2, method 2: 0): " +
                           canon(res, kRes + "secondary/rt_c08_2"));
    r.check(res.str(kRes + "secondary/paths/decompile/status") == "not_estimable" && res.str(kRes + "outcome") == "support",
            "E07-235", "US2-2 no decompile command -> decompile path not_estimable, outcome unaffected");
}

void recordedBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("recorded-corpus");  // US2-1
    const std::string rec = kRes + "secondary/recorded/";
    r.check(res.str(rec + "status") == "observed" && res.integer(rec + "accepted") == 2 &&
                canon(res, rec + "failed_by_arm") == "{\"local-llm-tools\":1}" && res.count(rec + "excluded") == 1 &&
                res.str(rec + "excluded/0/reason") == "mgl_sha256_mismatch",
            "E07-246", "US2-1 two accepted, failed cell counted not scored, mismatched plan excluded: " +
                           canon(res, kRes + "secondary/recorded"));
    const auto paths = res.file("roundtrip-paths.json");
    const auto* items = paths ? paths->find("recorded_items") : nullptr;
    std::vector<std::string> order;
    if (items)
        for (const auto& x : items->items) order.push_back(r7e::text(x.find("unit")));
    r.check(r7e::join(order) == "local-llm-tools_P012_2026,claude-direct-mgl_P001_2026" &&
                items->items[0].find("x8")->boolean &&
                r7e::text(items->items[0].find("label")) == "recorded local-fixture-model 2026-12-02",
            "E07-249", "US2-1 X8 plan listed first with its recorded label: " + r7e::join(order));
    const std::string ex = kRes + "secondary/paths/export/";
    bool pooled = false;
    for (const auto& k : res.keys(kRes + "secondary/paths/export"))
        pooled = pooled || (!contains(k, ":") && contains(k, "recorded"));
    r.check(res.integer(ex + "recorded:local/with_lost_or_added_note") == 0 &&
                res.integer(ex + "recorded:claude/with_lost_or_added_note") == 1 &&
                res.integer(ex + "recorded:claude/items") == 1 && !pooled,
            "E07-253", "US2-1 per-path counts, Claude and local never pooled: " + canon(res, kRes + "secondary/paths/export"));
    r.check(res.str(kRes + "outcome") == "support" && res.integer(kRes + "primary/n_units") == 2, "E07-256",
            "recorded plans never decide the census outcome");
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the catalog's `commands` is required (call 1).
    e.missingKey(r, "identical", 1, "{\"ok\": true, \"result\": {}}", "E07-K01");
    // Condition 5: a raising analysis ends as the old not_run analysis_error did (the R8 test-mode hook, dry only).
    const Envelope res = e.analyze(e.build("identical", "raise"), {"--mode", "dry"},
                                   std::string("{\"SONG_IDS\":[\"main-01\"],\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E07-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    const Envelope reg = e.analyze(e.build("identical", "registered"), {"--mode", "registered"},
                                   std::string("{\"SONG_IDS\":[\"main-01\"]}"));
    r.check(reg.exit == 7, "E07-R02", "test overrides are refused in registered mode: " + reg.brief());
    // The old import rule (no network or process module) is now the T1 allow-list; the analysis is C++ in mg_evidence.
    const Envelope d = e.describe();
    r.check(d.exit == 0 && d.count("/result/deviations") == 2, "E07-D01",
            "the entry's two deviations are listed by entry describe: " + d.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e07, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e07");
    mgh::Report r("r6_e07");
    if (!r.check(a.error.empty(), "E07-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E07");
    e.verifyFixtures(r, "E07-F");
    describeBlock(r, e);
    identicalBlock(r, e);
    plantedBlock(r, e);
    recordedBlock(r, e);
    e.o10(r, "identical", "E07-O10");
    conditionBlocks(r, e);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E07-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E07-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
