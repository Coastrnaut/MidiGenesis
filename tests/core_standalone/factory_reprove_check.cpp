// MG-3680 Qt-free check: the re-proof comparison rule (numbers within 1e-12 of their size, everything else exact,
// catalogue inputs by hash), the plan refusals (schema, ids, kinds, required fields, holdout-free paths, unknown
// attempts), item failures that quarantine one item without stopping the run (missing song folder, missing step files),
// the write-once report folder and the counts. Song and step re-runs on the funk-002 dev fixture are in
// tests/cli/factory_reprove.cmake. Planted data only.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/orchestration/factory_provenance.h"
#include "midigenesis/orchestration/factory_reprove.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

using namespace mg;
namespace fp = mg::orch::factory;
namespace fs = std::filesystem;

Json parse(const std::string& text) { return Json::parse(text).value(); }

void write(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

Json build() { return parse(R"({"id":"0.0.0-test@0000000","program_sha256":"unknown"})"); }

}  // namespace

MG_TEST_MAIN(factory_reprove_check) {
    // --- MG-3676 amendment 001: rule versions are separate, named by rule 128-142's (and chain_revoked's) code hash
    {
        auto verdictWith = [](const std::string& main, const std::string& chain) {
            return parse(R"({"rule_hashes":{"rules":[{"id":"128-142","code_sha256":")" + main +
                         R"("},{"id":"chain_revoked","code_sha256":")" + chain + R"("}]}})");
        };
        const std::string v3676 = "6e6dd77c264273f8e206ed13fb0420410d150626808c32e0553ebff0b8e85653",
                          c3676 = "638b614750ffa35d8f7bb70311e14b4b54671995e93610fb3b740608453f0fe6",
                          v3678 = "47f9e17ca0574006e2f98a02639c2abd5059c150b80143d6585d3e135c7f3269",
                          c3678 = "c06bf6c92f8f96b33273bbbc1beb0ccf1a5531c4c0a174273bce8f5af7619cc3",
                          vPre = "851e406cad382b7b13d5083e9a57fe3a31fe60dc9c4d533d6b43288da71e833e";
        check(std::size(fp::kRuleVersions) == 4, "four 128-142 versions are known");
        check(fp::ruleVersionOf(verdictWith("ddf3b79d40f18f7f12f1dc5ebbcf624508adbfa8a82bddae35e5c4dbcf9b7e6c",
                                            "8ab51a768e3c70bf9ce8434eb7368ddd6811223fd10ea3c4ae709be1c0336b14")) == "MG-3628",
              "the MG-3628 pair names version MG-3628 (amendment 006)");
        check(fp::ruleVersionOf(verdictWith(v3676, c3676)) == "MG-3676", "the MG-3676 pair names version MG-3676");
        check(fp::ruleVersionOf(verdictWith(v3678, c3678)) == "MG-3678", "the MG-3678 pair names version MG-3678");
        check(fp::ruleVersionOf(verdictWith(vPre, std::string(64, 'a'))) == "pre-MG-3678", "pre-MG-3678 by 128-142 alone");
        check(fp::ruleVersionOf(verdictWith(v3676, c3678)) == "unknown", "a mixed pair is no version (never an equivalent)");
        check(fp::ruleVersionOf(verdictWith(std::string(64, 'b'), c3676)) == "unknown", "an unlisted 128-142 hash is unknown");
        check(fp::ruleVersionOf(parse(R"({"rule_hashes":{"constants_sha256":"x"}})")) == "none", "no rule list is none");
        check(fp::compareRecords(verdictWith(v3678, c3678), verdictWith(v3676, c3676)).decisionDiffers(),
              "a re-proof under another version still differs");
    }
    // --- the comparison rule
    {
        const Json a = parse(R"({"state":"held","judge":{"value":0.5,"n":3},"reasons":[{"code":"x"}]})");
        check(fp::compareRecords(a, a).differences.empty(), "a record equals itself");
        Json b = parse(R"({"state":"held","judge":{"value":0.500000000000001,"n":3},"reasons":[{"code":"x"}]})");
        {
            const auto d = fp::compareRecords(a, b);
            check(d.differences.empty() && d.drift.size() == 1 && d.drift[0].path == "/judge/value",
                  "1e-15 drift is a match and is disclosed as drift");
            check(fp::compareRecords(a, a).drift.empty(), "no drift between equal records");
        }
        b = parse(R"({"state":"held","judge":{"value":0.500001,"n":3},"reasons":[{"code":"x"}]})");
        auto c = fp::compareRecords(a, b);
        check(c.scoreDiffers() && !c.decisionDiffers() && c.differences.size() == 1 && c.differences[0].path == "/judge/value",
              "1e-6 drift is a score difference at /judge/value");
        b = parse(R"({"state":"ready","judge":{"value":0.5,"n":3},"reasons":[{"code":"x"}]})");
        c = fp::compareRecords(a, b);
        check(c.decisionDiffers() && !c.scoreDiffers() && c.differences[0].path == "/state", "a changed state is a decision difference");
        b = parse(R"({"state":"held","judge":{"value":0.5,"n":3},"reasons":[{"code":"y"}]})");
        check(fp::compareRecords(a, b).differences.at(0).path == "/reasons/0/code", "a changed reason code is named by its path");
        b = parse(R"({"state":"held","judge":{"value":0.5},"reasons":[{"code":"x"}],"new":1})");
        c = fp::compareRecords(a, b);
        bool missing = false, extra = false;
        for (const auto& d : c.differences) {
            missing |= d.kind == "missing" && d.path == "/judge/n";
            extra |= d.kind == "extra" && d.path == "/new";
        }
        check(missing && extra && c.decisionDiffers(), "a missing and an extra key are decision differences");
        b = parse(R"({"state":"held","judge":{"value":0.5,"n":3},"reasons":[]})");
        check(fp::compareRecords(a, b).differences.at(0).path == "/reasons#length", "a list length change is a decision difference");
        b = parse(R"({"state":"held","judge":{"value":"0.5","n":3},"reasons":[{"code":"x"}]})");
        check(fp::compareRecords(a, b).decisionDiffers(), "a number turned text is a decision difference");
        check(fp::compareRecords(parse(R"({"n":3})"), parse(R"({"n":3.0})")).differences.empty(), "integer 3 equals 3.0");
        check(fp::compareRecords(parse(R"({"n":1e12})"), parse(R"({"n":1000000000000.0001})")).differences.empty(),
              "large values compare relative to their size");
        // Catalogue inputs compare by hash, whatever the path text.
        const Json ia = parse(R"({"inputs":{"reply":"r","catalogue:C:/x/cat.json":"h1","catalogue:other":"h2"}})");
        const Json ib = parse(R"({"inputs":{"reply":"r","catalogue:./cat.json":"h1","catalogue:o2":"h2"}})");
        check(fp::compareRecords(ia, ib).differences.empty(), "catalogue keys compare by their hashes");
        const Json ic = parse(R"({"inputs":{"reply":"r","catalogue:./cat.json":"h1"}})");
        c = fp::compareRecords(ia, ic);
        check(c.differences.size() == 1 && c.differences[0].path == "/inputs/catalogue:*", "a missing catalogue hash differs");
    }

    const fs::path root = fs::temp_directory_path() /
                          ("mg_reprove_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    auto run = [&](const std::string& planText, const std::string& outName) {
        write(root / "plan.json", planText);
        fp::ReproveOptions o;
        o.plan = (root / "plan.json").string();
        o.out = (root / outName).string();
        o.reprovedBy = build();
        return fp::reprove(o);
    };
    auto usage = [&](const std::string& planText, const std::string& what) {
        auto r = run(planText, "out-usage");
        check(!r.ok() && r.error().code == "factory.usage", what);
        check(!fs::exists(root / "out-usage"), what + ": nothing written");
    };

    // --- plan refusals
    usage(R"({"schema":"other","items":[{"id":"a","kind":"song","dir":"s"}]})", "wrong schema");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[]})", "empty items");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"song","dir":"s"},{"id":"a","kind":"song","dir":"t"}]})",
          "duplicate ids");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"tune","dir":"s"}]})", "unknown kind");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"song"}]})", "song without dir");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"step","dialect":"funk","chart":"c","midi":"m","binding":"b"}]})",
          "step without made_build");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"step","dialect":"jazz","chart":"c","midi":"m","binding":"b","made_build":{"id":"x"}}]})",
          "unknown dialect");
    fs::create_directories(root / "songs" / "s1" / "attempt-1");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"song","dir":"songs/s1","attempt":2}]})", "unknown attempt");

    // --- item failures quarantine the item; the run goes on
    {
        auto r = run(R"({"schema":"mg.factory.reprove.plan/1","items":[
            {"id":"gone","kind":"song","dir":"songs/none"},
            {"id":"empty","kind":"song","dir":"songs/s1","scored_build":{"id":"other@1","program_sha256":"x"}},
            {"id":"t","kind":"step","dialect":"funk","chart":"t/final.mgchart","midi":"t/final.mid","binding":"t/binding.json",
             "made_build":{"id":"0.0.0-test@0000000","program_sha256":"unknown"},"purpose":"dev"}]})",
                     "out1");
        check(r.ok(), "a plan with failing items still writes a report");
        if (r.ok()) {
            const Json& rep = r.value().report;
            check(rep["schema"].asString() == "mg.factory.reprove/1" && rep["purpose_changed"].asBool(true) == false, "report schema");
            check(r.value().quarantined == 3 && r.value().reproved == 0, "three quarantined results");
            check(rep["results"].asArray().at(0)["codes"].asArray().at(0)["code"].asString() == "reprove.input_mismatch", "missing folder");
            check(rep["results"].asArray().at(2)["codes"].asArray().at(0)["code"].asString() == "reprove.input_mismatch" &&
                      rep["results"].asArray().at(2)["purpose"].asString() == "dev",
                  "missing step files, purpose kept");
            check(rep["build_splits"].size() == 1 && rep["build_splits"].asArray().at(0)["item"].asString() == "empty",
                  "a song scored on another build is listed as a split");
            check(rep["results"].asArray().at(1)["builds"]["reproved"]["id"].asString() == "0.0.0-test@0000000",
                  "the re-proving build is recorded");
            check(fs::exists(root / "out1" / "reprove.json") && !fs::exists(root / "out1" / "reprove.json.tmp"), "report in place");
        }
        // The same folder again is refused; so is a folder inside a song folder.
        auto again = run(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"gone","kind":"song","dir":"songs/none"}]})", "out1");
        check(!again.ok() && again.error().code == "factory.usage", "an existing report folder is refused");
        auto inside = run(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"s","kind":"song","dir":"songs/s1"}]})", "songs/s1/report");
        check(!inside.ok() && inside.error().code == "factory.usage" && !fs::exists(root / "songs" / "s1" / "report"),
              "a report folder inside a song folder is refused");
    }

    // --- MG-3686: the provenance part of a re-proved attempt (planted records)
    {
        namespace pv = mg::orch::provenance;
        const fs::path pd = root / "prov";
        fs::create_directories(pd / "old");
        const std::string chart = std::string(64, '1'), midi = std::string(64, '2'), parentChart = std::string(64, '3');
        auto recordFor = [](const std::string& c, const std::string& m) {
            return pv::sealed(Json(JsonObject{{"schema", Json(pv::kForwardSchema)}, {"cohort", Json("factory")},
                                              {"credited", Json(JsonObject{{"chart_sha256", Json(c)}, {"midi_sha256", Json(m)}})}}));
        };
        auto codesOf = [](const Json& r) {
            std::string out;
            for (const auto& c : r["codes"].asArray()) out += (out.empty() ? "" : ",") + c["code"].asString();
            return out;
        };
        Json r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "old"), chart, midi, "", "", r);
        check(r["provenance"].asString() == "absent" && codesOf(r).empty(), "an attempt without a record is absent, not quarantined");
        write(pd / "a" / "provenance.json", recordFor(chart, midi).dump(1));
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, midi, "", "", r);
        check(r["provenance"].asString() == "ok" && codesOf(r).empty(), "a record that credits the re-run is ok");
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, std::string(64, '9'), "", "", r);
        check(r["provenance"].asString() == "provenance_mismatch" && codesOf(r) == "reprove.provenance_mismatch",
              "a record that disagrees with the re-run is quarantined");
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, midi, parentChart, "", r);
        check(r["parent_provenance"].asString() == "refused" && codesOf(r) == "reprove.parent_provenance",
              "a parent chart without parent_provenance is quarantined");
        write(pd / "parent.json", recordFor(parentChart, midi).dump(1));
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, midi, parentChart, pathToUtf8(pd / "parent.json"), r);
        check(r["parent_provenance"].asString() == "ok" && codesOf(r).empty(), "a parent record that credits the parent chart is ok");
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, midi, std::string(64, '4'), pathToUtf8(pd / "parent.json"), r);
        check(codesOf(r) == "reprove.parent_provenance", "a parent record for another chart is quarantined");
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_reprove_check: OK\n");
    return failures == 0 ? 0 : 1;
}
