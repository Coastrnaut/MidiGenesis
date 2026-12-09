// research.r6_e39 (MG-822, R6-128; MG-979 Round 7 HD): the E39 specification curve over the confirmatory primaries,
// fixture-fed. Converted from tests/r6/e39/test_e39.py (assertion map specs/979-mg-979-convert-entry-tests-e48-e49-e39-
// e50-e56-e58/evidence/test_e39.assertion-map.md). Each planted root of the old test (controls, a claim-reason registry,
// planted source results and raw tables, the family table) is rebuilt from tests/r6/e39/recorded/roots/ (the controls
// read in place from tests/r6/e39/controls/) and analysed by `mg_evidence entry analyze --entry E39` as a subprocess on a
// run folder holding only steps.json (E39 makes no studio call). Expected values are hand-written constants. The runner
// block runs the registered entry through the repository's runner on a planted root with the mg_evidence folder as
// --dev-bin (no studio binary, never of record). Offline only.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <system_error>
#include <vector>

namespace {

namespace fs = std::filesystem;
using r7e::Envelope;

const std::string kResults = "docs/lab/engineering/rounds/round6/results";

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    std::size_t at = 0;
    while ((at = s.find(from, at)) != std::string::npos) {
        s.replace(at, from.size(), to);
        at += to.size();
    }
    return s;
}

// The planted root of a case (recorded/roots/<name>.json): rows `src` (a tracked file, hash-checked), `copy` (a
// committed file read in place) or `blob` (recorded bytes, @RUN@/@WORK@/@SRC@ replaced).
void plantRoot(const r7e::Args& a, const std::string& name, const fs::path& dir, const fs::path& run) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const auto doc = r7e::parse(mgh::readBytes(a.recorded / "roots" / (name + ".json")));
    for (const auto& f : doc.find("files")->items) {
        const std::string rel = r7e::text(f.find("path"));
        std::string bytes;
        if (const auto* s = f.find("src"))
            bytes = r7e::recordedSource(r7e::srcFile(a, s->text), r7e::text(f.find("sha256")));
        else if (const auto* c = f.find("copy")) bytes = mgh::readBytes(a.src / c->text);
        else {
            bytes = mgh::readBytes(a.recorded / "blobs" / r7e::text(f.find("blob")));
            bytes = replaceAll(bytes, "@RUN@", run.generic_string());
            bytes = replaceAll(bytes, "@WORK@", run.parent_path().generic_string());
            bytes = replaceAll(bytes, "@SRC@", dir.generic_string());
        }
        mgh::writeBytes(dir / rel, bytes);
    }
}

void rootRows(mgh::Report& r, const r7e::Args& a, const std::string& id) {
    std::error_code ec;
    int rows = 0;
    for (const auto& de : fs::directory_iterator(a.recorded / "roots", ec)) {
        const auto doc = r7e::parse(mgh::readBytes(de.path()));
        for (const auto& f : doc.find("files")->items) {
            ++rows;
            const std::string rel = r7e::text(f.find("path"));
            bool ok = false;
            if (const auto* s = f.find("src"))
                ok = mgh::sha256Hex(r7e::recordedSource(r7e::srcFile(a, s->text), r7e::text(f.find("sha256")))) ==
                     r7e::text(f.find("sha256"));
            else if (const auto* c = f.find("copy"))
                ok = startsWith(c->text, "tests/r6/e39/controls/") && fs::is_regular_file(a.src / c->text, ec);
            else ok = mgh::sha256File(a.recorded / "blobs" / r7e::text(f.find("blob"))) == r7e::text(f.find("sha256"));
            r.check(ok, id, de.path().filename().string() + ": " + rel + " source");
        }
    }
    r.check(rows > 0, id + ".count", "root rows listed: " + std::to_string(rows));
}

