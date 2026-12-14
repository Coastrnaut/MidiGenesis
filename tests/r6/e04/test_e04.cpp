// research.r6_e04 (MG-770, R6-020; MG-980 Round 7 HE): the E04 detector calibration, fixture-fed.
// Converted from tests/r6/e04/test_e04.py (assertion map specs/980-*/evidence/test_e04.assertion-map.md). Each planted
// case of the old simulated studio (found with noisy songs, all found, one and three missed transform types, the
// related-pair flag, a crashed planting, refused plantings and a crash on the same cases (chore C36), source c through
// the loader with flagged negatives, no accepted MG-286 plan, one song) is a recorded run folder built from
// tests/r6/e04/recorded/ and analysed by `mg_evidence entry analyze --entry E04` as a subprocess. The recorded replies
// are the old simulator's, recorded by the MG-943 harness (tests/r6/e04/test_e04_entry.py) in the step list's MG-909
// form on its planted dev root (research S10: dev songs as main-01..24, the seed fixture, the genre folder; never the
// 24 plan item 004 songs), kept as recorded/roots/default.json. No studio process runs. Expected values are hand-written
// constants. The missing-command case stops at the catalog stage (no full analysis was recorded): it is graded by
// `entry analyze --stage catalog` on a planted catalog reply. The bounded real-binary dry run is research.r6_e04_dry_run (test_e04_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

// Old sites with no new assertion: the pure-function checks of the old analysis (negative_targets, the cluster_mean_t
// stand-in), the real-binary analyze() of RealCtx (now the dry run) and the old simulated studio's check() stub (no
// assertion of its own, fake studio removed). The mid-rank AUC is checked by E04-RES below (MG-1083; the former
// tests/r6/e04/residual_e04.py of MG-980 T028/T038).
[[maybe_unused]] const char* const kRetired[] = {"E04-negative-targets", "E04-sim-057"};

// The value after a named option, "" when absent.
std::string option(int argc, char** argv, const std::string& name) {
    for (int i = 1; i + 1 < argc; ++i)
        if (name == argv[i]) return argv[i + 1];
    return "";
}
bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }

Envelope runCase(const r7e::Args& a, const std::string& name) { return r7e::rootedEntry(a, "E04", name).run(name, "out"); }

// E04-RES (MG-1083, ported from residual_e04.py; output and exit code are the old script's): the motif AUC rows of a
// recorded run against an independent count over every (positive, negative) pair of the scores the same run wrote to
// cases.json. A higher positive counts 1, a tie 0.5 (the definition of stats.auc_mann_whitney); the missed plantings and
// the unflagged negatives tie at 0, so the tie rule is exercised.
// Run it alone: mg_core_tests r6_e04 --evidence MG_EVIDENCE --src ROOT --work DIR --cases FILE --auc FILE

// Python's spelling of a score or AUC (a value from 0 to 1): shortest digits that read back the same, "1.0" for 1.
std::string pyNumber(double d) {
    if (std::isnan(d)) return "nan";
    char b[64];
    for (int digits = 1; digits <= 17; ++digits) {
        std::snprintf(b, sizeof b, "%.*g", digits, d);
        if (std::strtod(b, nullptr) == d) break;
    }
    std::string s = b;
    return s.find_first_of(".en") == std::string::npos ? s + ".0" : s;
}

double pairAuc(const std::vector<double>& pos, const std::vector<double>& neg) {
    if (pos.empty() || neg.empty()) return std::nan("");
    double wins = 0;
    for (double p : pos)
        for (double n : neg) wins += p > n ? 1.0 : p == n ? 0.5 : 0.0;
    return wins / (static_cast<double>(pos.size()) * static_cast<double>(neg.size()));
}

