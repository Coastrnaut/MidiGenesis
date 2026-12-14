// research.r6_e44 (MG-801, R6-149; MG-978 Round 7 HD): the E44 effective number of metrics analysis, fixture-fed.
// Converted from tests/r6/e44/test_e44.py (assertion map specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/
// evidence/test_e44.assertion-map.md). Each scenario of the old simulated studio (24 songs x 5 seeds x 4 engine
// families of planted `validity matrix` replies: independent noise, copies, a column unknown on a third of the songs, a
// constant; a synthetic recorded corpus read through the plan item 220 loader; a family collapsed to fallback; crashes; no
// command) is a recorded run folder of the E44 step list built from tests/r6/e44/recorded/ and analysed by
// `mg_evidence entry analyze --entry E44` as a subprocess. The chore C19 census runs on the four real captures of
// tests/r6/e44/fixtures (read only, registration-frozen); the chore C29 cells without a required key and the "kept
// declared" family are planted here on a copy of the recorded run. No studio process runs. Expected values are
// hand-written constants. The bounded real-binary dry run is research.r6_e44_dry_run.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

// Old sites with no new assertion: the simulated studio's own stub and call-shape asserts (the fake studio is removed).
[[maybe_unused]] const char* const kRetired[] = {"E44-122", "E44-132", "E44-136"};
const char* const kFamilies[] = {"declared", "primary", "alternate", "contrast"};
const std::string kRes = "/result/result/";

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

std::string canon(const Envelope& e, const std::string& ptr) {
    const auto* v = e.at(ptr);
    return v ? mgh::canonical(*v) : std::string("(missing)");
}

// The runner's result validation (old RX.validate(...) == []): `entry check-result` on the written result.
bool resultValid(const r7e::Entry& e, const Envelope& res, const std::string& name) {
    const auto* v = res.at("/result/result");
    if (!v) return false;
    const auto p = e.args().work / (name + ".result.json");
    mgh::writeBytes(p, mgh::canonical(*v));
    return e.evidence({"entry", "check-result", p.string()}).exit == 0;
}

std::vector<std::vector<std::string>> argvs(const Envelope& res) {
    std::vector<std::vector<std::string>> out;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        std::vector<std::string> a;
        for (const auto& x : row.find("argv")->items) a.push_back(x.text);
        out.push_back(a);
    }
    return out;
}

std::string after(const std::vector<std::string>& a, const std::string& flag) {
    for (std::size_t i = 0; i + 1 < a.size(); ++i)
        if (a[i] == flag) return a[i + 1];
    return std::string();
}

void describeBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.equal(r7e::join(d.strings(c + "FAMILIES/value")), std::string("declared,primary,alternate,contrast"), "E44-305");
    // A census: the Index row of the preregistered entry has weight `census` (not `contrast`, the confirmatory weight).
    std::string weight;
    {
        const std::string text = mgh::readBytes(e.args().src / "docs/lab/round6/experiments-r6.md");
        const auto at = text.find("\n| [E44](#e44) |");
        if (at != std::string::npos) {
            std::vector<std::string> cells;
            std::string cell;
            for (std::size_t i = at + 2; i < text.size() && text[i] != '\n'; ++i) {
                if (text[i] == '|') {
                    cells.push_back(cell);
                    cell.clear();
                } else if (text[i] != '\r') {
                    cell += text[i];
                }
            }
            if (cells.size() > 2) weight = cells[2];  // entry, title, weight
        }
    }
    r.check(r7e::join(d.strings(c + "SEEDS/value")) == "20261203,20261204,20261205,20261206,20261207" &&
                d.integer(c + "SEED/value") == 20261203 && d.integer(c + "RESAMPLES/value") == 10000 &&
                d.integer(c + "NULL_SHUFFLES/value") == 1000 && weight == " census ",
            "E44-307", "E44 settings: five run seeds, bootstrap 10,000 at seed 20261203, 1,000 shuffles; a census (weight '" +
                           weight + "'): " + d.brief());
    int songs = 0;
    std::error_code ec;
    for (const auto& f : std::filesystem::directory_iterator(e.args().src / d.str(c + "SONGS/value"), ec))
        songs += f.path().extension() == ".mgl";
    r.check(songs == 24, "E44-310", "the 24 R6-004 songs: " + std::to_string(songs));
    r.check(d.count("/result/deviations") == 5, "E44-425", "DEVIATIONS lists the five method notes");
    r.equal(r7e::join(d.strings("/result/methods")), std::string("spearman,effective_number,cluster_bootstrap_ci"), "E44-D01");
}

void independentBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("independent");  // US1-1 at the full 10,000 resamples
    if (!r.check(res.exit == 0, "E44-B00", "independent: analyze exit 0: " + res.brief())) return;
    const std::string pr = kRes + "primary/";
    const double est = res.num(pr + "estimate"), lo = res.num(pr + "interval/0"), hi = res.num(pr + "interval/1");
    r.check(res.str(kRes + "outcome") == "support" && std::fabs(est - 5) <= 1.25 && 3.0 <= lo && lo <= hi &&
                hi <= 5.0 + 1e-9 && res.integer(pr + "resamples") == 10000 && res.integer(pr + "n_realisations") == 480 &&
                res.integer(pr + "n_songs") == 24 && resultValid(e, res, "independent"),
            "E44-322", "US1-1 five independent columns: ratio near 5 with an interval, support: " + canon(res, kRes + "primary"));
    const auto calls = argvs(res);
    r.check(calls.size() == 1 + 480, "E44-326", "one call per song, seed and family: " + std::to_string(calls.size()));
    const std::string fam = kRes + "secondary/families/";
    bool perFamily = true;
    for (const char* f : kFamilies) {
        const std::string p = fam + "per_family/" + f + "/";
        perFamily = perFamily && res.integer(p + "observed") == 120 && res.integer(p + "distinct_realisations") == 120 &&
                    res.count(p + "per_song") == 24;
    }
    r.check(res.integer(fam + "expected_rows") == 480 && res.integer(fam + "planned_rows") == 480 &&
                res.integer(fam + "observed_rows") == 480 && res.integer(fam + "clusters") == 24 && perFamily &&
                res.integer(fam + "per_family/declared/substituted") == 0 &&
                res.integer(fam + "per_family/contrast/kept_declared") == 120 &&
                res.integer(fam + "per_family/primary/authored_cells") == 120,
            "E44-329", "MG-897: 480 rows in 24 clusters, distinct realisations and cell counts per family");
    bool once = true;
    for (const char* f : kFamilies) {
        int n = 0;
        for (const auto& a : calls) n += after(a, "--engine-family") == f;
        once = once && n == 120;
    }
    int withFamily = 0;
    for (const auto& a : calls) withFamily += !after(a, "--engine-family").empty();
    r.check(once && withFamily == 480, "E44-335", "MG-897: every song and seed realised once per family");
    r.check(std::fabs(res.num(kRes + "secondary/fast_minus_toolkit")) <= 1e-9, "E44-162",
            "fast ratio equals the toolkit (independent): " + res.str(kRes + "secondary/fast_minus_toolkit"));
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("planted");  // US1-2, US1-4, US2 (300 resamples, 40 shuffles: the case's overrides)
    const std::string pr = kRes + "primary/", sec = kRes + "secondary/";
    const double est = res.num(pr + "estimate");
    r.check(res.str(kRes + "outcome") == "support" && res.integer(pr + "n_metrics") == 8 &&
                res.integer(pr + "n_columns") == 10 && res.integer(pr + "n_registry") == 124 &&
                resultValid(e, res, "planted"),
            "E44-341", "US1 planted table: 8 metrics kept of 10 columns: " + canon(res, kRes + "primary"));
    r.check(canon(res, sec + "clusters") == "[[\"copy.x\",\"copy.y\",\"copy.z\"]]" &&
                canon(res, sec + "partners/copy.x") == "[\"copy.y\",\"copy.z\"]" && 4.2 <= est && est <= 5.0,
            "E44-343", "US1-2 copies form one cluster, ratio near 64/14: " + canon(res, sec + "clusters") + " " +
                           res.str(pr + "estimate"));
    bool gap = false, flat = false;
    for (std::size_t i = 0; i < res.count(sec + "excluded"); ++i) {
        const std::string p = sec + "excluded/" + std::to_string(i) + "/";
        gap = gap || (res.str(p + "metric") == "gap.u" && res.num(p + "unknown_share") > 0.2);
        flat = flat || (res.str(p + "metric") == "flat.c" && res.str(p + "reason") == "constant");
    }
    r.check(res.count(sec + "excluded") == 2 && gap && flat, "E44-346",
            "US1-4 unknown and constant metrics excluded and listed: " + canon(res, sec + "excluded"));
    r.check(res.str(sec + "control/holds") == "true" && res.str(sec + "control/metric") == "copy.x" &&
                res.num(sec + "control/rho") == 1.0,
            "E44-348", "duplicated-metric control holds: " + canon(res, sec + "control"));
    double sum = 0;
    for (std::size_t i = 0; i < res.count(sec + "eigenvalues"); ++i) sum += res.num(sec + "eigenvalues/" + std::to_string(i));
    const long long c80 = res.integer(sec + "components_80"), c90 = res.integer(sec + "components_90");
    r.check(res.count(sec + "eigenvalues") == 8 && std::fabs(sum - 8) <= 1e-9 && 1 <= c80 && c80 <= c90 && c90 <= 8 &&
                res.integer(sec + "kaiser") >= 1 && std::fabs(res.num(sec + "fast_minus_toolkit")) <= 1e-9,
            "E44-351", "US2 eigenvalue profile, components at 80/90%, Kaiser");
    const std::string nl = sec + "null/";
    r.check(res.integer(nl + "shuffles") == 40 && res.integer(nl + "defined") == 40 &&
                res.num(nl + "p2_5") <= res.num(nl + "median") && res.num(nl + "median") <= res.num(nl + "p97_5") &&
                res.num(nl + "median") > est,
            "E44-355", "US2 column-shuffle null above the planted structure: " + canon(res, sec + "null"));
    std::vector<std::string> seeds;
    bool stable = res.count(sec + "stability") == 5;
    for (std::size_t i = 0; i < res.count(sec + "stability"); ++i) {
        const std::string p = sec + "stability/" + std::to_string(i) + "/";
        seeds.push_back(res.str(p + "seed"));
        const double ri = res.num(p + "rand_index");
        stable = stable && res.integer(p + "n") == 96 && ri >= 0 && ri <= 1 && res.integer(p + "clusters") >= 1;
    }
    r.check(stable && r7e::join(seeds) == "20261203,20261204,20261205,20261206,20261207", "E44-358",
            "US2 per-seed stability with Rand index: " + canon(res, sec + "stability"));
    const auto reals = res.file("realisations.json");
    const auto mat = res.file("matrix.json");
    std::vector<std::string> metrics;
    if (mat && mat->find("metrics"))
        for (const auto& m : mat->find("metrics")->items) metrics.push_back(m.text);
    r.check(reals && reals->items.size() == 480 &&
                r7e::join(metrics) == "copy.x,copy.y,copy.z,ind.a,ind.b,ind.c,ind.d,ind.e",
            "E44-360", "realisations.json and matrix.json written: " + r7e::join(metrics));
    r.check(res.str(sec + "recorded_plans/status") == "not_estimable" &&
                canon(res, sec + "recorded_plans/missing_sources") == "[\"ev/MG-286/absent\"]",
            "E44-363", "US3 missing corpus source: stratum not_estimable with the source; primary support");
    // US1-3 (old: a broken control path through a replaced control_column): the void branch cannot be reached through
    // recorded inputs (the control is the first kept metric entered again); its inputs are asserted instead.
    r.check(!metrics.empty() && res.str(sec + "control/metric") == metrics[0] &&
                res.str(sec + "control/clustered") == "true" && res.num(sec + "control/rho") == 1.0,
            "E44-406", "US1-3 the control is the first kept metric entered again, clustered with rho 1: " +
                           canon(res, sec + "control"));
}

void recordedBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("recorded-corpus");  // US3
    const std::string rp = kRes + "secondary/recorded_plans/";
    bool local = res.count(rp + "plans") == 5;
    for (std::size_t i = 0; i < res.count(rp + "plans"); ++i)
        local = local && res.str(rp + "plans/" + std::to_string(i) + "/provider") == "local";
    r.check(res.str(kRes + "outcome") == "support" && res.str(rp + "status") == "observed" &&
                res.integer(rp + "n_plans") == 5 && local && res.integer(kRes + "primary/n_realisations") == 480 &&
                resultValid(e, res, "recorded"),
            "E44-368", "US3 recorded plans: own block, 5 plans, never pooled: " + res.str(rp + "status"));
    int plans = 0;
    bool seed = true;
    for (const auto& a : argvs(res)) {
        const std::string in = after(a, "--input");
        if (in.empty() || std::filesystem::path(in).parent_path().filename() != "mgl") continue;
        ++plans;
        seed = seed && after(a, "--seed") == "20261203";
    }
    r.check(plans == 5 && seed, "E44-373", "US3 each accepted plan realised once at seed 20261203: " + std::to_string(plans));
    const std::string cen = kRes + "secondary/families/census/", dd = kRes + "secondary/dedup_sensitivity/";
    r.check(res.integer(cen + "distinct") == 480 && canon(res, cen + "collapsed") == "[]" &&
                canon(res, cen + "duplicate_groups") == "[]" &&
                res.integer(cen + "per_family/contrast/own_engine") == 480 && res.integer(dd + "removed") == 0 &&
                std::fabs(res.num(dd + "estimate") - res.num(kRes + "primary/estimate")) <= 1e-12 &&
                contains(res.str(dd + "label"), "exploratory") && res.integer(kRes + "primary/n_distinct") == 480,
            "E44-377", "chore C19: no duplicates -> 480 distinct, nothing collapsed, dedup equals the primary: " +
                           canon(res, kRes + "secondary/dedup_sensitivity"));
}

void collapseBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("collapse");  // chore C19: the contrast family planted as collapsed to fallback
    const std::string cen = kRes + "secondary/families/census/", pc = cen + "per_family/contrast/",
                      dd = kRes + "secondary/dedup_sensitivity/";
    r.check(res.str(kRes + "outcome") == "support" && res.integer(kRes + "primary/n_realisations") == 480 &&
                resultValid(e, res, "collapse") && canon(res, cen + "collapsed") == "[\"contrast\"]" &&
                res.str(pc + "status") == "collapsed to fallback" && res.integer(pc + "duplicate_realisations") == 120 &&
                res.integer(cen + "per_family/primary/duplicate_realisations") == 120 &&
                res.integer(cen + "distinct") == 360 && res.count(cen + "duplicate_groups") == 120 &&
                res.integer(pc + "fallback_cells") == 480 &&
                canon(res, pc + "per_song/main-01/refusals") == "{\"af_ground_bass [form.infeasible]\":20}" &&
                res.count(pc + "no_contrast_songs") == 24 && res.integer(dd + "removed") == 120 &&
                res.integer(dd + "n_realisations") == 360 && res.integer(dd + "resamples") == 300 &&
                res.integer(dd + "seed") == 20261203,
            "E44-390", "chore C19: a planted collapsed family: duplicates, 'collapsed to fallback', 360 of 480 distinct, kept "
                       "in the primary, dedup sensitivity on 360: " + canon(res, cen + "collapsed") + " " +
                           res.str(cen + "distinct"));
    r.check(res.str(pc + "status") == "collapsed to fallback" && canon(res, cen + "collapsed") == "[\"contrast\"]" &&
                canon(res, cen + "kept_declared") == "[]",
            "E44-244", "chore C29: fallback rows account for the picks -> 'collapsed to fallback'");
    r.check(std::fabs(res.num(kRes + "secondary/fast_minus_toolkit")) <= 1e-9, "E44-B62",
            "fast ratio equals the toolkit (duplicated realisations): " + res.str(kRes + "secondary/fast_minus_toolkit"));
}