std::map<std::string, std::string> tree(const fs::path& dir) {
    std::map<std::string, std::string> t;
    std::error_code ec;
    for (const auto& de : fs::recursive_directory_iterator(dir, ec))
        if (de.is_regular_file()) t[fs::relative(de.path(), dir).generic_string()] = mgh::sha256File(de.path());
    return t;
}

struct Run {
    Envelope env;
    fs::path root, run;
    std::map<std::string, std::string> before;
};

// Builds the case's root and a run folder with steps.json only, then `entry analyze --mode <mode>` with the case's test
// overrides (RESAMPLES 99, as the old test bounded its in-process runs).
Run analyze(const r7e::Entry& e, const std::string& name, const std::string& mode = "dry",
            const std::string& overrides = std::string()) {
    const auto& a = e.args();
    Run x;
    x.root = a.work / (name + "-root");
    x.run = a.work / (name + "-run");
    std::error_code ec;
    fs::remove_all(x.run, ec);
    std::string recorded = name;  // --case-alias (mutation runs): the root of another recorded case
    for (const auto& [from, to] : a.aliases)
        if (from == name) recorded = to;
    const auto c = e.caseDoc(recorded);
    plantRoot(a, r7e::text(c.find("root")), x.root, x.run);
    x.before = tree(x.root / kResults);
    mgh::writeBytes(x.run / "steps.json", "{\"schema\":\"mg.entry.steps/1\",\"run_id\":\"r7-e39\",\"entry\":\"E39\","
                                          "\"context\":{},\"calls\":[]}");
    auto ovrDoc = r7e::parse(overrides.empty() ? r7e::dump(*c.find("overrides")) : overrides);
    for (const auto& [k, v] : a.plants) r7e::set(ovrDoc, "/" + k, r7e::parse(v));  // --plant-override (mutation runs)
    const std::string ovr = r7e::dump(ovrDoc);
    const fs::path ovrFile = a.work / (name + "-overrides.json");
    mgh::writeBytes(ovrFile, ovr);
    x.env = e.evidence({"entry", "analyze", "--entry", "E39", "--run", x.run.string(), "--mode", mode,
                        "--test-overrides", ovrFile.string(), "--root", x.root.string()});
    x.env.run = x.run;
    return x;
}

std::map<std::string, std::string> notRun(const Envelope& res) {
    std::map<std::string, std::string> m;
    if (const auto* v = res.at("/result/result/not_run"))
        for (const auto& row : v->items) m[r7e::text(row.find("entry"))] = r7e::text(row.find("reason"));
    return m;
}

std::map<std::string, std::string> notCovered(const Envelope& res) {  // entry -> m2
    std::map<std::string, std::string> m;
    if (const auto* v = res.at("/result/result/not_covered"))
        for (const auto& row : v->items) m[r7e::text(row.find("entry"))] = r7e::text(row.find("m2"));
    return m;
}

std::string per(const Envelope& res, const std::string& entry, const std::string& key) {
    if (const auto* v = res.at("/result/result/primary/per"))
        for (const auto& row : v->items)
            if (r7e::text(row.find("entry")) == entry) {
                const auto* k = row.find(key);
                if (!k) return "<absent>";
                return k->kind == mgh::JsonValue::Kind::Null ? "null" : k->kind == mgh::JsonValue::Kind::Bool
                                                                            ? (k->boolean ? "true" : "false")
                                                                            : k->text;
            }
    return "<no row>";
}