int aucCheck(const Envelope& describe, const mgh::JsonValue& cases, const mgh::JsonValue& rows) {
    std::vector<std::string> failures;
    const auto methods = describe.strings("/result/methods");
    std::string list;
    for (const auto& m : methods) list += (list.empty() ? "'" : ", '") + m + "'";
    if (std::find(methods.begin(), methods.end(), "auc_mann_whitney") == methods.end() ||
        describe.str("/result/constants/DETECTORS/value/0") != "motif")
        failures.push_back("describe: E04 declares auc_mann_whitney and motif is its first detector: " +
                           (describe.at("/result/methods") ? "[" + list + "]" : std::string("None")));
    // site 184: auc_row (the baseline site of the old test, docs/lab/round7/residual-python-baseline.md)
    std::vector<double> pos, negAll, negUnrelated;
    const auto score = [](const mgh::JsonValue& row) -> const mgh::JsonValue* {
        const auto* motif = row.find("motif");
        return motif && motif->kind == mgh::JsonValue::Kind::Object ? motif->find("score") : nullptr;
    };
    if (const auto* group = cases.find("cases"))
        for (const auto& row : group->items)
            if (const auto* v = score(row)) pos.push_back(std::strtod(v->text.c_str(), nullptr));
    if (const auto* group = cases.find("negatives"))
        for (const auto& row : group->items)
            if (const auto* v = score(row)) {
                negAll.push_back(std::strtod(v->text.c_str(), nullptr));
                const auto* related = row.find("related");
                if (!related || !related->boolean) negUnrelated.push_back(negAll.back());
            }
    bool tie = false;
    for (double n : negUnrelated) tie = tie || std::find(pos.begin(), pos.end(), n) != pos.end();
    if (!tie)
        failures.push_back("the found-noisy scores hold ties between positives and negatives: " + std::to_string(pos.size()) +
                           " positives, " + std::to_string(negUnrelated.size()) + " unrelated negatives");
    for (const char* view : {"primary_view", "sensitivity_view"}) {
        const double want = pairAuc(pos, std::string(view) == "primary_view" ? negUnrelated : negAll);
        const auto* row = rows.find(view);
        const auto* got = row ? row->find("estimate") : nullptr;
        const bool number = got && got->kind == mgh::JsonValue::Kind::Number;
        if (!number || !(std::fabs(std::strtod(got->text.c_str(), nullptr) - want) < 1e-12)) {
            const bool whole = number && got->text.find_first_of(".eE") == std::string::npos;
            failures.push_back(std::string("mid-rank AUC (") + view + ") equals stats.auc_mann_whitney with ties: " +
                               (!number  ? std::string("None")
                                : whole ? got->text
                                        : pyNumber(std::strtod(got->text.c_str(), nullptr))) +
                               " vs " + pyNumber(want));
        }
    }
    for (const auto& f : failures) std::printf("FAIL residual_e04: %s\n", f.c_str());
    if (failures.empty()) std::printf("residual_e04: OK checks=4\n");
    else std::printf("residual_e04: FAILED %zu\n", failures.size());
    std::fflush(stdout);
    return failures.empty() ? 0 : 1;
}

void aucBlock(mgh::Report& r, const r7e::Entry& e, const Envelope& res) {
    const auto* rows = res.at("/result/result/secondary/auc/motif");
    const auto cases = res.file("cases.json");
    r.check(rows && cases && aucCheck(e.describe(), *cases, *rows) == 0, "E04-RES",
            "the mid-rank AUC rows equal the count over every pair, with ties");
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.count(c + "ALL_SONGS/value") == 24 && d.count(c + "TRANSFORMS/value") == 7 &&
                r7e::join(d.strings(c + "LEVELS/value")) == "1,2,3,4" && r7e::near(d.num(c + "MU/value"), 0.8),
            "E04-001", "E04 sizes: 24 songs x 7 transforms x 4 levels, mu 0.8: " + d.brief());
    r.check(d.str(c + "RELATED_BY_CONSTRUCTION/value/0/0") == "main-02" &&
                d.str(c + "RELATED_BY_CONSTRUCTION/value/0/1") == "main-03" &&
                d.str(c + "RELATED_BY_CONSTRUCTION/value/1/0") == "main-13" &&
                d.str(c + "RELATED_BY_CONSTRUCTION/value/1/1") == "main-15" &&
                d.count(c + "RELATED_BY_CONSTRUCTION/value") == 2 && contains(d.str(c + "RELATED_SOURCE/value"), "2f4ad7b85"),
            "E04-002", "related-by-construction pairs copied with their source commit");
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e04/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E04-180", "no network or process module imported by the step list");
}

