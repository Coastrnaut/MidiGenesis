// MG-1045 `kit compare --product FILE --oracle FILE --out FILE` (mg.kit.compare/1): the product-side check values
// against an oracle's JSON of the same canonical fields, case by case and field by field. It computes nothing: every
// canonical field the oracle states for a case is compared with the product's (a field the product lacks is a mismatch
// with product null); a case on one side only is listed `missing_in_oracle` or `missing_in_product`, never skipped.
// Each side is a list of cases, an object with `cases`, or one case object; every case names its `case_id`.
// Exit 5 evidence.kit.compare on any difference (the output file is written first).
#include "verify.h"

#include "canonjson.h"

#include <map>
#include <set>

namespace mgevidence::kit::ver {

namespace {

const std::vector<std::string> kCanonical = {"L_size", "O_size", "P_num",  "P_den", "D_lock",     "R_scope",       "N_scope",
                                             "N_base", "E",      "E_max",  "acceptable", "round_trip_ok", "scope_checks"};

std::map<std::string, mg::Json> casesOf(const fs::path& p, const std::string& side) {
    const mg::Json d = loadJson(p, side + " file");
    std::vector<mg::Json> items;
    if (d.isArray()) {
        for (const auto& c : d.asArray()) items.push_back(c);
    } else if (d.isObject() && d.contains("cases") && d["cases"].isArray()) {
        for (const auto& c : d["cases"].asArray()) items.push_back(c);
    } else if (d.isObject()) {
        items.push_back(d);
    } else {
        fail5("compare_invalid", "the " + side + " file holds no cases");
    }
    std::map<std::string, mg::Json> out;
    for (const auto& c : items) {
        if (!c.isObject() || !c["case_id"].isString() || c["case_id"].asString().empty())
            fail5("compare_invalid", "every " + side + " case names its case_id");
        if (!out.emplace(c["case_id"].asString(), c).second) fail5("compare_invalid", side + " case " + c["case_id"].asString() + " appears twice");
    }
    return out;
}

}  // namespace

Command compareCommand() {
    Command c;
    c.name = "kit compare";
    c.summary = "MG-1045: compare product-side check values with an oracle's JSON field by field (computes nothing)";
    c.schema = "mg.kit.compare/1";
    c.usage = "--product FILE --oracle FILE --out FILE";
    c.valueOptions = {"product", "oracle", "out"};
    c.run = [](const Args& a) {
        const auto product = casesOf(pathFromUtf8(need(a, "product")), "product");
        const auto oracle = casesOf(pathFromUtf8(need(a, "oracle")), "oracle");
        const std::string out = need(a, "out");
        std::set<std::string> ids;
        for (const auto& [k, v] : product) ids.insert(k);
        for (const auto& [k, v] : oracle) ids.insert(k);
        mg::Json mismatches = mg::Json::array(), missO = mg::Json::array(), missP = mg::Json::array();
        std::int64_t cases = 0, fields = 0;
        std::string first;
        for (const auto& id : ids) {
            const auto p = product.find(id), o = oracle.find(id);
            if (o == oracle.end()) {
                missO.push(id);
                continue;
            }
            if (p == product.end()) {
                missP.push(id);
                continue;
            }
            ++cases;
            for (const auto& f : kCanonical) {
                if (!o->second.contains(f)) continue;
                ++fields;
                const bool has = p->second.contains(f);
                if (has && p->second[f] == o->second[f]) continue;
                mg::Json m = mg::Json::object();
                m["case"] = id;
                m["field"] = f;
                m["product"] = has ? p->second[f] : mg::Json();
                m["oracle"] = o->second[f];
                if (first.empty()) first = "case " + id + " field " + f + ": product " + dumps(m["product"], Form::Compact) + ", oracle " + dumps(m["oracle"], Form::Compact);
                mismatches.push(m);
            }
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.compare/1";
        r["cases_compared"] = cases;
        r["fields_compared"] = fields;
        r["mismatches"] = mismatches;
        r["missing_in_oracle"] = missO;
        r["missing_in_product"] = missP;
        r["pass"] = mismatches.size() == 0 && missO.size() == 0 && missP.size() == 0;
        if (!writeBytes(pathFromUtf8(out), dumps(r, Form::PrettyUnicode) + "\n"))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + out);
        if (!r["pass"].asBool()) {
            std::string msg = std::to_string(mismatches.size()) + " mismatch(es), " + std::to_string(missO.size()) +
                              " missing in oracle, " + std::to_string(missP.size()) + " missing in product";
            if (!first.empty()) msg += "; first: " + first;
            fail5("compare", msg);
        }
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::ver