std::string m2Note;  // `entry describe --entry E39` M2_NOTE

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    const std::string lv = c + "LEVELS/value/";
    r.check(d.exit == 0 && d.integer(c + "RESAMPLES/value") == 1999 && d.count(c + "LEVELS/value") == 6 &&
                r7e::join(d.strings(lv + "aggregation")) == "seed_mean,seed_median,first_seed" &&
                r7e::join(d.strings(lv + "zeros")) == "drop,pratt" &&
                r7e::join(d.strings(lv + "exclusions")) == "as_registered,failures_as_failures" &&
                r7e::join(d.strings(lv + "unknown")) == "exclude,pessimistic,incomparable" &&
                r7e::join(d.strings(lv + "test")) == "wilcoxon,sign,permutation" &&
                r7e::join(d.strings(lv + "interval")) == "percentile,cluster_percentile",
            "E39-110", "E39's six frozen dimensions and levels (216 specifications), 1,999 resamples: " + d.brief());
    m2Note = d.str(c + "M2_NOTE/value");
    // Old: the module's RESAMPLES set to 99 for the in-process cases; new: RESAMPLES is the only overridable constant.
    std::vector<std::string> over;
    for (const auto& k : d.keys("/result/constants"))
        if (d.str(c + k + "/overridable") == "true") over.push_back(k);
    r.equal(r7e::join(over), std::string("RESAMPLES"), "E39-S01");
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    const Run x = analyze(e, "planted");
    const Envelope& res = x.env;
    if (!r.check(res.exit == 0, "E39-B00", "planted: analyze exit 0: " + res.brief())) return;
    const std::string R = "/result/result/";
    r.check(res.str(R + "controls/robust/label") == "robust" && res.str(R + "controls/fragile/label") == "fragile",
            "E39-123", "SC-001 controls labelled robust and fragile");
    r.equal(res.str(R + "controls/fragile/most_influential_dimension"), std::string("zeros"), "E39-125");
    r.check(res.str(R + "outcome") == "support" && per(res, "E02", "label") == "robust" && per(res, "E02", "share") == "1.0" &&
                per(res, "E02", "n") == "216" && per(res, "E02", "sampled") == "false",
            "E39-129", "E02 labelled robust over 216: " + per(res, "E02", "share") + " " + per(res, "E02", "n"));
    auto nr = notRun(res);
    r.check(nr["E03"] == "no raw table" && contains(nr["E04"], "differs from the source manifest") &&
                contains(nr["E06"], "not_estimable") && contains(nr["E08"], "not listed"),
            "E39-131", "US1/AC3 per-primary not_run with reasons: E03 " + nr["E03"] + "; E04 " + nr["E04"]);
    r.check(per(res, "E10", "label") == "not_estimable" && per(res, "E10", "share") == "null", "E39-134",
            "a frozen estimate of exactly zero has no sign: share not_estimable");
    r.check(r7e::join(res.strings(R + "secondary/E05/skipped_dimensions")) == "zeros" && per(res, "E05", "n") == "108",
            "E39-136", "US2/AC2 a skipped dimension is listed (108 specifications)");
    std::set<std::string> keys;
    for (const char* list : {"primary/per", "not_run"})
        if (const auto* v = res.at(R + list))
            for (const auto& row : v->items) keys.insert(r7e::text(row.find("key")));
    r.check(keys == std::set<std::string>{"E02.primary", "E03.primary", "E04.primary", "E05.primary", "E06.primary",
                                          "E08.primary", "E10.primary", "E32.primary", "E50.primary", "E59.primary",
                                          "E63.primary"},
            "E39-139", "SC-002 every claim-reason member appears once, exploratory ones not: " + std::to_string(keys.size()));
    const auto cov = notCovered(res);
    r.check(startsWith(nr["E59"], "not representable: two-sample AUC (planted)") && contains(nr["E59"], "M-2") &&
                startsWith(nr["E32"], "not representable: no runner on main yet") && cov.size() == 2 &&
                cov.count("E32") && cov.count("E59") && cov.at("E32") == "mixed" && cov.at("E59") == "mixed",
            "E39-143", "C13 condition 4: not-representable primaries named with their reason, mixed under M-2");
    r.check(per(res, "E63", "label") == "not_estimable" && per(res, "E63", "share") == "null", "E39-147",
            "C13 condition 3: a frozen estimate within 1e-12 of zero has sign zero, never rounded to a sign");
    const auto* z63 = res.at(R + "secondary/E63/zero_differences");
    r.check(z63 && z63->kind == mgh::JsonValue::Kind::Number && z63->text.find_first_of(".eE") == std::string::npos,
            "E39-150", "chore C20: the sign-zero case (E63, 5e-13) still carries an integer zero_differences");
    r.check(contains(res.str(R + "secondary/E50/substitute_test_level"), "substitute test level") &&
                res.integer(R + "secondary/E50/zero_differences") == 1 &&
                res.integer(R + "secondary/E02/zero_differences") == 0 &&
                contains(res.str(R + "zeros_note"), "MG-714 uses one zeros choice"),
            "E39-152", "C13 conditions 1-2: zero differences counted, zeros disclosed, E50 substitute level labelled");
    bool secondaries = true;
    for (const char* k : {"significant_share", "median_effect", "effect_range", "most_influential_dimension",
                          "label_changes", "classes"})
        secondaries = secondaries && res.has(R + "secondary/E02/" + k);
    r.check(secondaries, "E39-169", "FR-005 secondaries reported: " + r7e::join(res.keys(R + "secondary/E02")));
    // FR-006: the result-time p refusals (`mg_evidence freeze result-p`, freeze.result_p_problems in C++) find nothing.
    const fs::path resFile = e.args().work / "planted-result.json";
    if (const auto* rv = res.at("/result/result")) mgh::writeBytes(resFile, r7e::dump(*rv));
    const Envelope p = e.evidence({"freeze", "result-p", resFile.string(), "--entry", "E39", "--registry",
                                   (e.args().src / "scripts" / "experiments" / "multiplicity_registry.json").string()});
    r.check(p.exit == 0 && p.str("/result/outcome") == "ok" && !res.has(R + "primary/p_raw") && res.isNull(R + "family") &&
                res.count(R + "moves") == 0 && res.at(R + "moves") && res.at(R + "moves")->kind == mgh::JsonValue::Kind::Array,
            "E39-174", "FR-006 no p-value, no adjusted value, family null, moves []: " + p.brief());
    r.check(tree(x.root / kResults) == x.before && !x.before.empty(), "E39-176",
            "SC-003 source results, manifests and raw tables unchanged");
    const auto beside = res.file("frozen-beside.json");
    std::string holm, praw, est;
    if (beside && beside->find("rows"))
        for (const auto& row : beside->find("rows")->items)
            if (r7e::text(row.find("entry")) == "E02") {
                holm = r7e::text(row.find("holm_adjusted_p"));
                praw = r7e::text(row.find("frozen_p_raw"));
                est = r7e::text(row.find("frozen_estimate"));
            }
    r.check(holm == "0.03", "E39-179", "the Holm-adjusted p is shown beside the label, read-only (frozen-beside.json): " + holm);
    r.check(praw == "0.01" && est == "2.0", "E39-182",
            "C13 condition 1: the frozen estimate and raw p come from the source's result.json: " + praw + " " + est);
    std::error_code ec;
    r.check(fs::is_regular_file(x.run / "curves" / "E02.json", ec) && fs::is_regular_file(x.run / "curves" / "E02.svg", ec),
            "E39-184", "curves/ENN.json and .svg written");
    // C13 (old: run_experiment.Run.raw_tables listed): the planted manifest lists raw.json with the file's sha256.
    const auto man = r7e::parse(mgh::readBytes(x.root / kResults / "E-02" / "manifest.json"));
    const auto* listed = r7e::pointer(man, "/raw_tables/raw.json");
    r.check(listed && listed->text == mgh::sha256File(x.root / kResults / "E-02" / "raw.json"), "E39-228a",
            "C13 manifest raw_tables lists raw.json with its sha256 (as the runner writes it)");
    // Test-mode overrides are recorded in result.json (spec US3 scenario 5).
    r.equal(res.integer(R + "overrides/RESAMPLES"), 99LL, "E39-OV1");
    std::error_code ec2;
    r.check(!fs::exists(x.run / "recorded", ec2), "E39-O10", "O10: E39 makes no studio call (no recorded call log)");
}