void foundBlock(mgh::Report& r, const r7e::Args& a, const r7e::Entry& e) {
    Envelope res = runCase(a, "found-noisy");  // US1-1, main-05 and main-06 miss level 4
    if (!r.check(res.exit == 0, "E04-B00", "found-noisy: analyze exit 0: " + res.brief())) return;
    r.check(rr(res, "outcome") == "support" && res.integer("/result/result/primary/n") == 24 &&
                res.integer("/result/result/primary/cases") == 672 && res.count("/result/result/primary/interval") == 2 &&
                rn(res, "primary/p_raw") < 0.05 && rn(res, "primary/estimate") > 0.8,
            "E04-010", "US1-1 found -> support: " + rr(res, "outcome") + " p " + rr(res, "primary/p_raw"));
    const auto* result = res.at("/result/result");
    std::string low = result ? r7e::dump(*result) : std::string();
    std::transform(low.begin(), low.end(), low.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    r.check(rn(res, "primary/mde") > 0 && !contains(low, "holm"), "E04-011", "MDE in recall units; raw p only");
    const auto cj = res.file("cases.json");
    const auto* negs = cj ? cj->find("negatives") : nullptr;
    r.check(cj && cj->find("cases") && cj->find("cases")->items.size() == 672 && negs && negs->items.size() == 336 &&
                r7e::text(cj->find("related_source")) == res.str("/result/result/secondary/related_by_construction/source"),
            "E04-012", "cases.json: 672 cases, 336 negatives of sources a and b (MG-286 absent here)");
    bool notSelf = negs && !negs->items.empty();
    if (negs)
        for (const auto& g : negs->items)
            if (r7e::text(g.find("source")) == "a")
                notSelf = notSelf && !contains(r7e::text(g.find("against")), r7e::text(g.find("motif_song")));
    r.check(notSelf, "E04-013", "source (a) is never the song itself");
    const std::string fp = "secondary/false_positive/motif/";
    r.check(rr(res, fp + "c/status") == "not_estimable" && res.integer("/result/result/" + fp + "a/primary_view/n") == 168 - 2,
            "E04-014", "US2-2 source c not_estimable; source a primary view drops the related pairs: " + rr(res, fp + "a/primary_view/n"));
    r.check(rn(res, "secondary/auc/motif/primary_view/estimate") > 0.97, "E04-015",
            "US2-3 separating scores (the missed cases tie at 0) -> AUC near 1: " + rr(res, "secondary/auc/motif/primary_view/estimate"));
    aucBlock(r, e, res);
    r.check(res.integer("/result/result/secondary/calibrated/motif/test_false_positive/k") == 0 &&
                rn(res, "secondary/calibrated/motif/test_recall/rate") > 0.9,
            "E04-016", "calibrated threshold: no test false positive, test recall above 0.9");
    const std::string sens = "secondary/recall_refusals_as_misses/";
    r.check(res.count("/result/result/secondary/refused_plantings") == 0 &&
                res.integer("/result/result/" + sens + "refused") == 0 &&
                rn(res, sens + "estimate") == rn(res, "primary/estimate"),
            "E04-017", "chore C36: without refusals the sensitivity equals the primary");
    // T003 (inputs_read): every labels.json the analysis read is listed with its sha256, inside the run folder.
    bool listed = res.count("/result/inputs_read") == 672;
    for (std::size_t i = 0; listed && i < 672; ++i) {
        const std::string p = res.str("/result/inputs_read/" + std::to_string(i) + "/path");
        listed = p.rfind("cases/", 0) == 0 && p.size() > 12 && p.substr(p.size() - 12) == "/labels.json" &&
                 res.str("/result/inputs_read/" + std::to_string(i) + "/sha256").size() == 64;
    }
    r.check(listed, "E04-018", "T003 inputs_read: the 672 labels.json files read, each with its sha256");

    res = runCase(a, "all-found");
    r.check(rr(res, "outcome") == "support" && contains(rr(res, "primary/note"), "limit p") && rn(res, "primary/p_raw") == 0,
            "E04-020", "every per-song recall equal (1.0): limit p = 0, support: " + rr(res, "primary/note"));
    std::vector<std::string> cal = res.strings("/result/result/secondary/folds/calibration");
    std::vector<std::string> test = res.strings("/result/result/secondary/folds/test");
    std::set<std::string> both(cal.begin(), cal.end());
    both.insert(test.begin(), test.end());
    r.check(cal.size() == 12 && test.size() == 12 && both.size() == 24 &&
                contains(rr(res, "secondary/folds/rule"), "20261203"),
            "E04-021", "folds: 12 + 12 songs, disjoint, the random.Random(20261203) split: " + rr(res, "secondary/folds/rule"));
}

void missedBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "missed-type");
    const std::string o = rr(res, "outcome");
    r.check((o == "contrary" || o == "support") &&
                r7e::join(res.strings("/result/result/primary/falsifier_types")) == "ornament" &&
                rn(res, "secondary/recall_by_transform/motif/ornament/rate") == 0,
            "E04-030", "US1-2 a missed type is named under the falsifier: " + o);
    res = runCase(a, "three-missed");
    r.check(rr(res, "outcome") == "contrary" && contains(rr(res, "reason"), "ornament"), "E04-032",
            "US1-2 contrary: " + rr(res, "reason"));
    res = runCase(a, "related-flag");
    const std::string fpa = "secondary/false_positive/motif/a/";
    r.check(res.integer("/result/result/" + fpa + "primary_view/k") == 0 &&
                res.integer("/result/result/" + fpa + "sensitivity_view/k") == 1 &&
                res.count("/result/result/secondary/related_flags") == 1 &&
                rr(res, "secondary/related_flags/0/id") == "a-main-02-transpose",
            "E04-034", "US2-1 / SC-003 related flag only in the sensitivity view and named");
    res = runCase(a, "crash");
    bool listed = false;
    for (std::size_t i = 0; i < res.count("/result/exclusions"); ++i)
        listed = listed || res.str("/result/exclusions/" + std::to_string(i) + "/unit") == "main-04-augment-L3|plant";
    r.check(res.integer("/result/result/primary/cases") == 671 && listed, "E04-036",
            "a crash excludes that case only and is listed");
}

