// research.r6_e01 (MG-772, R6-022; MG-978 Round 7 HD): the E01 determinism census analysis, fixture-fed.
// Converted from tests/r6/e01/test_e01.py (assertion map specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/
// evidence/test_e01.assertion-map.md). Each scenario of the old simulated studio (two units, pop and main-01, three
// seeds, planted mismatches, a planted crash, a planted perturbation effect) is a recorded run folder of the E01 step
// list built from tests/r6/e01/recorded/ and analysed by `mg_evidence entry analyze --entry E01` as a subprocess; the
// `smf diff --what events` replies were made by the real studio on the old test's planted SMF files. No studio process
// runs here. Expected values are hand-written constants. The bounded real-binary dry run is research.r6_e01_dry_run.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

// Old sites with no new assertion: the simulated studio's own stub and call-shape asserts (the fake studio is removed;
// the process options of the perturbations are made by the step list, not by the analysis).
[[maybe_unused]] const char* const kRetired[] = {"E01-053", "E01-060", "E01-080", "E01-082"};
const std::string kRes = "/result/result/";

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

std::string canon(const Envelope& e, const std::string& ptr) {
    const auto* v = e.at(ptr);
    return v ? mgh::canonical(*v) : std::string("(missing)");
}

int lines(const std::string& s) {
    int n = 0;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (s[i] == '\n') ++n;
    return n + (!s.empty() && s.back() != '\n');
}

void describeBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.count(c + "SONG_IDS/value") == 24 && d.integer(c + "N_SEEDS/value") == 3 &&
                d.count(c + "PERTURBATIONS/value") == 5,
            "E01-129", "E01 sizes: 24 songs, 3 seeds, 5 perturbations: " + d.brief());
    int fixtures = 0;
    for (const auto& dir : d.strings(c + "ENGINE_DIRS/value")) {
        std::error_code ec;
        for (const auto& f : std::filesystem::directory_iterator(e.args().src / dir, ec))
            fixtures += f.path().extension() == ".mgl";
    }
    r.check(fixtures == 26, "E01-130", "26 engine fixtures in ENGINE_DIRS: " + std::to_string(fixtures));
    r.equal(r7e::join(d.strings(c + "PERTURBATION_ORDER/value")), std::string("cwd,env,locale,threads,space_path"),
            "E01-D01");
}

void identicalBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("identical");
    if (!r.check(res.exit == 0, "E01-B00", "identical: analyze exit 0: " + res.brief())) return;
    r.check(res.str(kRes + "outcome") == "support" && res.num(kRes + "primary/estimate") == 1.0 &&
                res.integer(kRes + "primary/n_units") == 6,
            "E01-141", "US1-1 support, 2 units x 3 seeds identical: " + res.str(kRes + "outcome"));
    bool tables = true;
    for (const char* cfg : {"core-release", "fp-fast-probe", "release"}) {
        const auto p = res.run / (std::string("hashes-") + cfg + ".tsv");
        std::error_code ec;
        const std::string t = std::filesystem::is_regular_file(p, ec) ? mgh::readBytes(p) : std::string();
        tables = tables && contains(t, "compiler MSVC 19.51") && lines(t) == 9;
    }
    r.check(tables && res.count("/result/written") == 4, "E01-143",
            "a labelled hash table per configuration (3 header lines + 6 rows): " + r7e::join(res.keys("/result/written")));
    r.check(!res.has(kRes + "primary/p_raw") && !res.has(kRes + "primary/interval") &&
                res.str(kRes + "primary/mde").rfind("not_applicable", 0) == 0,
            "E01-146", "check: no p, no interval");
    const std::string rt = canon(res, kRes + "secondary/rt_c20_1");
    r.check(rt == "{\"counterexamples\":[],\"perturbations\":[\"cwd\",\"env\",\"locale\",\"space_path\",\"threads\"],"
                  "\"realisations\":30,\"upheld\":false}",
            "E01-149", "US2-1 RT-C20-1 not upheld over 30: " + rt);
    r.check(res.num(kRes + "secondary/metric_identity/rate") == 1.0 &&
                res.num(kRes + "secondary/fp_fast_identity/rate") == 1.0,
            "E01-151", "identities 1.0");
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("core-differs");  // US1-2
    const std::string m = kRes + "secondary/mismatches/";
    int coreRows = 0;
    for (std::size_t i = 0; i < res.count(kRes + "secondary/mismatches"); ++i)
        coreRows += canon(res, m + std::to_string(i) + "/arms") == "[\"release\",\"core-release\"]";
    r.check(res.str(kRes + "outcome") == "contrary" && coreRows == 1 && res.str(m + "0/engine") == "LEAD" &&
                res.integer(m + "0/first_difference/event_index") == 3 && res.integer(m + "0/first_difference/tick") == 96,
            "E01-155", "US1-2 core-release mismatch -> contrary with engine and first event: " + canon(res, m + "0"));
    r.check(r7e::near(res.num(kRes + "primary/estimate"), 5.0 / 6.0, 1e-6), "E01-158",
            "primary identity 5/6: " + res.str(kRes + "primary/estimate"));
    res = e.run("repeat-differs");
    r.check(res.str(kRes + "outcome") == "contrary" && res.integer(kRes + "secondary/repeat_identity/identical") == 5,
            "E01-160", "US1-2 repeat mismatch -> contrary: " + res.str(kRes + "reason"));
    res = e.run("fp-fast-differs");  // US1-3
    r.check(res.str(kRes + "outcome") == "support" && res.integer(kRes + "secondary/fp_fast_identity/identical") == 5 &&
                canon(res, kRes + "secondary/mismatches_by_engine") == "{\"fp-fast-probe|LEAD\":1}",
            "E01-163", "US1-3 /fp:fast mismatch listed, outcome from the two identity rates: " +
                           canon(res, kRes + "secondary/mismatches_by_engine"));
    res = e.run("no-fp-fast-tree");
    r.check(res.str(kRes + "outcome") == "support" && res.str(kRes + "secondary/fp_fast_identity/status") == "not_estimable",
            "E01-167", "no fp-fast-probe tree: ablation not_estimable, outcome still decided");
    res = e.run("no-snapshot-command");  // US1-4
    r.check(res.str(kRes + "outcome") == "not_estimable" && contains(res.str(kRes + "reason"), "snapshot") &&
                res.count(kRes + "coverage") > 0,
            "E01-170", "US1-4 no snapshot -> not_estimable: " + res.str(kRes + "reason"));
    res = e.run("release-only");
    r.check(res.str(kRes + "outcome") == "not_estimable" && contains(res.str(kRes + "reason"), "core-release"),
            "E01-173", "no core-release tree -> not_estimable: " + res.str(kRes + "reason"));
    res = e.run("core-crash");
    int bad = 0;
    for (std::size_t i = 0; i < res.count(kRes + "coverage"); ++i)
        bad += res.str(kRes + "coverage/" + std::to_string(i) + "/status") != "observed";
    r.check(res.str(kRes + "outcome") == "not_estimable" && res.count("/result/exclusions") == 1 && bad == 1,
            "E01-176", "crash excluded, listed, incomplete census: " + canon(res, "/result/exclusions"));
    res = e.run("locale-differs");  // US2-2
    r.check(res.str(kRes + "secondary/rt_c20_1/upheld") == "true" &&
                canon(res, kRes + "secondary/rt_c20_1/counterexamples") ==
                    "[{\"perturbation\":\"locale\",\"seed\":20261203,\"unit\":\"main-01\"}]" &&
                res.str(kRes + "outcome") == "support",
            "E01-180", "US2-2 RT-C20-1 upheld by one counterexample: " + canon(res, kRes + "secondary/rt_c20_1"));
    res = e.run("metric-differs");
    r.check(res.integer(kRes + "secondary/metric_identity/identical") == 5, "E01-183", "metric-value difference counted");
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the catalog's `commands` is required (call 1).
    e.missingKey(r, "identical", 1, "{\"ok\": true, \"result\": {}}", "E01-K01");
    // Condition 5: a raising analysis ends as the old not_run analysis_error did (the R8 test-mode hook, dry only).
    const Envelope res = e.analyze(e.build("identical", "raise"), {"--mode", "dry"},
                                   std::string("{\"SONG_IDS\":[\"main-01\"],\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E01-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    const Envelope reg = e.analyze(e.build("identical", "registered"), {"--mode", "registered"},
                                   std::string("{\"SONG_IDS\":[\"main-01\"]}"));
    r.check(reg.exit == 7, "E01-R02", "test overrides are refused in registered mode: " + reg.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e01, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e01");
    mgh::Report r("r6_e01");
    if (!r.check(a.error.empty(), "E01-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E01");
    e.verifyFixtures(r, "E01-F");
    describeBlock(r, e);
    identicalBlock(r, e);
    plantedBlock(r, e);
    e.o10(r, "identical", "E01-O10");
    conditionBlocks(r, e);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E01-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E01-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