void casesBlock(mgh::Report& r, const r7e::Entry& e) {
    const std::string R = "/result/result/";
    Run x = analyze(e, "swap");
    r.check(x.env.str(R + "outcome") == "not_estimable" && startsWith(x.env.str(R + "reason"), "void: control mislabelled"),
            "E39-187", "FR-007 a mislabelled control voids the run: " + x.env.str(R + "reason"));
    x = analyze(e, "empty");
    r.check(x.env.str(R + "outcome") == "not_estimable" && contains(x.env.str(R + "reason"), "no primary could be analysed") &&
                x.env.count(R + "coverage") > 0,
            "E39-193", "FR-010 nothing analysable -> not_estimable: " + x.env.str(R + "reason"));
    x = analyze(e, "c29-median");  // chore C29 item 3: seeds (0,0,3),(0,3,0),(2,0,0) give 3 zero pairs under the median
    r.equal(x.env.integer(R + "secondary/E50/zero_differences"), 3LL, "E39-167");
    // Chore C35: E32 declares its raw table not representable (the reason is E32's RAW_TABLE_NOT_REPRESENTABLE).
    const Envelope d32 = e.evidence({"entry", "describe", "--entry", "E32"});
    const std::string why = d32.str("/result/constants/RAW_TABLE_NOT_REPRESENTABLE/value");
    x = analyze(e, "c35-declared");
    const auto man = r7e::parse(mgh::readBytes(x.root / kResults / "E-32" / "manifest.json"));
    r.check(why.size() > 20 && r7e::text(r7e::pointer(man, "/raw_tables/not_representable")) == why &&
                man.find("raw_tables") && man.find("raw_tables")->members.size() == 1,
            "E39-205", "C35 E32 manifest raw_tables declares the reason: " + why.substr(0, 60));
    auto nr = notRun(x.env);
    auto cov = notCovered(x.env);
    r.check(nr["E32"] == "not representable: " + why + " (" + m2Note + ")" && cov.count("E32") && cov.at("E32") == "mixed",
            "E39-214", "C35 E39 lists E32 with the declared reason, mixed: " + nr["E32"].substr(0, 80));
    x = analyze(e, "c35-undeclared");
    nr = notRun(x.env);
    cov = notCovered(x.env);
    r.check(nr["E32"] == "no raw table" && !cov.count("E32"), "E39-217",
            "C35 a planted E32 manifest without the reason is not_run (no raw table): " + nr["E32"]);
    const auto* rawTables = man.find("raw_tables");
    r.check(rawTables && !rawTables->find("raw.json"), "E39-228b",
            "C13 manifest raw_tables: a declared reason and no listing");
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 5: a control without a frozen estimate raises TypeError in the old analysis; the new one names the type.
    Run x = analyze(e, "raise");
    r.check(x.env.exit == 1 && x.env.errorCode() == "entry.analysis_error" && startsWith(x.env.errorMessage(), "TypeError"),
            "E39-R01", "a control without frozen_estimate is exit 1 entry.analysis_error TypeError: " + x.env.brief());
    x = analyze(e, "planted", "registered");
    r.check(x.env.exit == 7 && x.env.errorCode() == "entry.refused.overrides_registered", "E39-R02",
            "test overrides are refused in registered mode: " + x.env.brief());
    x = analyze(e, "planted", "dry", "{\"LEVELS\":{}}");
    r.check(x.env.exit == 5 && x.env.errorCode() == "entry.validation.override_fixed", "E39-R03",
            "a fixed constant is not overridable: " + x.env.brief());
    const Envelope nroot = e.evidence({"entry", "analyze", "--entry", "E39", "--run", x.run.string(), "--mode", "dry"});
    r.check(nroot.exit == 2 && nroot.errorCode() == "entry.usage.root_required", "E39-R04",
            "--root is required for E39: " + nroot.brief());
}