void refusalBlock(mgh::Report& r, const r7e::Args& a) {
    // chore C36: refused plantings listed by song and counted as misses in the sensitivity; the primary is unchanged.
    const Envelope res = runCase(a, "refused");
    const Envelope crashed = runCase(a, "crash-refused");
    bool rows = res.count("/result/result/secondary/refused_plantings") == 2;
    for (const char* s : {"main-01", "main-02"}) {
        const std::string b = std::string("secondary/refused_plantings/") + s;
        rows = rows && res.count("/result/result/" + b) == 1 && rr(res, b + "/0/case") == std::string(s) + "-ornament-L4" &&
               rr(res, b + "/0/transform") == "ornament" && res.integer("/result/result/" + b + "/0/size") == 4 &&
               rr(res, b + "/0/refusal_code") == "transform.no_source" && res.integer("/result/result/" + b + "/0/exit") == 2;
    }
    r.check(rows && crashed.count("/result/result/secondary/refused_plantings") == 0, "E04-040",
            "chore C36: refused plantings listed by song with transform, size and refusal code");
    const std::string sens = "secondary/recall_refusals_as_misses/";
    r.check(res.integer("/result/result/" + sens + "denominator") == 672 && res.integer("/result/result/" + sens + "refused") == 2 &&
                r7e::near(rn(res, sens + "per_song/main-01"), 27.0 / 28) && r7e::near(rn(res, sens + "per_song/main-02"), 27.0 / 28) &&
                rn(res, "primary/per_song/main-01") == 1.0 && res.integer("/result/result/primary/cases") == 670 &&
                rn(res, sens + "estimate") < rn(res, "primary/estimate") && res.isNull("/result/result/" + sens + "disagreement"),
            "E04-042", "chore C36: the sensitivity counts the 2 refusals as misses over 672");
    const auto* p1 = res.at("/result/result/primary");
    const auto* p2 = crashed.at("/result/result/primary");
    const auto cj = res.file("cases.json");
    r.check(p1 && p2 && r7e::dump(*p1) == r7e::dump(*p2) && rr(res, "outcome") == rr(crashed, "outcome") && cj &&
                cj->find("cases") && !contains(r7e::dump(*cj->find("cases")), "refusal"),
            "E04-044", "chore C36: the primary with refusals is byte-identical to the old exclusion path (a crash); "
                       "cases.json is unchanged in shape");
    bool named = false;
    for (std::size_t i = 0; i < res.count("/result/exclusions"); ++i)
        named = named || (res.str("/result/exclusions/" + std::to_string(i) + "/unit") == "main-01-ornament-L4|plant" &&
                          res.str("/result/exclusions/" + std::to_string(i) + "/reason") == "refused exit 2 transform.no_source");
    r.check(named, "E04-046", "T019 a refused planting is named in the exclusions");
}

void sourceCBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "source-c");  // the planted MG-286 records through `studio corpus read`
    const std::string fpc = "secondary/false_positive/motif/c/primary_view/";
    const long long k = res.integer("/result/result/" + fpc + "k");
    const auto cj = res.file("cases.json");
    int reads = 0;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        const auto* argv = row.find("argv");
        reads += argv && argv->items.size() >= 4 && argv->items[2].text == "corpus" && argv->items[3].text == "read";
    }
    r.check(res.integer("/result/result/" + fpc + "n") == 168 && cj && cj->find("negatives") &&
                cj->find("negatives")->items.size() == 504 && k > 0 && k < 168 && reads == 1,
            "E04-050", "source (c) through the loader: 168 negatives, flagged rate measured, one declared corpus read: " +
                           std::to_string(k));
    res = runCase(a, "no-accepted-plan");
    r.check(rr(res, "secondary/false_positive/motif/c/reason") == "no accepted MG-286 plan", "E04-053",
            "no accepted MG-286 plan: source c not_estimable with the old reason");
    res = runCase(a, "one-song");
    r.check(rr(res, "outcome") == "not_estimable", "E04-055", "one song: not_estimable " + rr(res, "reason"));
}

void conditionBlocks(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E04", "all-found");
    // Condition 10: the first `lab detect` reply (call 3) without its required matches.
    e.missingKey(r, "all-found", 3, "{\"ok\": true, \"result\": {}}", "E04-K01");
    Envelope res = e.analyze(e.build("all-found", "raise"), {"--mode", "dry"},
                             std::string("{\"RESAMPLES\":200,\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E04-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.analyze(e.build("all-found", "registered"), {"--mode", "registered"}, std::string("{\"RESAMPLES\":200}"));
    r.check(res.exit == 7, "E04-R02", "test overrides are refused in registered mode: " + res.brief());
    e.o10(r, "all-found", "E04-O10");
    // US1-3: a catalog without `lab detect` stops at the catalog stage with the old check line, before any planting.
    const auto run = e.build("all-found", "no-detect");
    mgh::writeBytes(run / "recorded" / "call-0001.json",
                    "{\"ok\": true, \"result\": {\"commands\": [{\"id\": \"lab plant\"}, {\"id\": \"screen\"}]}}");
    r7e::Entry::relist(run);
    res = e.analyze(run, {"--mode", "dry", "--stage", "catalog"}, std::string("{\"RESAMPLES\":200}"));
    r.check(res.exit == 0 && rr(res, "stop/outcome") == "not_estimable" &&
                r7e::join(res.strings("/result/result/check")) == "catalog,missing,lab detect",
            "E04-060", "US1-3 no lab detect -> not_estimable at the catalog stage, check line catalog missing lab detect: " +
                           res.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e04, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e04");
    mgh::Report r("r6_e04");
    if (!r.check(a.error.empty(), "E04-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E04");
    if (const std::string cases = option(argc, argv, "--cases"); !cases.empty())
        return aucCheck(e.describe(), mgh::parseJson(mgh::readBytes(cases)),
                        mgh::parseJson(mgh::readBytes(option(argc, argv, "--auc"))));
    e.verifyFixtures(r, "E04-F");
    r7e::verifyRoots(r, a, "E04-F");
    settingsBlock(r, e);
    foundBlock(r, a, e);
    missedBlock(r, a);
    refusalBlock(r, a);
    sourceCBlock(r, a);
    conditionBlocks(r, a);
    std::printf("retired old sites: %zu\n", sizeof kRetired / sizeof kRetired[0]);
    return r.finish();
}
