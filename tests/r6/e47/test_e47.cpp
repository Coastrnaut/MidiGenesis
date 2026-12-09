// research.r6_e47 (MG-803, R6-163; MG-978 Round 7 HD): the E47 critique counterfactual fault recall, fixture-fed.
// Converted from tests/r6/e47/test_e47.py (assertion map specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/
// evidence/test_e47.assertion-map.md). Each planted case of the old simulated `studio critique counterfactual` (perfect,
// chance-level, varying and blind critics, the sign-test fallback, a crashed song and a song without a scored primary
// pair, a missing command, a changed mapping, a class never found with the diagnosis tool pointing away) is a recorded
// run folder built from tests/r6/e47/recorded/ and analysed by `mg_evidence entry analyze --entry E47` as a subprocess.
// No studio process runs. Expected values are hand-written constants. The bounded real-binary dry run is
// research.r6_e47_dry_run (test_e47_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;
namespace fs = std::filesystem;

// tests/r6/e47/frozen-mapping.json (the MG-748 mapping pin), written out.
const char* const kPin = "fa00a4e39484b63074d96ecf38a8ffee705990789ac4f40747c15fe0a47ea247";
const char* const kClasses[] = {"bass_non_chord_tones", "density_spike",      "flattened_velocity",
                                "leap_insertion",       "off_key_notes",      "register_collision"};  // sorted
// Old sites with no new assertion: the simulated studio's own program/config asserts (the fake studio is removed).
[[maybe_unused]] const char* const kRetired[] = {"E47-050"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }

std::vector<std::string> argvOf(const mgh::JsonValue& row) {
    std::vector<std::string> argv;
    for (const auto& x : row.find("argv")->items) argv.push_back(x.text);
    return argv;
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.count(c + "SONGS/value") == 24 && d.count(c + "CLASSES/value") == 6 &&
                d.str(c + "SIZES/value/0") == "2" && d.str(c + "SIZES/value/1") == "8" && d.count(c + "SIZES/value") == 2 &&
                d.str(c + "PRIMARY/value") == "critic@0.15" && d.integer(c + "RESAMPLES/value") == 10000 &&
                d.integer(c + "BOOT_SEED/value") == 20261203 && r7e::near(d.num(c + "RT_C05_1_BAR/value"), 0.25),
            "E47-001", "E47 frozen settings: 24 songs x 6 classes x 2 sizes, primary at 0.15, 10,000 resamples: " + d.brief());
    r.check(contains(d.str("/result/deviations/0"), "1,000 permutations"), "E47-002",
            "the exact-baseline deviation is declared: " + d.str("/result/deviations/0"));
    std::vector<std::string> cls = d.strings(c + "CLASSES/value");
    std::sort(cls.begin(), cls.end());
    r.check(cls == std::vector<std::string>(std::begin(kClasses), std::end(kClasses)), "E47-003",
            "the six fault classes: " + r7e::join(cls));
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e47/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "multiprocessing"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E47-180", "no network or process module imported by the step list");
}

void primaryBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("perfect");  // US1-1 a perfect critic
    if (!r.check(res.exit == 0, "E47-B00", "perfect: analyze exit 0: " + res.brief())) return;
    bool diffs = res.count("/result/result/song_differences") == 24;
    for (std::size_t i = 0; diffs && i < 24; ++i)
        diffs = r7e::near(rn(res, "song_differences/" + std::to_string(i) + "/difference"), 0.75);
    r.check(rr(res, "outcome") == "support" && res.integer("/result/result/primary/n") == 24 && diffs, "E47-070",
            "US1-1 perfect critic: 24 differences of 0.75, support: " + rr(res, "outcome") + " p " + rr(res, "primary/p_raw"));
    r.check(rr(res, "primary/test") == "wilcoxon_signed_rank_exact" && rn(res, "primary/p_raw") < 1e-6 &&
                rn(res, "primary/estimate") > 0,
            "E47-073", "US1-1 exact Wilcoxon raw p and positive shift: " + rr(res, "primary/p_raw"));
    r.check(!res.has("/result/result/reason"), "E47-074", "no reason on support");
    const auto rows = r7e::Entry::listing(res.run);
    bool seeded = rows.size() == 25;
    for (std::size_t i = 1; seeded && i < rows.size(); ++i) {
        const auto argv = argvOf(rows[i]);
        bool s = false;
        for (std::size_t k = 0; k + 1 < argv.size(); ++k) s = s || (argv[k] == "--seed" && argv[k + 1] == "20261203");
        seeded = s && std::find(argv.begin(), argv.end(), "counterfactual") != argv.end();
    }
    r.check(seeded, "E47-075", "one counterfactual call per song at the first manifest seed: " + std::to_string(rows.size()));
    r.check(rr(res, "mapping_sha256") == kPin && rn(res, "cost_usd") == 0.0, "E47-076", "mapping pin recorded, 0 USD");

    res = e.run("chance");  // US1-2 3 of 12 pairs per song (= the 0.25 baseline)
    r.check(rr(res, "outcome") == "null" && std::fabs(rn(res, "primary/estimate")) < 1e-12 &&
                contains(rr(res, "reason"), "margin"),
            "E47-080", "US1-2 chance-level critic: null naming the margin: " + rr(res, "outcome") + " " + rr(res, "reason"));
    res = e.run("varying");
    r.check(res.has("/result/result/primary/mde") && !res.isNull("/result/result/primary/mde") &&
                contains(rr(res, "primary/mde_unit"), "SD"),
            "E47-084", "MDE at the achieved n stated: " + rr(res, "primary/mde") + " " + rr(res, "primary/mde_unit"));
    res = e.run("blind");  // US1-3
    r.check(rr(res, "outcome") == "contrary" && rn(res, "primary/interval/1") < 0 && !res.has("/result/result/reason"),
            "E47-088", "US1-3 blind critic: contrary with the interval below 0, no reason: " + rr(res, "outcome"));
    res = e.run("fallback-sign-test");
    r.check(rr(res, "primary/test") == "sign_test" && rn(res, "primary/p_raw") < 1e-6, "E47-091",
            "the pre-named fallback (sign test) when the runner refuses the Wilcoxon test: " + rr(res, "primary/test"));
}

void brokenBlock(mgh::Report& r, const r7e::Entry& e) {
    // C13 (old EP.raw_table_checks): one crashed song (technical failure) and one without a scored pair at 0.15.
    const Envelope res = e.run("broken-units");
    const auto raw = res.file("raw.json");
    bool failed = false, unknown = false, okRows = false;
    if (raw && raw->find("rows"))
        for (const auto& row : raw->find("rows")->items) {
            const std::string unit = r7e::text(row.find("unit")), status = r7e::text(row.find("status"));
            const auto* v = r7e::pointer(row, "/values/random_locator");
            failed = failed || (unit == "main-04" && status == "technical_failure");
            unknown = unknown || (unit == "main-06" && status == "ok" && v && v->kind == mgh::JsonValue::Kind::Null);
            okRows = okRows || (status == "ok" && v && v->kind == mgh::JsonValue::Kind::Number);
        }
    r.check(res.has("/result/written/raw.json") && raw && r7e::text(raw->find("schema")) == "mg.multiverse.raw/1" &&
                raw->find("rows") && raw->find("rows")->items.size() == 24,
            "E47-100", "C13 raw.json written with one row per song: " + res.brief());
    r.check(failed, "E47-101", "C13 the crashed song is a technical_failure row, kept");
    r.check(unknown && okRows, "E47-102", "C13 the song without a scored primary pair has a null value, kept, never dropped");
    bool excluded = false;
    if (const auto* x = res.at("/result/exclusions"))
        for (const auto& row : x->items) excluded = excluded || r7e::text(row.find("unit")) == "main-04";
    r.check(excluded && res.integer("/result/result/primary/n") == 22, "E47-103",
            "the crash is excluded and listed; the primary counts the 22 songs with a difference: " + rr(res, "primary/n"));
}

void refusalBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("no-command");
    r.check(rr(res, "outcome") == "not_estimable" && r7e::Entry::listing(res.run).size() == 1, "E47-110",
            "missing counterfactual command -> not_estimable after the catalog only: " + rr(res, "reason"));
    res = e.run("changed-mapping");
    r.check(rr(res, "outcome") == "not_estimable" && contains(rr(res, "reason"), "mapping"), "E47-113",
            "a changed mapping -> not_estimable: " + rr(res, "reason"));
}

