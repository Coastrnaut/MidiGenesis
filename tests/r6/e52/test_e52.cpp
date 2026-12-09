// research.r6_e52 (MG-806; MG-977 Round 7 HE): the E52 notes-only key finder against the shipped mode, fixture-fed.
// Converted from tests/r6/e52/test_e52.py (assertion map specs/977-mg-977-convert-entry-tests-e63-e57-e52-e31-e03-e64/
// evidence/test_e52.assertion-map.md). Each simulated-studio case of the old test (a perfect product, the lower-bar
// support path, shipped and notes_only following the chord map, 12 misses, no `theory key`, the `as` profile kept, a
// changed frozen group hash) is a recorded run folder built from tests/r6/e52/recorded/ (the step list's recording of
// the old simulated studio in the MG-936 equivalence harness, research.r7_equiv_e52) inside its planted root (the
// committed dev split) and analysed by `mg_evidence entry analyze --entry E52` with the old test's bounds (dev split,
// 4 bars, 200 resamples, follow bar 0.20) as test overrides. No studio process runs. Expected values are hand-written.
// The bounded real-binary dry run is research.r6_e52_dry_run (test_e52_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace {

using r7e::Envelope;

// Old sites with no new assertion: the simulated studio's own asserts and the analysis helpers kappa, relation and
// correct, which moved into tools/evidence/entries/e52.cpp and are read here through the result (kappa n_units,
// partial credit, accuracy per class).
[[maybe_unused]] const char* const kRetired[] = {"E52-190", "E52-192", "E52-194", "E52-196"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }
long long ri(const Envelope& e, const std::string& p) { return e.integer("/result/result/" + p); }

// Wilson score interval of k of n at z 1.959963984540054 (hand-written reference, not the product).
std::pair<double, double> wilson(double k, double n) {
    const double z = 1.959963984540054, p = k / n, d = 1 + z * z / n;
    const double c = (p + z * z / (2 * n)) / d, h = z * std::sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d;
    return {std::max(0.0, c - h), std::min(1.0, c + h)};
}

Envelope runCase(const r7e::Args& a, const std::string& name) {
    return r7e::rootedEntry(a, "E52", name).run(name, "out-" + name);
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.str(c + "SPLIT/value") == "test" && d.integer(c + "PRIMARY_BARS/value") == 8 &&
                d.str(c + "PRIMARY_CLASS/value") == "K1" && d.integer(c + "RESAMPLES/value") == 10000 &&
                r7e::near(d.num(c + "FOLLOW_BAR/value"), 0.10) && r7e::near(d.num(c + "BAR_P0/value"), 0.90),
            "E52-090", "registered settings: test split, K1 at 8 bars, 10,000 resamples, follow bar 0.10: " + d.brief());
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e52/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "multiprocessing",
                          "concurrent"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E52-200", "no network or process module imported by the step list");
}

void perfectBlock(mgh::Report& r, const r7e::Args& a, const r7e::Entry& plain) {
    const Envelope res = runCase(a, "perfect");  // US1-1 a perfect product
    if (!r.check(res.exit == 0, "E52-B00", "perfect: analyze exit 0: " + res.brief())) return;
    r.check(ri(res, "primary/n") == 24 && ri(res, "primary/k") == 24 && rn(res, "primary/estimate") == 1.0, "E52-114",
            "US1-1 perfect: 24 of 24 K1 passages at 4 bars: " + rr(res, "primary/k"));
    const auto w = wilson(24, 24);
    r.check(r7e::near(rn(res, "primary/interval/0"), w.first, 1e-12) && r7e::near(rn(res, "primary/interval/1"), w.second, 1e-12),
            "E52-116", "US1-1 Wilson bounds from the observed counts: " + rr(res, "primary/interval/0"));
    r.check(r7e::near(rn(res, "primary/p_raw"), std::pow(0.9, 24), 1e-12 * std::pow(0.9, 24)), "E52-117",
            "US1-1 raw p = 0.9^24: " + rr(res, "primary/p_raw"));
    r.check(rr(res, "outcome") == "null" && res.has("/result/result/secondary/mde_note"), "E52-118",
            "US1-1 n = 24 cannot reach p < 0.05: null, MDE note: " + rr(res, "outcome"));
    // The runner's result check (validate) through `mg_evidence freeze result-p` (p-value rules of the registry).
    const auto f = a.work / "e52-result-p.json";
    const auto* result = res.at("/result/result");
    mgh::writeBytes(f, result ? mgh::canonical(*result) : std::string("{}"));
    const Envelope rp = plain.evidence({"freeze", "result-p", f.string(), "--entry", "E52", "--root", a.src.string()});
    r.check(rp.exit == 0 && rp.count("/result/problems") == 0, "E52-120", "result passes the runner's check: " + rp.brief());
    int lines = 0;
    {
        const std::string pp = mgh::readBytes(res.run / "per-passage.jsonl");
        for (char ch : pp) lines += ch == '\n';
    }
    r.check(lines == 144 + 24, "E52-121", "per-passage.jsonl: 144 key passages + 24 contradiction cases: " + std::to_string(lines));
    int asCalls = 0;
    for (const auto& row : r7e::Entry::listing(res.run))
        for (const auto& x : row.find("argv")->items) asCalls += x.text == "as";
    bool listed = false;
    for (std::size_t i = 0; i < res.count("/result/result/coverage"); ++i)
        listed = listed || (rr(res, "coverage/" + std::to_string(i) + "/unit") == "notes_only_as" &&
                            rr(res, "coverage/" + std::to_string(i) + "/status") == "refused: key.unknown_option");
    r.check(r7e::join(res.keys("/result/result/secondary/refused")) == "notes_only_as" &&
                rr(res, "secondary/refused/notes_only_as") == "key.unknown_option" && asCalls == 1 && listed,
            "E52-123", "US2-2 the as profile is probed once, refused and listed in the coverage");
    bool all = true;
    for (const char* k : {"K1", "K2", "K3", "K4", "K5", "K6"})
        all = all && rn(res, std::string("secondary/accuracy/notes_only/") + k + "~14/rate") == 1.0;
    r.check(all, "E52-127", "accuracy 1 for every class of a perfect product (K4 tonic-only)");
    r.check(ri(res, "secondary/chord_following/shipped/k") == 0 &&
                ri(res, "secondary/kappa/notes_only_vs_reference/n_units") == 144,
            "E52-129", "chord-following 0, kappa over the 144 key passages");
    r.check(rn(res, "secondary/partial_credit/notes_only/score") == 1.0, "E52-131", "partial credit 1 when every estimate is exact");
    r.check(ri(res, "secondary/baseline/exact/n") == 144, "E52-132", "baseline scored on every key passage");
    r.check(rr(res, "secondaries/0/id") == "E52.secondary.mcnemar_contradiction" &&
                rr(res, "secondaries/1/id") == "E52.secondary.mcnemar_clear" && res.count("/result/result/secondaries") == 2,
            "E52-133", "two McNemar secondaries");
}

void pathBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "support");  // BAR_P0 0.80: n = 24 reaches p < 0.05
    r.check(rr(res, "outcome") == "support" && rn(res, "primary/p_raw") < 0.05, "E52-138", "support path: " + rr(res, "outcome"));
    res = runCase(a, "shipped-follows");  // US2-1
    r.check(rn(res, "secondary/chord_following/shipped/rate") == 1.0 && rn(res, "secondary/chord_following/notes_only/rate") == 0.0,
            "E52-142", "US2-1 shipped follows the chord map on every contradiction case, notes_only never");
    r.check(ri(res, "secondaries/0/b") == 24 && ri(res, "secondaries/0/c") == 0 && rn(res, "secondaries/0/p_raw") < 0.05,
            "E52-144", "US2-1 McNemar on contradictions: b " + rr(res, "secondaries/0/b"));
    r.check(rr(res, "outcome") == "null", "E52-146", "a chord-following shipped mode does not move the primary: " + rr(res, "outcome"));
    res = runCase(a, "notes-follows");  // US2-3
    r.check(rr(res, "outcome") == "contrary" && contains(rr(res, "reason"), "chord map"), "E52-148",
            "US2-3 notes_only following the chord map is contrary: " + rr(res, "reason"));
    res = runCase(a, "miss");  // US1-2
    r.check(rr(res, "outcome") == "contrary" && ri(res, "primary/k") == 12 && contains(rr(res, "reason"), "accuracy"), "E52-152",
            "US1-2 low accuracy is contrary and named: " + rr(res, "reason"));
    res = runCase(a, "no-theory-key");  // US1-3
    r.check(rr(res, "outcome") == "not_estimable" && r7e::Entry::listing(res.run).size() == 1, "E52-154",
            "US1-3 missing theory key -> not_estimable after the catalog only");
    res = runCase(a, "as-kept");  // T3: the `as` arm runs when the build keeps it
    r.check(rr(res, "coverage/3/unit") == "notes_only_as" && rr(res, "coverage/3/status") == "scored" &&
                !res.has("/result/result/secondary/refused/notes_only_as"),
            "E52-156", "a build that keeps the as profile scores it as a fourth notes_only arm");
    res = runCase(a, "mismatch");  // FR-002: one changed frozen group hash on the test split
    r.check(rr(res, "outcome") == "not_estimable" && res.count("/result/result/coverage") == 1 &&
                rr(res, "coverage/0/unit") == "key/K1/2" && rr(res, "coverage/0/status") == "fixture_mismatch",
            "E52-185", "FR-002 a changed group hash -> not_estimable, fixture_mismatch: " + rr(res, "coverage/0/unit"));
}

void conditionBlocks(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E52", "perfect");
    e.build("perfect", "out-perfect");  // steps.json and argv name the split files under out-perfect/ (as recorded)
    e.o10(r, "perfect", "E52-O10");
    // Condition 10: the first `theory key` reply (call 2, after the catalog) without its required result keys.
    e.missingKey(r, "perfect", 2, "{\"ok\": true, \"result\": {}}", "E52-K01");
    // Condition 5: a planted raise through the test-mode hook.
    Envelope res = e.analyze(e.build("perfect", "out-raise"), {"--mode", "dry"},
                             std::string("{\"SPLIT\":\"dev\",\"PRIMARY_BARS\":4,\"RESAMPLES\":200,\"FOLLOW_BAR\":0.2,"
                                         "\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E52-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.analyze(e.build("perfect", "out-registered"), {"--mode", "registered"}, std::string("{\"RESAMPLES\":200}"));
    r.check(res.exit == 7, "E52-R02", "test overrides are refused in registered mode: " + res.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e52, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e52");
    mgh::Report r("r6_e52");
    if (!r.check(a.error.empty(), "E52-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E52");
    e.verifyFixtures(r, "E52-F");
    r7e::verifyRoots(r, a, "E52-F");
    settingsBlock(r, e);
    perfectBlock(r, a, e);
    pathBlock(r, a);
    conditionBlocks(r, a);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E52-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E52-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
