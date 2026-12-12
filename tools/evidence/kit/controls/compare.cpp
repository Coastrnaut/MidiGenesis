// MG-1103 `kit controls compare --controls DIR --expect DIR --product DIR --oracle DIR --out FILE`
// (mg.kit.control_compare/1). Computes nothing: for every ok row of DIR/controls.json it reads research's expectation
// entry (DIR/<brief id>.json, mg.kit.control_expect/1, same control and k), the product's `kit check` result
// (<product>/<case id>.check.json, mg.kit.check/1) and the oracle's result (<oracle>/<case id>.result.json,
// mg.oracle.lock.result/1), and compares each field the expectation states:
//   P_num, P_den, D_lock, E   the same field on both sides
//   checks_failed             product: scope_checks with pass false; oracle: entries of `checks` equal to "fail"
//   paired_brief              the manifest's derangement partner (N2), against the expectation's
// Verdicts: match | product_differs | oracle_differs | both_differ. P1 rows whose product D_lock is not 0 are listed in
// p1_defects with the brief and notes, never adjusted (US3). An expectation file whose LF-folded sha256 differs from the
// one the generator recorded is refused (exit 7 evidence.kit.expectation_changed, research R3); a missing product or
// oracle file is exit 3. Exit 5 evidence.kit.controls_mismatch on any non-match, after the output is written, naming
// the control, brief, field, expected and observed values of the first one.
#include "controls.h"

#include "canonjson.h"

#include <map>

