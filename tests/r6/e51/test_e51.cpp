// research.r6_e51 (MG-808, R6-179; MG-978 Round 7 HD): the E51 theory-checker analysis, fixture-fed.
// Converted from tests/r6/e51/test_e51.py (assertion map specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/
// evidence/test_e51.assertion-map.md). Each planted case of the old simulated studio is a recorded run folder built from
// tests/r6/e51/recorded/ (development split, planted findings) and analysed by `mg_evidence entry analyze --entry E51`
// as a subprocess; no studio process runs, the test split and the sealed set are never read. Expected values are
// hand-written constants. The bounded real-binary dry run is research.r6_e51_dry_run (test_e51_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

const std::vector<std::string> kRules = {"vl.parallel_fifths", "vl.parallel_octaves_unisons", "vl.hidden_outer",
                                         "vl.voice_crossing", "vl.spacing_upper", "vl.range",
                                         "vl.unresolved_leading_tone", "vl.unresolved_seventh", "cad.type"};
// Old sites with no new assertion: the simulated studio's own stub and call-shape lines (the fake studio is removed).
[[maybe_unused]] const char* const kRetired[] = {"E51-046", "E51-053", "E51-140", "E51-141"};

bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }
bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

void describeBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.str(c + "SPLIT/value") == "test" && d.count(c + "RULES/value") == 9 &&
                d.str(c + "PASS/value") == "0.9" && d.integer(c + "RESAMPLES/value") == 10000 &&
                d.integer(c + "BOOT_SEED/value") == 20261203 && d.count(c + "SONGS/value") == 24 &&
                d.count(c + "SONG_SEEDS/value") == 3 && d.isNull(c + "LIMIT/value"),
            "E51-078", "frozen settings: test split, nine rules, 0.90 bar, 10,000 resamples, seed 20261203, 24 songs x 3 "
                       "seeds: " + d.brief());
    r.equal(r7e::join(d.strings(c + "RULES/value")), r7e::join(kRules), "E51-D01");
}

void perfectBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("perfect");
    if (!r.check(res.exit == 0, "E51-B00", "perfect: analyze exit 0: " + res.brief())) return;
    const std::string pr = "/result/result/primary/per_rule/";
    bool perfect = true;
    for (const auto& rule : kRules)
        perfect = perfect && res.num(pr + rule + "/product/precision") == 1.0 && res.num(pr + rule + "/product/recall") == 1.0;
    r.check(perfect, "E51-093", "US1-1 perfect product: precision = recall = 1 for all nine rules");
    // Wilson 95% bounds of 14 of 14 (hand-computed constant, z = 1.959963984540054).
    r.check(res.integer(pr + "vl.range/product/tp") == 14 &&
                r7e::near(res.num(pr + "vl.range/product/recall_ci/0"), 0.7846891972623643, 1e-12) &&
                res.num(pr + "vl.range/product/recall_ci/1") == 1.0,
            "E51-095", "US1-1 Wilson bounds from the observed counts: " + res.str(pr + "vl.range/product/recall_ci/0"));
    const std::string outcome = res.str("/result/result/outcome");
    r.check((outcome == "support" || outcome == "null") && !startsWith(res.str("/result/result/reason"), "rule"),
            "E51-096", "US1-1 outcome support or null: " + outcome + " " + res.str("/result/result/reason"));
    bool outside = res.count("/result/result/primary/controls/strict") == 9;
    for (const char* side : {"permissive", "strict"})
        for (const auto& rule : kRules)
            outside = outside && res.has(std::string("/result/result/primary/controls/") + side + "/" + rule) &&
                      res.str(std::string("/result/result/primary/controls/") + side + "/" + rule) != "holds";
    r.check(outside, "E51-100", "US1-3 both controls outside the passing range");
    const auto dis = res.file("disagreements.json");
    r.check(dis && dis->find("counts") && dis->find("songs"), "E51-102", "disagreements.json written");
    // cad.type from the MGL file (--input), voice rules from --notes: the recorded calls the analysis reads.
    bool cad = false, split = true;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        std::vector<std::string> argv;
        for (const auto& x : row.find("argv")->items) argv.push_back(x.text);
        for (std::size_t i = 0; i + 1 < argv.size(); ++i) {
            if (argv[i] != "--rules") continue;
            const bool input = r7e::join(argv, " ").find(" --input ") != std::string::npos;
            const bool notes = r7e::join(argv, " ").find(" --notes ") != std::string::npos;
            if (input) cad = true, split = split && argv[i + 1] == "cad.type";
            if (notes) split = split && !contains(argv[i + 1], "cad.type");
        }
    }
    r.check(cad && split, "E51-104", "cad.type from the MGL file (--input), voice rules from --notes");
    const std::string sec = "/result/result/secondary/";
    r.check(res.has(sec + "cadence_subtypes/HC") && res.has(sec + "cadence_subtypes/PAC") &&
                res.num(sec + "cadence_subtypes/HC/recall") == 1.0,
            "E51-108", "cad.type per subtype: " + r7e::join(res.keys(sec + "cadence_subtypes")));
    bool agree = res.count(sec + "three_way_agreement") == 9;
    for (const auto& rule : kRules) {
        const long long a = res.integer(sec + "three_way_agreement/" + rule + "/agree");
        agree = agree && a > 0 && a == res.integer(sec + "three_way_agreement/" + rule + "/candidates");
    }
    r.check(agree, "E51-110", "three-way agreement per rule: all agree on a perfect product");
    r.check(startsWith(res.str("/result/result/primary/mde"), "not_applicable") &&
                !res.has("/result/result/primary/p_raw"),
            "E51-112", "check: no test, no p");
    // Lead ruling (E51 kappa plants): perfect agreement gives kappa 1.0 for every rule (old kappa(...) == 1.0 site).
    bool kappaOne = true;
    for (const auto& rule : kRules) kappaOne = kappaOne && res.num(sec + "kappa/" + rule + "/estimate") == 1.0;
    r.check(kappaOne, "E51-154", "kappa of perfect agreement is 1 (written per rule)");
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("missed-rule");  // US1-2
    r.check(res.str("/result/result/outcome") == "contrary" &&
                contains(res.str("/result/result/reason"), "vl.voice_crossing"),
            "E51-116", "US1-2 a missed rule fails and is named: " + res.str("/result/result/outcome") + " " +
                           res.str("/result/result/reason"));
    res = e.run("control-inside");  // PASS = 0 through the test overrides: the permissive control passes
    r.check(res.str("/result/result/outcome") == "not_estimable" && contains(res.str("/result/result/reason"), "control"),
            "E51-122", "US1-3 a control inside the passing range voids the scoring: " + res.str("/result/result/reason"));
    res = e.run("no-commands");
    r.check(res.str("/result/result/outcome") == "not_estimable" && r7e::Entry::listing(res.run).size() == 1,
            "E51-125", "missing theory commands -> not_estimable: " + res.str("/result/result/reason"));
    res = e.run("product-false-positive");  // US2-1
    const std::string pid = "rg.above-chorale-k01maj-0122";  // the first rg. passage of the dev split
    const auto dis = res.file("disagreements.json");
    int hits = 0, productErrors = 0;
    if (dis)
        for (const auto& d : dis->find("labelled")->items)
            if (r7e::text(d.find("unit")) == pid && d.find("product")->boolean && !d.find("reference")->boolean) {
                ++hits;
                productErrors += r7e::text(d.find("category")) == "product_error";
            }
    r.check(hits > 0 && hits == productErrors, "E51-135", "US2-1 planted product false positive: " + std::to_string(hits));
    const auto* pe = dis ? r7e::pointer(*dis, "/counts/labelled~1product_error") : nullptr;
    r.check(pe && std::stoi(pe->text) >= 1, "E51-136", "US2-1 counted in disagreements.json");
    res = e.run("reference-miss");  // recorded reference findings without vl.range
    const auto dis2 = res.file("disagreements.json");
    const auto* re = dis2 ? r7e::pointer(*dis2, "/counts/labelled~1reference_error") : nullptr;
    r.check(re && std::stoi(re->text) >= 1 && res.num("/result/result/secondary/reference/vl.range/recall") == 0.0,
            "E51-148", "US2 a planted reference miss is a reference error");
    res = e.run("limit-2");
    r.check(res.exit == 0 && res.has("/result/result/outcome"), "E51-P01", "LIMIT = 2 analyses: " + res.brief());
    res = e.run("extra-finding-without-rule-id");
    r.check(res.exit == 0 && res.has("/result/result/outcome"), "E51-P02",
            "a planted finding without rule_id is analysed as the old script did: " + res.brief());
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the catalog's `commands` is required (call 1).
    e.missingKey(r, "perfect", 1, "{\"ok\": true, \"result\": {}}", "E51-K01");
    // Condition 5: a raising analysis ends as the old not_run analysis_error did (exit 1 entry.analysis_error naming
    // the type; the R8 test-mode hook, dry only).
    const auto run = e.build("perfect", "raise");
    const Envelope res = e.analyze(run, {"--mode", "dry"},
                                   std::string("{\"SPLIT\":\"dev\",\"RESAMPLES\":200,\"SONGS\":[\"main-01\",\"main-02\"],"
                                               "\"SONG_SEEDS\":[20261203],\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && startsWith(res.errorMessage(), "KeyError"),
            "E51-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    const Envelope reg = e.analyze(e.build("perfect", "registered"), {"--mode", "registered"},
                                   std::string("{\"SPLIT\":\"dev\"}"));
    r.check(reg.exit == 7, "E51-R02", "test overrides are refused in registered mode: " + reg.brief());
}