void fixtureBlock(mgh::Report& r, const r7e::Entry& e) {
    // Condition 9: the real captures carry every key the census reads.
    const Envelope d = e.describe();
    std::vector<std::string> keys = d.strings("/result/constants/FAMILY_COUNTS/value");
    keys.insert(keys.end(), {"fallbacks", "notes_sha256", "name"});
    std::string missing;
    for (const char* f : kFamilies) {
        mgh::JsonValue env;
        try {
            env = r7e::parse(mgh::readBytes(e.args().src / "tests/r6/e44/fixtures" /
                                            (std::string("validity-matrix-01_ignition-") + f + ".json")));
        } catch (const std::exception& ex) {
            missing += std::string(f) + ": " + ex.what() + "; ";
            continue;
        }
        const auto* fam = r7e::pointer(env, "/result/engine_family");
        for (const auto& k : keys)
            if (!fam || !fam->find(k)) missing += std::string(f) + "." + k + " ";
        for (const char* k : {"columns", "pieces"})
            if (!r7e::pointer(env, std::string("/result/") + k)) missing += std::string(f) + "." + k + " ";
        if (fam && fam->find("fallbacks"))
            for (const auto& fb : fam->find("fallbacks")->items)
                for (const char* k : {"refusing_engine", "diagnostic", "fallback_engine", "track", "section"})
                    if (!fb.find(k)) missing += std::string(f) + ".fallbacks[]." + k + " ";
    }
    r.check(d.exit == 0 && keys.size() == 9 && missing.empty(), "E44-178",
            "condition 9: real validity matrix replies carry every key the census reads: missing " + missing);
    // Chore C19 acceptance on the real captures (main-01 = 01_ignition, seed 20261203; main-02 = the same captures with
    // varied values and hashes so two songs remain).
    const Envelope res = e.run("real-fixture");
    const std::string cen = kRes + "secondary/families/census/", con = cen + "per_family/contrast/";
    r.check(res.integer(con + "per_song/main-01/fallback_cells") == 5 && res.integer(con + "per_song/main-01/own_engine") == 28 &&
                canon(res, con + "per_song/main-01/refusals") ==
                    "{\"af_ground_bass [form.infeasible]\":2,\"at_broken_contrary [accompaniment.infeasible]\":3}" &&
                res.integer(cen + "per_family/declared/per_song/main-01/own_engine") == 33 &&
                canon(res, cen + "collapsed") == "[]" && res.integer(cen + "distinct") == 8,
            "E44-192", "chore C19 acceptance: 01_ignition contrast has 5 of 33 fallback cells with refusing engine and "
                       "diagnostic: " + canon(res, con + "per_song/main-01"));
}

// The steps.json reals row of (unit, seed, family) in a built run: its call number, or -1.
int callOf(const std::filesystem::path& run, const std::string& unit, const std::string& seed, const std::string& family) {
    const auto steps = r7e::parse(mgh::readBytes(run / "steps.json"));
    for (const auto& x : steps.find("reals")->items)
        if (r7e::text(x.find("unit")) == unit && r7e::text(x.find("seed")) == seed && r7e::text(x.find("family")) == family)
            return std::stoi(x.find("call")->text);
    return -1;
}