namespace mgevidence::kit::ctl {

namespace {

mg::Json readJsonFile(const fs::path& p, const std::string& what) {
    const auto bytes = readBytes(p);
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the " + what + " " + pathToUtf8(p));
    auto parsed = mg::Json::parse(*bytes);
    if (!parsed.ok()) fail5("json_invalid", "the " + what + " " + pathToUtf8(p) + " is not JSON: " + parsed.error().message);
    return parsed.value();
}

mg::Json fieldOf(const mg::Json& doc, const std::string& field, bool oracle) {
    if (field != "checks_failed") return doc.contains(field) ? doc[field] : mg::Json();
    std::int64_t n = 0;
    if (oracle) {
        if (!doc["checks"].isObject()) return mg::Json();
        for (const auto& [k, v] : doc["checks"].asObject())
            if (v.asString() == "fail") ++n;
    } else {
        if (!doc["scope_checks"].isArray()) return mg::Json();
        for (const auto& c : doc["scope_checks"].asArray())
            if (c["pass"].isBool() && !c["pass"].asBool()) ++n;
    }
    return mg::Json(n);
}

}  // namespace

void runCompare(const Args& a, mg::Json& result) {
    for (const auto& [k, v] : a.values)
        if (k != "controls" && k != "expect" && k != "product" && k != "oracle" && k != "out")
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--" + k + " is not an option of kit controls compare");
    const fs::path controls = pathFromUtf8(need(a, "controls")), expect = pathFromUtf8(need(a, "expect")),
                   product = pathFromUtf8(need(a, "product")), oracle = pathFromUtf8(need(a, "oracle"));
    const std::string out = need(a, "out");
    const mg::Json manifest = readJsonFile(controls / "controls.json", "control manifest");
    if (manifest["schema"].asString() != kManifestSchema) fail5("json_invalid", "controls.json is not " + std::string(kManifestSchema));

    std::map<std::string, mg::Json> expectDocs;  // brief id -> expectation document (sha256 checked)
    auto expectationFor = [&](const mg::Json& row) -> const mg::Json& {
        const std::string brief = row["brief_id"].asString();
        auto it = expectDocs.find(brief);
        if (it == expectDocs.end()) {
            const fs::path p = expect / (brief + ".json");
            const auto bytes = readBytes(p);
            if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the expectation file " + pathToUtf8(p));
            const std::string now = lfSha256(*bytes);
            if (now != row["expectation_sha256"].asString())
                refuse7("expectation_changed", "the expectation file " + brief + ".json changed after the generator's run (sha256 " + now +
                                                   ", recorded " + row["expectation_sha256"].asString() + ")");
            auto parsed = mg::Json::parse(*bytes);
            if (!parsed.ok()) fail5("json_invalid", "the expectation file " + pathToUtf8(p) + " is not JSON");
            it = expectDocs.emplace(brief, parsed.value()).first;
        }
        return it->second;
    };

    mg::Json rowsOut = mg::Json::array(), defects = mg::Json::array(), notRun = mg::Json::array();
    std::int64_t compared = 0, mismatches = 0;
    std::string first;
    for (const auto& row : manifest["rows"].asArray()) {
        if (row["status"].asString() != "ok") {
            mg::Json n = mg::Json::object();
            n["brief_id"] = row["brief_id"];
            n["control"] = row["control"];
            if (row.contains("k")) n["k"] = row["k"];
            n["reason"] = row["reason"];
            notRun.push(n);
            continue;
        }
        const std::string brief = row["brief_id"].asString(), control = row["control"].asString(), id = row["case_id"].asString();
        const std::int64_t k = row.contains("k") ? row["k"].asInt() : 0;
        const mg::Json& ex = expectationFor(row);
        mg::Json entry;
        for (const auto& c : ex["controls"].asArray())
            if (c["control"].asString() == control && (c.contains("k") ? c["k"].asInt() : 0) == k) entry = c;
        if (entry.isNull()) fail5("json_invalid", "the expectation file " + brief + ".json has no entry for " + id);
        const mg::Json p = readJsonFile(product / (id + ".check.json"), "product result");
        const mg::Json o = readJsonFile(oracle / (id + ".result.json"), "oracle result");
        for (const std::string field : {"P_num", "P_den", "D_lock", "E", "checks_failed", "paired_brief"}) {
            if (!entry.contains(field)) continue;
            const mg::Json& want = entry[field];
            const mg::Json pv = field == "paired_brief" ? row["paired_brief"] : fieldOf(p, field, false);
            const mg::Json ov = field == "paired_brief" ? row["paired_brief"] : fieldOf(o, field, true);
            const bool pOk = pv == want, oOk = ov == want;
            mg::Json r = mg::Json::object();
            r["brief_id"] = brief;
            r["control"] = control;
            if (k > 0) r["k"] = k;
            r["field"] = field;
            r["expected"] = want;
            r["product"] = pv;
            r["oracle"] = ov;
            r["verdict"] = pOk && oOk ? "match" : !pOk && !oOk ? "both_differ" : !pOk ? "product_differs" : "oracle_differs";
            ++compared;
            if (!(pOk && oOk)) {
                ++mismatches;
                if (first.empty())
                    first = "control " + control + (k > 0 ? " k=" + std::to_string(k) : "") + ", brief " + brief + ", field " + field +
                            ": expected " + dumps(want, Form::Compact) + ", product " + dumps(pv, Form::Compact) + ", oracle " +
                            dumps(ov, Form::Compact);
            }
            rowsOut.push(r);
        }
        if (control == "P1" && p.contains("D_lock") && p["D_lock"].asInt() != 0) {
            mg::Json d = mg::Json::object();
            d["brief_id"] = brief;
            d["case_id"] = id;
            d["D_lock"] = p["D_lock"];
            d["output_path"] = row["output_path"];
            defects.push(d);
        }
    }
    mg::Json r = mg::Json::object();
    r["schema"] = kCompareSchema;
    r["rows"] = rowsOut;
    r["p1_defects"] = defects;
    r["not_run"] = notRun;
    r["fields_compared"] = compared;
    r["mismatches"] = mismatches;
    r["pass"] = mismatches == 0;
    r["tool_version"] = toolVersion();
    if (!writeBytes(pathFromUtf8(out), dumps(r, Form::PrettyUnicode) + "\n"))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + out);
    if (mismatches > 0) fail5("controls_mismatch", std::to_string(mismatches) + " field(s) differ from the expectation; first: " + first);
    for (const auto& [k, v] : r.asObject()) result[k] = v;
}

}  // namespace mgevidence::kit::ctl
