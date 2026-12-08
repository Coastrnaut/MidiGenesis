// research.r6_e49 (MG-805, R6-174; MG-979 Round 7 HD): the E49 MGL grammar-fuzz census, fixture-fed.
// Converted from tests/r6/e49/test_e49.py (assertion map specs/979-mg-979-convert-entry-tests-e48-e49-e39-e50-e56-e58/
// evidence/test_e49.assertion-map.md). Each planted case of the old simulated studio (frozen counts: 20,000 cases per
// arm, planted findings on grammar call 7, short replies and failed calls) is a recorded run folder built from
// tests/r6/e49/recorded/ and analysed by `mg_evidence entry analyze --entry E49` as a subprocess; no studio process
// runs. Every recorded reply is simulated (class P): no studio fuzz run was made for these fixtures, so no capture seed
// can be on the registered seed list (checked). Expected values are hand-written constants. The bounded real-binary dry
// run is research.r6_e49_dry_run (test_e49_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using r7e::Envelope;

const char* const kFirstDocument = "main-01.mgl";  // the first seed document (the R6-004 songs come first)
const std::size_t kDocuments = 28;                // 24 R6-004 songs plus the 4 stored Round 5 MGL files
// Old sites with no new assertion: the simulated studio's own stub and call-shape lines (the fake studio is removed).
[[maybe_unused]] const char* const kRetired[] = {"E49-047", "E49-057", "E49-068", "E49-071", "E49-072"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

// The analysis's call seeds derive from SEED0 (not overridable), which overlaps tests/fixtures/r6/manifest.json
// run_seeds; the fixtures are therefore simulated replies only (class P), and a row naming a capture seed on that list
// is refused (ruling: real-shaped content only from off-list seeds).
void seedBlock(mgh::Report& r, const r7e::Entry& e) {
    std::set<std::string> runSeeds;
    bool ok = true;
    try {
        const auto reg = mgh::parseJson(mgh::readBytes(e.args().src / "tests/fixtures/r6/manifest.json"));
        for (const auto& s : reg.find("run_seeds")->items) runSeeds.insert(s.text);
        const auto man = mgh::parseJson(mgh::readBytes(e.args().recorded / "manifest.json"));
        for (const auto& f : man.find("files")->items) {
            ok = ok && r7e::text(f.find("class")) == "P";
            if (const auto* cs = f.find("capture_seed")) ok = ok && !runSeeds.count(cs->text);
        }
    } catch (const std::exception& x) {
        ok = false;
        std::printf("seed check: %s\n", x.what());
    }
    r.check(ok && runSeeds.count("20261203"), "E49-S01",
            "fixtures are simulated replies (class P); no capture seed on the registered run_seeds");
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.integer(c + "TARGET/value") == 20000 && d.integer(c + "SEED0/value") == 20261203 &&
                d.integer(c + "MAX_CASES_PER_CALL/value") == 5000,
            "E49-126", "E49 frozen counts: 20,000 cases per arm, seeds from 20261203, at most 5000 per call: " + d.brief());
    bool cap = false, budget = false;
    for (const auto& s : d.strings(c + "DEVIATIONS/value")) cap = cap || contains(s, "5000"), budget = budget || contains(s, "10 s");
    r.check(cap && budget, "E49-204", "DEVIATIONS lists the call cap and the time budget");
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e49/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("import ") + m) && !contains(steps, std::string("from ") + m);
    r.check(clean, "E49-202", "no network or process module imported by the step list");
}

void cleanBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("clean");  // US1-1
    if (!r.check(res.exit == 0, "E49-B00", "clean: analyze exit 0: " + res.brief())) return;
    const std::string pr = "/result/result/primary/", sec = "/result/result/secondary/";
    const auto docs = res.strings(sec + "seed_documents");
    r.check(docs.size() == kDocuments && !docs.empty() && docs.front() == kFirstDocument, "E49-129",
            "seed documents: the 24 R6-004 songs plus the stored Round 5 MGL: " + std::to_string(docs.size()));
    const long long n = res.integer(sec + "arms/grammar/cases") + res.integer(sec + "arms/bytes/cases");
    r.check(res.str("/result/result/outcome") == "support" && res.num(pr + "estimate") == 1.0 &&
                res.integer(pr + "failures") == 0 && res.integer(pr + "n_units") == n && n == 40000 &&
                std::fabs(res.num(pr + "rule_of_three_upper") - 3.0 / 40000.0) < 1e-12,
            "E49-141", "US1-1 clean census: support, rate 1, bound 3/n: " + res.str(pr + "rule_of_three_upper"));
    r.check(res.integer(sec + "arms/grammar/calls") == 200 && res.integer(sec + "arms/uniform/calls") == 80 &&
                res.integer(sec + "arms/bytes/cases") == 20000 && res.integer(sec + "arms/grammar/invalid") == 2000,
            "E49-144", "successive seeds until 20,000 counted cases; bytes split over the documents");
    int bytesCalls = 0;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        std::vector<std::string> argv;
        for (const auto& x : row.find("argv")->items) argv.push_back(x.text);
        bytesCalls += argv.size() > 5 && argv[2] == "mgl" && argv[3] == "fuzz" && argv[4] == "--mode" && argv[5] == "bytes";
    }
    r.check(bytesCalls == static_cast<int>(kDocuments), "E49-148",
            "one bytes call per seed document: " + std::to_string(bytesCalls));
    bool holds = res.integer(sec + "roundtrip/documents") == static_cast<long long>(kDocuments) &&
                 res.count(sec + "roundtrip/rates") == 5;
    for (const auto& k : res.keys(sec + "roundtrip/rates")) holds = holds && res.num(sec + "roundtrip/rates/" + k) == 1.0;
    r.check(holds, "E49-149", "US2-1 every document holds P1..P5");
    const auto ce = res.file("counterexamples.json");
    r.check(r7e::join(res.keys("/result/written")) == "calls.json,counterexamples.json" && ce &&
                ce->kind == mgh::JsonValue::Kind::Array && ce->items.empty(),
            "E49-151", "calls.json and an empty counterexamples.json: " + r7e::join(res.keys("/result/written")));
    r.check(!res.has(pr + "p_raw") && !res.has(pr + "interval") && res.str(pr + "mde").rfind("not_applicable", 0) == 0,
            "E49-153", "no p, no interval");
    const Envelope d = e.describe();
    bool named = r7e::join(res.keys(sec + "unmeasured")) == r7e::join(d.keys("/result/constants/UNMEASURED/value")) &&
                 res.count(sec + "unmeasured") == 5;
    for (const auto& k : res.keys(sec + "unmeasured")) named = named && !res.str(sec + "unmeasured/" + k).empty();
    r.check(named, "E49-154", "US3 unmeasured secondaries named with reasons: " + r7e::join(res.keys(sec + "unmeasured")));
    r.check(res.num(sec + "expected_code_match/rate") == 1.0 && res.integer(sec + "expected_code_match/invalid") >= 2000,
            "E49-156", "US3 pooled expected-code match rate");
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    struct Kind {
        const char* kind;
        const char* cls;  // predicate counter, "" for none
        bool failing;
    };
    const Kind kinds[] = {{"exception", "crashes", true},
                          {"timeout", "timeouts", true},
                          {"unbounded", "unbounded_diagnostics", true},
                          {"disagreement", "rejected_grammar_sentences", false},
                          {"roundtrip", "non_idempotent_formats", false},
                          {"weird", "", true}};
    bool listed = true, counted = true, primary = true;
    std::string why;
    for (const auto& k : kinds) {  // US1-2, US1-3: one finding at index 11 on grammar call 7 (seed 20261209)
        const Envelope res = e.run(std::string("plant-") + k.kind);
        const auto ce = res.file("counterexamples.json");
        const bool one = res.str("/result/result/outcome") == "contrary" && ce && ce->items.size() == 1 &&
                         r7e::text(ce->items[0].find("seed")) == "20261209" &&
                         r7e::text(ce->items[0].find("index")) == "11" &&
                         r7e::text(ce->items[0].find("arm")) == "grammar" && r7e::text(ce->items[0].find("kind")) == k.kind;
        listed = listed && one;
        if (*k.cls) counted = counted && res.integer(std::string("/result/result/secondary/predicate/") + k.cls) == 1;
        primary = primary && (res.integer("/result/result/primary/failures") == 1) == k.failing &&
                  res.isNull("/result/result/primary/rule_of_three_upper") == k.failing;
        if (!one) why += std::string(" ") + k.kind;
    }
    r.check(listed, "E49-164", "US1 planted kinds -> contrary, listed with arm, seed, index:" + why);
    r.check(counted, "E49-168", "each kind counted under its predicate");
    r.check(primary, "E49-170", "primary failure counted for crash, timeout, unbounded and unclassified only");
    Envelope res = e.run("ablation-unsanitized");
    r.check(res.str("/result/result/outcome") == "contrary" && res.integer("/result/result/primary/failures") == 0,
            "E49-174", "an ablation-arm failure makes the census contrary but stays out of the arm 1-3 primary");
    res = e.run("expectation-misses");
    r.check(res.str("/result/result/outcome") == "support" &&
                res.integer("/result/result/secondary/expected_code_match/misses") == 2 &&
                res.num("/result/result/secondary/expected_code_match/rate") < 1.0,
            "E49-178", "US3 expectation misses are a secondary only");
    bool excluded = true;
    for (const auto& [c, w] : {std::pair<const char*, const char*>{"bytes-timeout", "timeout"},
                               std::pair<const char*, const char*>{"bytes-crash", "exit 1"}}) {  // US1-4
        res = e.run(c);
        excluded = excluded && res.str("/result/result/outcome") == "not_estimable" &&
                   contains(res.str("/result/result/reason"), "incomplete") && res.count("/result/exclusions") == 1 &&
                   contains(res.str("/result/exclusions/0/reason"), w) && res.count("/result/result/coverage") > 0;
    }
    r.check(excluded, "E49-183", "US1-4 excluded call (timeout, crash) -> incomplete");
    res = e.run("short-arm");
    r.check(res.str("/result/result/outcome") == "not_estimable" && contains(res.str("/result/result/reason"), "grammar"),
            "E49-186", "an arm short of its count: " + res.str("/result/result/reason"));
    res = e.run("no-roundtrip-command");
    r.check(res.str("/result/result/outcome") == "not_estimable" &&
                contains(res.str("/result/result/reason"), "mgl roundtrip"),
            "E49-188", "missing command named: " + res.str("/result/result/reason"));
    res = e.run("roundtrip-P2");  // US2-2
    const auto ce = res.file("counterexamples.json");
    const std::string doc = ce && !ce->items.empty() ? r7e::text(ce->items[0].find("document")) : std::string();
    r.check(res.str("/result/result/outcome") == "contrary" &&
                res.integer("/result/result/secondary/predicate/non_idempotent_formats") == 1 &&
                doc.size() >= 11 && doc.compare(doc.size() - 11, 11, kFirstDocument) == 0 &&
                r7e::text(ce->items[0].find("property")) == "P2",
            "E49-193", "US2-2 failed P2 named: " + doc);
    res = e.run("roundtrip-not-loadable");
    r.check(res.str("/result/result/outcome") == "support" &&
                r7e::join(res.strings("/result/result/secondary/roundtrip/not_loadable")) == kFirstDocument,
            "E49-196", "a document that does not load is listed, not a failure");
    // Ruling: the n = 300 reduced case (TARGET 300, MAX_CASES_PER_CALL 100 through the test overrides).
    res = e.run("reduced-300");
    r.check(res.exit == 0 && res.str("/result/result/outcome") == "support" &&
                res.integer("/result/result/secondary/arms/grammar/cases") == 300 &&
                res.integer("/result/result/secondary/arms/grammar/calls") == 3 &&
                res.integer("/result/result/primary/n_units") == 600,
            "E49-N300", "the n = 300 reduced case: " + res.brief());
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: `cases` is required by the fuzz schema (call 2, the first grammar call of the reduced case).
    e.missingKey(r, "reduced-300", 2, "{\"ok\": true, \"result\": {\"mode\": \"grammar\", \"finding_list\": []}}",
                 "E49-K01");
    // Condition 5: a raising analysis ends as the old not_run did (exit 1 entry.analysis_error naming the type).
    const Envelope res = e.analyze(e.build("reduced-300", "raise"), {"--mode", "dry"},
                                   std::string("{\"TARGET\":300,\"MAX_CASES_PER_CALL\":100,\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E49-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    const Envelope reg = e.analyze(e.build("reduced-300", "registered"), {"--mode", "registered"},
                                   std::string("{\"TARGET\":300,\"MAX_CASES_PER_CALL\":100}"));
    r.check(reg.exit == 7, "E49-R02", "test overrides are refused in registered mode: " + reg.brief());
    // D16 (research ruling 2026-12-08): SEED_SHIFT is a test-mode constant (default 0, overridable); an override of it
    // outside test mode is refused, and a test-mode run records overrides.SEED_SHIFT.
    const Envelope d = e.describe();
    r.check(d.exit == 0 && d.integer("/result/constants/SEED_SHIFT/value") == 0 &&
                d.str("/result/constants/SEED_SHIFT/overridable") == "true" &&
                d.str("/result/constants/SEED0/overridable") == "false",
            "E49-D16-describe", "SEED_SHIFT 0 overridable, SEED0 frozen: " + d.brief());
    const Envelope shiftReg = e.analyze(e.build("reduced-300", "shift-registered"), {"--mode", "registered"},
                                        std::string("{\"SEED_SHIFT\":10000000}"));
    r.check(shiftReg.exit == 7 && shiftReg.errorCode() == "entry.refused.overrides_registered",
            "E49-D16-refused", "a SEED_SHIFT override in registered mode is refused: " + shiftReg.brief());
    const Envelope shiftDry = e.analyze(e.build("reduced-300", "shift-dry"), {"--mode", "dry"},
                                        std::string("{\"TARGET\":300,\"MAX_CASES_PER_CALL\":100,\"SEED_SHIFT\":10000000}"));
    r.check(shiftDry.exit == 0 && shiftDry.str("/result/result/overrides/SEED_SHIFT") == "10000000" &&
                shiftDry.str("/result/result/outcome") == "support",
            "E49-D16-recorded", "a test-mode run records overrides.SEED_SHIFT: " + shiftDry.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e49, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e49");
    mgh::Report r("r6_e49");
    if (!r.check(a.error.empty(), "E49-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E49");
    e.verifyFixtures(r, "E49-F");
    seedBlock(r, e);
    settingsBlock(r, e);
    cleanBlock(r, e);
    plantedBlock(r, e);
    e.o10(r, "reduced-300", "E49-O10");
    conditionBlocks(r, e);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // Block 8 (MG-979 T029): the experiment registration is unchanged: `mg_evidence freeze check` verifies the sha256
    // pins of scripts/experiments/frozen.json on the repository (no write; a changed pinned file fails).
    {
        const auto fz = e.evidence({"freeze", "check", "--root", a.src.string()});
        r.check(fz.exit == 0, "E49-FRZ", "freeze check: " + fz.brief());
    }
    return r.finish();
}
