// research.r6_e42 (MG-799, R6-144; MG-978 Round 7 HD): the E42 brief-paraphrase robustness check, fixture-fed.
// Converted from tests/r6/e42/test_e42.py (assertion map specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/
// evidence/test_e42.assertion-map.md). Each planted case of the old simulated studio (a target-honouring parser with
// planted defects, written as class P plan files) is a recorded run folder built from tests/r6/e42/recorded/ and
// analysed by `mg_evidence entry analyze --entry E42` as a subprocess; the class I check compares the rows of `entry
// step --entry E42 --step pair-fields` with the written pairs.json per record. No studio process runs. Expected values
// are hand-written constants. The bounded real-binary dry run is research.r6_e42_dry_run (test_e42_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

// SC-002: the paraphrases carrying the syn_tempo_unit template whose target tempo is not the probe's 120 bpm (from the
// frozen briefs tests/r6/metamorphic/briefs, written out).
const char* const kTempoFlips[] = {
    "main-01-p03", "main-01-p08", "main-02-p01", "main-02-p02", "main-02-p05", "main-02-p08", "main-02-p09",
    "main-03-p02", "main-03-p03", "main-03-p09", "main-05-p04", "main-06-p01", "main-06-p04", "main-06-p07",
    "main-06-p09", "main-07-p05", "main-07-p09", "main-07-p10", "main-08-p01", "main-10-p01", "main-10-p02",
    "main-11-p09", "main-11-p10", "main-12-p03", "main-12-p10", "main-13-p01", "main-13-p02", "main-13-p10",
    "main-14-p07", "main-14-p08", "main-14-p09", "main-14-p10", "main-15-p04", "main-15-p07", "main-16-p01",
    "main-18-p05", "main-18-p09", "main-19-p06", "main-19-p07", "main-20-p02", "main-20-p09", "main-21-p07",
    "main-21-p08", "main-21-p10", "main-22-p02", "main-22-p07", "main-23-p09", "main-24-p03", "main-24-p09"};
// The plan the old simulated parser wrote for the probe text (probe defaults), class P fixture.
const char* const kProbePlan = "MGL 1\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 8 BARS\n";
// Old sites with no new assertion: the simulated studio's own stub and call-shape lines (the fake studio is removed).
[[maybe_unused]] const char* const kRetired[] = {"E42-063", "E42-074"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

std::string stripCr(std::string s) {
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

std::vector<std::string> argvOf(const mgh::JsonValue& row) {
    std::vector<std::string> argv;
    for (const auto& x : row.find("argv")->items) argv.push_back(x.text);
    return argv;
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.str(c + "THRESHOLD/value") == "0.9" && d.integer(c + "RESAMPLES/value") == 10000 &&
                d.count(c + "BRIEFS/value") == 24 && d.count(c + "EXPLICIT/value") == 5,
            "E42-124", "E42 sizes: 24 briefs, five explicit fields, threshold 0.90: " + d.brief());
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e42/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("import ") + m) && !contains(steps, std::string("from ") + m);
    r.check(clean, "E42-191", "no network or process module imported by the step list");
}

void perfectBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("perfect");  // US1-1
    if (!r.check(res.exit == 0, "E42-B00", "perfect: analyze exit 0: " + res.brief())) return;
    const std::string p = "/result/result/primary/";
    r.check(res.str("/result/result/outcome") == "support" && res.num(p + "estimate") == 1.0 &&
                res.num(p + "lower_bound") == 1.0 && res.integer(p + "n_units") == 240 &&
                res.integer(p + "n_clusters") == 24,
            "E42-136", "US1-1 perfect parser -> support: " + res.brief());
    r.equal(r7e::join(res.keys("/result/written")), std::string("agreement.json,pairs.json"), "E42-139");
    r.check(!res.has(p + "p_raw") && res.str(p + "mde").rfind("not_applicable", 0) == 0, "E42-140", "check: no p");
    const auto ag = res.file("agreement.json");  // US2-1
    bool perField = ag && ag->find("fields") && ag->find("classes");
    std::vector<std::string> fields, classes;
    if (perField) {
        for (const auto& [k, v] : ag->find("fields")->members) fields.push_back(k);
        for (const auto& [k, v] : ag->find("classes")->members) {
            classes.push_back(k);
            const auto* iv = v.find("interval");
            perField = perField && iv && iv->kind == mgh::JsonValue::Kind::Array && !iv->items.empty();
        }
    }
    r.check(perField && r7e::join(fields) == "genre,key,length_bars,metre,section_count,section_names,tempo" &&
                r7e::join(classes) == "change_of_voice,filler_insertion,synonym_substitution",
            "E42-142", "US2-1 per field and per class with intervals: " + r7e::join(fields) + " / " + r7e::join(classes));
    // US2-3: the mock pipeline check labelled and kept apart; setup import, then consent record, then budget set.
    const auto pairs = res.file("pairs.json");
    bool mock = pairs && pairs->find("mock") && pairs->find("mock")->items.size() == 2;
    if (mock)
        for (const auto& m : pairs->find("mock")->items)
            mock = mock && r7e::text(m.find("label")) == "mock" && !m.find("is_model_result")->boolean &&
                   m.find("provider_is_mock")->boolean;
    const auto steps = res.file("steps.json");
    const auto* setup = steps ? r7e::pointer(*steps, "/mock") : nullptr;
    const long long consent = setup ? std::stoll("0" + r7e::text(setup->find("consent_call"))) : 0;
    const long long budget = setup ? std::stoll("0" + r7e::text(setup->find("budget_call"))) : 0;
    bool consentArgv = false, budgetArgv = false;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        const auto argv = argvOf(row);
        const long long call = std::stoll("0" + r7e::text(row.find("call")));
        if (call == consent) consentArgv = argv.size() > 3 && argv[2] == "consent" && argv[3] == "record";
        if (call == budget) budgetArgv = argv.size() > 3 && argv[2] == "budget" && argv[3] == "set";
    }
    r.check(mock && setup && r7e::text(setup->find("import_exit")) == "0" && consent > 0 && budget == consent + 1 &&
                consentArgv && budgetArgv,
            "E42-146", "US2-3 mock pipeline check labelled and kept apart, setup import/consent/budget in order");
    r.check(res.integer(p + "n_units") == 240, "E42-150", "mock rows never enter any rate");
    // Every plan call at seed 20261203 (the old simulated studio's call-shape assertion, on the recorded argv).
    int creates = 0;
    bool seeded = true;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        const auto argv = argvOf(row);
        if (argv.size() < 4 || argv[2] != "song" || argv[3] != "create") continue;
        ++creates;
        bool s = false;
        for (std::size_t i = 0; i + 1 < argv.size(); ++i) s = s || (argv[i] == "--seed" && argv[i + 1] == "20261203");
        seeded = seeded && s;
    }
    r.check(creates == 1 + 24 * 11 + 4 && seeded, "E42-079",
            "song create calls at seed 20261203: " + std::to_string(creates));
    // Class P: the probe's planted plan file is the old simulated parser's plan_text (probe defaults).
    r.equal(stripCr(mgh::readBytes(res.run / "cells" / "probe" / "plan.mgl")), std::string(kProbePlan), "E42-P01");
    // Class I: the pair rows of `entry step --step pair-fields` equal the written pairs.json rows, record by record.
    const Envelope pf = e.evidence({"entry", "step", "--entry", "E42", "--step", "pair-fields", "--run",
                                    res.run.string(), "--mode", "dry"});
    const auto* rows = pf.at("/result/result/pairs");
    const auto* written = pairs ? pairs->find("pairs") : nullptr;
    std::size_t same = 0, different = 0;
    if (rows && written && rows->items.size() == written->items.size())
        for (std::size_t i = 0; i < rows->items.size(); ++i)
            (mgh::canonical(rows->items[i]) == mgh::canonical(written->items[i]) ? same : different) += 1;
    r.check(pf.exit == 0 && same == 240 && different == 0, "E42-I01",
            "pair-fields rows identical to pairs.json per record: identical " + std::to_string(same) + ", different " +
                std::to_string(different));
    const auto run2 = e.build("perfect", "i-registered");
    const auto ovr = e.args().work / "i-registered-overrides.json";
    mgh::writeBytes(ovr, "{\"RESAMPLES\": 200}");
    const Envelope reg = e.evidence({"entry", "step", "--entry", "E42", "--step", "pair-fields", "--run", run2.string(),
                                     "--mode", "registered", "--test-overrides", ovr.string()});
    r.check(reg.exit == 7 && reg.errorCode().rfind("entry.refused", 0) == 0, "E42-I02",
            "a planted registered-mode pair-fields run with test overrides is refused: " + reg.brief());
    // Ruling (parked, lead decision 2026-12-08): the merged step accepts a registered-mode run on a planted folder when
    // no test overrides are given; the expected refusal is reported to the lead as a contract gap, never asserted away.
    const Envelope plain = e.evidence({"entry", "step", "--entry", "E42", "--step", "pair-fields", "--run", run2.string(),
                                       "--mode", "registered"});
    std::printf("E42-I03 parked: registered-mode pair-fields on a planted run without overrides: exit %d\n", plain.exit);
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("tempo-defect");  // US1-2, RESAMPLES 1000 through the case's test overrides
    r.check(res.str("/result/result/outcome") == "contrary" && res.num("/result/result/primary/fields/tempo") < 0.9 &&
                contains(res.str("/result/result/reason"), "tempo"),
            "E42-154", "US1-2 ignored tempo form -> contrary naming tempo: " + res.str("/result/result/reason"));
    std::set<std::string> flips, want(std::begin(kTempoFlips), std::end(kTempoFlips));
    const auto pairs = res.file("pairs.json");
    if (pairs)
        for (const auto& row : pairs->find("pairs")->items)
            if (const auto* v = r7e::pointer(row, "/fields/tempo/verdict"); v && v->text == "flip")
                flips.insert(r7e::text(row.find("id")));
    r.check(flips == want && want.size() == 49, "E42-158",
            "SC-002 tempo flips on exactly the affected pairs: " + std::to_string(flips.size()));
    const auto ag = res.file("agreement.json");  // US2-2
    const auto* sd = ag ? r7e::pointer(*ag, "/silent_defaults/tempo/rate") : nullptr;
    r.check(sd && sd->kind == mgh::JsonValue::Kind::Number && std::stod(sd->text) > 0, "E42-161",
            "US2-2 tempo fallen to the probe value counted as silent default");
    res = e.run("mild-defect");  // US1-3 at the frozen 10,000 resamples
    const double lo = res.num("/result/result/primary/interval/0"), hi = res.num("/result/result/primary/interval/1");
    bool fieldsOk = res.count("/result/result/primary/fields") > 0;
    for (const auto& k : res.keys("/result/result/primary/fields"))
        fieldsOk = fieldsOk && res.num("/result/result/primary/fields/" + k) >= 0.9;
    r.check(res.str("/result/result/outcome") == "null" && lo < 0.9 && 0.9 <= hi && fieldsOk, "E42-169",
            "US1-3 interval straddling 0.90 -> null: " + res.str("/result/result/outcome"));
    res = e.run("parse-failure-and-crash");  // edge cases
    const auto pairs2 = res.file("pairs.json");
    const mgh::JsonValue* pf = nullptr;
    if (pairs2)
        for (const auto& row : pairs2->find("pairs")->items)
            if (r7e::text(row.find("id")) == "main-03-p01") pf = &row;
    const auto ag2 = res.file("agreement.json");
    const auto* pfr = ag2 ? r7e::pointer(*ag2, "/parse_failures/rate") : nullptr;
    r.check(pf && r7e::text(pf->find("parse_failure")) == "paraphrase" && !pf->find("agree")->boolean && pfr &&
                std::stod(pfr->text) > 0,
            "E42-173", "a parse failure is scored as disagreement, never dropped");
    r.check(res.integer("/result/result/primary/n_units") == 230 && res.integer("/result/result/primary/n_clusters") == 23 &&
                res.count("/result/exclusions") == 1 && res.str("/result/exclusions/0/unit") == "offline/main-05-orig" &&
                res.str("/result/exclusions/0/reason") == "crash exit 3221225477" &&
                res.count("/result/result/secondary/excluded") == 10,
            "E42-176", "a crashed original excludes its 10 pairs: " + res.brief());
    res = e.run("changed-set");  // US1-4: main-07.json changed in the planted root
    r.check(res.str("/result/result/outcome") == "not_estimable" &&
                contains(res.str("/result/result/reason"), "main-07.json") && r7e::Entry::listing(res.run).empty(),
            "E42-185", "US1-4 changed set -> not_estimable before any call: " + res.str("/result/result/reason"));
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the probe reply's genre keys are required (call 1).
    e.missingKey(r, "perfect", 1, "{\"ok\": true, \"result\": {}}", "E42-K01");
    // Condition 5: a raising analysis ends as the old not_run did (exit 1 entry.analysis_error naming the type).
    const Envelope res = e.analyze(e.build("perfect", "raise"), {"--mode", "dry"},
                                   std::string("{\"RESAMPLES\":200,\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E42-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    const Envelope reg = e.analyze(e.build("perfect", "registered"), {"--mode", "registered"},
                                   std::string("{\"RESAMPLES\":200}"));
    r.check(reg.exit == 7, "E42-R02", "test overrides are refused in registered mode: " + reg.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e42, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e42");
    mgh::Report r("r6_e42");
    if (!r.check(a.error.empty(), "E42-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E42");
    e.verifyFixtures(r, "E42-F");
    settingsBlock(r, e);
    perfectBlock(r, e);
    plantedBlock(r, e);
    e.o10(r, "perfect", "E42-O10");
    conditionBlocks(r, e);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E42-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E42-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