void classBlock(mgh::Report& r, const r7e::Entry& e) {
    // US2-1 one class never found; US2-2 diagnosis tool pointing away; mock dropping off_key_notes findings.
    const Envelope res = e.run("class-missed-away");
    const std::string pc = "secondary/per_class/";
    bool others = res.count("/result/result/" + pc.substr(0, pc.size() - 1)) == 6;
    for (const char* k : kClasses)
        if (std::string(k) != "density_spike") others = others && rn(res, pc + k + "/rate") == 1.0;
    r.check(rn(res, pc + "density_spike/rate") == 0.0 && std::fabs(rn(res, pc + "density_spike/ci/0")) < 1e-12 &&
                rn(res, pc + "density_spike/ci/1") > 0 && others,
            "E47-120", "US2-1 a class never found: recall 0 with its Wilson interval, the others unaffected");
    std::set<std::string> ids, want;
    double pReg = NAN, pDen = NAN;
    for (std::size_t i = 0; i < res.count("/result/result/secondaries"); ++i) {
        const std::string b = "secondaries/" + std::to_string(i) + "/";
        ids.insert(rr(res, b + "id"));
        if (rr(res, b + "id") == "E47.secondary.class.register_collision") pReg = rn(res, b + "p_raw");
        if (rr(res, b + "id") == "E47.secondary.class.density_spike") pDen = rn(res, b + "p_raw");
    }
    for (const char* k : kClasses) want.insert(std::string("E47.secondary.class.") + k);
    bool noAdjust = true;
    for (const char* k : kClasses)
        for (const auto& key : res.keys("/result/result/" + pc + k)) noAdjust = noAdjust && !contains(key, "adjust");
    r.check(ids == want && pReg < 0.05 && pDen == 1.0 && noAdjust, "E47-125",
            "per-class raw binomial p against the baseline under E47.secondary.* ids (BH runs in R6-090)");
    // The result passes the runner's p-value rules (MG-709), through `mg_evidence freeze result-p`.
    const fs::path f = e.args().work / "e47-result-p.json";
    const auto* result = res.at("/result/result");
    mgh::writeBytes(f, result ? mgh::canonical(*result) : std::string("{}"));
    const Envelope rp = e.evidence({"freeze", "result-p", f.string(), "--entry", "E47", "--root", e.args().src.string()});
    r.check(rp.exit == 0 && rp.count("/result/problems") == 0, "E47-131",
            "the result passes the runner's p-value rules (MG-709): " + rp.brief());
    const auto* upheld = res.at("/result/result/secondary/rt_c05_1/upheld");
    r.check(upheld && upheld->kind == mgh::JsonValue::Kind::Bool && upheld->boolean && rn(res, "secondary/rt_c05_1/points_away/rate") == 1.0,
            "E47-133", "US2-2 RT-C05-1 upheld when the diagnosis tool points away on more than a quarter of the pairs");
    r.check(res.integer("/result/result/secondary/mock_carry_through/n") == 288 &&
                res.integer("/result/result/secondary/mock_carry_through/k") == 288 - 48,
            "E47-135", "mock carry-through counts the dropped class: k " + rr(res, "secondary/mock_carry_through/k"));
    r.check(res.integer("/result/result/secondary/guard/n") == 24 * 8 && rr(res, "arms/mock/label") == "mock", "E47-137",
            "guard arm over its applicable classes; the mock arm labelled mock");
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the first counterfactual reply (call 2) without its required mapping_sha256 and pairs.
    e.missingKey(r, "perfect", 2, "{\"ok\": true, \"result\": {}}", "E47-K01");
    // Condition 5: a raising analysis ends as the old not_run did (exit 1 entry.analysis_error naming the type).
    Envelope res = e.analyze(e.build("perfect", "raise"), {"--mode", "dry"},
                             std::string("{\"RESAMPLES\":400,\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E47-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.analyze(e.build("perfect", "registered"), {"--mode", "registered"}, std::string("{\"RESAMPLES\":400}"));
    r.check(res.exit == 7, "E47-R02", "test overrides are refused in registered mode: " + res.brief());
    res = e.run("two-songs-frozen-resamples");  // SONGS bound only, the frozen 10,000 resamples
    r.check(res.exit == 0 && res.integer("/result/result/primary/n") == 2 &&
                contains(rr(res, "primary/interval_method"), "10000"),
            "E47-R03", "two songs at the frozen resamples: " + rr(res, "primary/interval_method"));
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e47, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e47");
    mgh::Report r("r6_e47");
    if (!r.check(a.error.empty(), "E47-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E47");
    e.verifyFixtures(r, "E47-F");
    settingsBlock(r, e);
    primaryBlock(r, e);
    brokenBlock(r, e);
    refusalBlock(r, e);
    classBlock(r, e);
    e.o10(r, "perfect", "E47-O10");
    conditionBlocks(r, e);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E47-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E47-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