void strictBlock(mgh::Report& r, const r7e::Entry& e) {
    // Chore C29 item 1: a cell without own_engine, fallbacks or notes_sha256 is a runner failure (exit 5 naming the key;
    // the old analysis raised KeyError and the run recorded not_run).
    bool all = true;
    std::string got;
    for (const char* key : {"notes_sha256", "own_engine", "fallbacks"}) {
        const auto run = e.build("planted", std::string("no-") + key);
        const int call = callOf(run, "main-03", "20261205", "alternate");
        auto doc = r7e::parse(r7e::Entry::callBytes(run, call));
        // Mutation `--mutate strict-inv-1`: the key stays, as the old side's mutated drop names another song.
        if (e.args().mutate != "strict-inv-1") r7e::erase(doc, std::string("/result/engine_family/") + key);
        r7e::Entry::setCall(run, call, r7e::dump(doc));
        const Envelope res = e.analyzeCase("planted", run);
        all = all && call > 0 && res.exit == 5 && contains(res.errorMessage(), key);
        got += std::string(key) + ": " + res.brief() + "; ";
    }
    r.check(all, "E44-220", "chore C29: a planted cell without a required key is a runner failure: " + got);
    // Chore C29 item 2: no own-engine pick and no fallback rows -> "kept declared (no own-engine pick)".
    const auto run = e.build("planted", "kept");
    const auto steps = r7e::parse(mgh::readBytes(run / "steps.json"));
    mgh::JsonValue none;
    none.kind = mgh::JsonValue::Kind::Array;
    for (const auto& x : steps.find("reals")->items) {
        if (r7e::text(x.find("family")) != "alternate") continue;
        const int call = std::stoi(x.find("call")->text);
        auto doc = r7e::parse(r7e::Entry::callBytes(run, call));
        r7e::set(doc, "/result/engine_family/own_engine", r7e::jnum("0"));
        r7e::set(doc, "/result/engine_family/substituted", r7e::jnum("0"));
        r7e::set(doc, "/result/engine_family/kept_declared", r7e::jnum("5"));
        r7e::set(doc, "/result/engine_family/fallback", r7e::jnum("0"));
        r7e::set(doc, "/result/engine_family/fallbacks", none);
        r7e::Entry::setCall(run, call, r7e::dump(doc));
    }
    const Envelope res = e.analyzeCase("planted", run);
    const std::string cen = kRes + "secondary/families/census/";
    r.check(res.str(cen + "per_family/alternate/status") == "kept declared (no own-engine pick)" &&
                canon(res, cen + "collapsed") == "[]" && canon(res, cen + "kept_declared") == "[\"alternate\"]",
            "E44-234", "chore C29: no own-engine pick without fallback rows -> 'kept declared (no own-engine pick)': " +
                           res.str(cen + "per_family/alternate/status") + " " + res.brief());
}

void exclusionBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("crash-some");
    r.check(res.str(kRes + "outcome") == "support" && res.integer(kRes + "primary/n_realisations") == 456 &&
                res.integer(kRes + "primary/n_songs") == 23 && res.count("/result/exclusions") == 24 &&
                resultValid(e, res, "crash-some") && res.integer(kRes + "secondary/families/observed_rows") == 456 &&
                res.integer(kRes + "secondary/families/planned_rows") == 480,
            "E44-410", "excluded calls are counted and listed, never resent: " + std::to_string(res.count("/result/exclusions")));
    res = e.run("crash-all");
    r.check(res.str(kRes + "outcome") == "not_estimable" && res.count("/result/exclusions") == 480 &&
                resultValid(e, res, "crash-all"),
            "E44-415", "every call excluded: not_estimable: " + res.str(kRes + "reason"));
    res = e.run("no-command");
    r.check(res.str(kRes + "outcome") == "not_estimable" && resultValid(e, res, "no-command"), "E44-418", "missing command");
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the catalog's `commands` is required (call 1).
    e.missingKey(r, "planted", 1, "{\"ok\": true, \"result\": {}}", "E44-K01");
    // Condition 5: a raising analysis ends as the old not_run analysis_error did (the R8 test-mode hook, dry only).
    const Envelope res = e.analyze(e.build("planted", "raise"), {"--mode", "dry"},
                                   std::string("{\"RESAMPLES\":300,\"NULL_SHUFFLES\":40,\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E44-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    const Envelope reg = e.analyze(e.build("planted", "registered"), {"--mode", "registered"},
                                   std::string("{\"RESAMPLES\":300}"));
    r.check(reg.exit == 7, "E44-R02", "test overrides are refused in registered mode: " + reg.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e44, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e44");
    mgh::Report r("r6_e44");
    if (!r.check(a.error.empty(), "E44-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E44");
    e.verifyFixtures(r, "E44-F");
    describeBlock(r, e);
    independentBlock(r, e);
    plantedBlock(r, e);
    recordedBlock(r, e);
    collapseBlock(r, e);
    fixtureBlock(r, e);
    strictBlock(r, e);
    exclusionBlock(r, e);
    e.o10(r, "planted", "E44-O10");
    conditionBlocks(r, e);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E44-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E44-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