// MG-4624: analysis version 2 counts the planted near misses (12 per rule in the development split); version 1, the
// recorded comparison, counts none and is what a run folder without a version gets.
void versionBlock(mgh::Report& r, const r7e::Entry& e) {
    const auto named = [&](const char* folder, const char* version) {
        const auto run = e.build("perfect", folder);
        auto steps = mgh::parseJson(mgh::readBytes(run / "steps.json"));
        steps.members["analysis_version"] = r7e::jnum(version);
        mgh::writeBytes(run / "steps.json", mgh::canonical(steps));
        return e.analyzeCase("perfect", run);
    };
    const std::string pr = "/result/result/primary/per_rule/", sec = "/result/result/secondary/";
    const Envelope none = e.run("perfect", "version-none"), one = named("version-1", "1"), two = named("version-2", "2");
    bool zero = none.exit == 0, all = two.exit == 0, clean = two.exit == 0;
    for (const auto& rule : kRules) {
        zero = zero && none.has(pr + rule + "/product/hard_negatives") && none.integer(pr + rule + "/product/hard_negatives") == 0;
        all = all && two.integer(pr + rule + "/product/hard_negatives") == 12 &&
              two.integer("/result/result/secondary/reference/" + rule + "/hard_negatives") == 12;
        clean = clean && two.has(pr + rule + "/product/hard_negative_false_alarms") &&
                two.integer(pr + rule + "/product/hard_negative_false_alarms") == 0 &&
                two.num(pr + rule + "/product/precision") == 1.0 && two.num(pr + rule + "/product/recall") == 1.0;
    }
    r.check(zero && !none.has(sec + "analysis_version"), "E51-V01",
            "no version named: version 1, 0 planted near misses, the result names no version: " + none.brief());
    const auto* a = none.at("/result/result");
    const auto* b = one.at("/result/result");
    r.check(a && b && mgh::canonical(*a) == mgh::canonical(*b), "E51-V02", "version 1 by name gives the same result: " + one.brief());
    r.check(all && two.integer(sec + "analysis_version") == 2, "E51-V03", "version 2 counts 12 of 12 near misses per rule: " + two.brief());
    r.check(clean, "E51-V04", "version 2, perfect product: no false alarm on a near miss, precision and recall stay 1");
    const Envelope unknown = named("version-3", "3");
    r.check(unknown.exit == 5 && unknown.errorCode() == "entry.validation.steps" && contains(unknown.errorMessage(), "analysis_version"),
            "E51-V05", "an unknown version is refused: " + unknown.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e51, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e51");
    mgh::Report r("r6_e51");
    if (!r.check(a.error.empty(), "E51-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E51");
    e.verifyFixtures(r, "E51-F");
    describeBlock(r, e);
    perfectBlock(r, e);
    plantedBlock(r, e);
    e.o10(r, "perfect", "E51-O10");
    conditionBlocks(r, e);
    versionBlock(r, e);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E51-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E51-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