void sourceBlock(mgh::Report& r, const r7e::Args& a) {
    // Old: no network or process module imported by the analysis; new: the step list imports none either (the analysis
    // itself is tools/evidence/entries/e39.cpp, under the T1 allow-list of governance.r7_test_oracle_allowlist).
    const std::string text = mgh::readBytes(a.src / "scripts" / "experiments" / "e39" / "analysis.py");
    std::vector<std::string> found;
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        if (contains(text, std::string("import ") + m) || contains(text, std::string("from ") + m + " ")) found.push_back(m);
    r.check(!text.empty() && found.empty(), "E39-238", "FR-009 no network or process module imported: " + r7e::join(found));
}

void runnerBlock(mgh::Report& r, const r7e::Args& a) {
    // The registered entry through the repository's runner on a planted root: dry run, no studio binary (--dev-bin is the
    // mg_evidence folder), never of record. No claim-reason family is planted: the controls run, the outcome is
    // not_estimable. The frozen 1,999 resamples are kept.
    if (!r.check(!a.devBin.empty() && !a.python.empty(), "E39-DARGS", "--dev-bin and --python are required")) return;
    const auto d = r7e::dryRun(a, "E39", {"tests/r6/e39/controls/", "scripts/experiments/validated_methods.json"}, {},
                               std::nullopt, 1500.0);
    const auto* res = d.result ? &*d.result : nullptr;
    const auto at = [&](const std::string& p) { return res ? r7e::text(r7e::pointer(*res, p)) : std::string(); };
    r.check(d.exit == 0 && res && at("/outcome") == "not_estimable" && contains(at("/reason"), "no primary could be analysed") &&
                at("/controls/robust/label") == "robust" && at("/controls/fragile/label") == "fragile",
            "E39-248", "runner dry run: controls labelled, no primary: " + at("/reason") + " " + d.brief());
    std::error_code ec;
    const std::string dev = fs::is_regular_file(d.outDir / "deviations.md", ec) ? mgh::readBytes(d.outDir / "deviations.md")
                                                                                : std::string();
    bool all = true;
    for (int k = 1; k <= 5; ++k) all = all && contains(dev, "E39 D" + std::to_string(k));
    r.check(all, "E39-254", "deviations D1-D5 written to deviations.md");
    r.check(fs::is_regular_file(d.outDir / "curves" / "control-fragile.svg", ec) && d.callArgs().empty(), "E39-255",
            "control curves written; no studio call");
    // C13 (old: run_experiment.Run.raw_tables with no table and no reason): the manifest has no raw_tables key.
    bool noKey = false;
    if (fs::is_regular_file(d.outDir / "manifest.json", ec)) noKey = !r7e::parse(mgh::readBytes(d.outDir / "manifest.json")).find("raw_tables");
    r.check(noKey, "E39-228c", "C13 manifest raw_tables: no table and no reason -> no key");
    std::printf("dry run (not of record): outcome %s: %s\n", at("/outcome").c_str(), at("/reason").c_str());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e39, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e39");
    mgh::Report r("r6_e39");
    if (!r.check(a.error.empty(), "E39-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E39");
    e.verifyFixtures(r, "E39-F");
    rootRows(r, a, "E39-F.root");
    settingsBlock(r, e);
    plantedBlock(r, e);
    casesBlock(r, e);
    conditionBlocks(r, e);
    sourceBlock(r, a);
    runnerBlock(r, a);
    // Block 8 (MG-979 T029): the experiment registration is unchanged: `mg_evidence freeze check` verifies the sha256
    // pins of scripts/experiments/frozen.json on the repository (no write; a changed pinned file fails).
    {
        const auto fz = e.evidence({"freeze", "check", "--root", a.src.string()});
        r.check(fz.exit == 0, "E39-FRZ", "freeze check: " + fz.brief());
    }
    return r.finish();
}
