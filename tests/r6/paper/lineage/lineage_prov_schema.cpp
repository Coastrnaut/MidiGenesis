// MG-973 (Round 7 HB): governance.r6_lineage_prov_schema, converted from
// tests/r6/paper/lineage/test_lineage_prov_schema.py (MG-796): every record `lineage write` produces passes the
// independent PROV-JSON structure validator (lineage_common.h); a planted relation to an undefined entity and a planted
// unknown section are rejected by the validator and reported by `lineage check` as `structure` defects naming the
// table. `mg_evidence lineage|bundle` run as subprocesses. Assertion ids:
// specs/973-mg-973-convert-paper-claims-lineage/evidence/map-test_lineage_prov_schema.md.
#include "lineage_common.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <functional>

namespace {
namespace fs = std::filesystem;
using mgh::JsonValue;
}  // namespace

MG_TEST_MAIN_ARGS(r6_lineage_prov_schema, int argc, char** argv) {
    mgh::Report rep("r6_lineage_prov_schema");
    const hb::Bins bins = hb::parseBins(argc, argv);
    mgtest::ScopedTempDir dir("mg796s-");
    const fs::path tmp = dir.path();
    std::string err = !bins.error.empty() ? bins.error : !dir.ok() ? std::string("no scratch folder") : std::string();
    if (err.empty()) err = lin::makeRun(bins, tmp);
    if (!rep.check(err.empty(), "LPS-000", "usage, scratch folder or bundled fixture run: " + err)) return rep.finish();
    const fs::path d = tmp / "run";
    const auto r = lin::run(bins, {"lineage", "write", (d / "bundle.zip").string(), "--tables", lin::tablesList(bins).string()});
    rep.check(r.code() == 0, "LPS-001", "write: " + r.brief());
    const auto recs = lin::records(d / "lineage");
    rep.check(recs.size() == 3, "LPS-002", std::to_string(recs.size()) + " records");
    for (const auto& [name, doc] : recs) {
        std::string bad;
        for (const auto& b : lin::validateProv(doc)) bad += name + ": " + b + "; ";
        rep.check(bad.empty(), "LPS-003", bad);
        const auto* prefix = doc.find("prefix");
        rep.check(prefix && hb::text(prefix->find("prov")) == "http://www.w3.org/ns/prov#", "LPS-004", name + ": prov prefix missing");
    }
    const std::vector<std::pair<std::string, std::function<void(JsonValue&)>>> plants = {
        {"T1.prov.json",
         [](JsonValue& doc) {
             doc.members["used"].members["_:planted"] =
                 mgh::parseJson(R"({"prov:activity": "r6:render/T1", "prov:entity": "r6:result/E-99"})");
         }},
        {"T2.prov.json", [](JsonValue& doc) { doc.members["wasPlanted"] = hb::jobject(); }}};
    for (const auto& [name, plant] : plants) {
        const fs::path p = d / "lineage" / name;
        JsonValue doc = lin::readJson(p);
        plant(doc);
        rep.check(!lin::validateProv(doc).empty(), "LPS-005", name + ": the test validator accepts the planted defect");
        lin::writeJson(p, doc);
    }
    const auto c = lin::run(bins, {"lineage", "check", (d / "bundle.zip").string()});
    std::map<std::string, std::string> got;
    if (const auto* b = c.doc.find("broken"))
        for (const auto& x : b->items) got[hb::text(x.find("id"))] = hb::text(x.find("reason"));
    bool structure = got.size() == 2 && got.count("T1") && got.count("T2");
    for (const auto& kv : got) structure = structure && kv.second.rfind("structure", 0) == 0;
    rep.check(c.code() == 0 && c.str("outcome") == "lineage_broken" && structure, "LPS-006",
              "check of planted defects: " + c.brief());
    return rep.finish();
}
