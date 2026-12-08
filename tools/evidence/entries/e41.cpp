// E41 metamorphic census of metrics, engines and analyzers (MG-798, R6-143; migrated by MG-949, Round 7 M8): the
// analysis of scripts/experiments/e41/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list makes the old calls (the catalog, then `validity metamorphic --seed SEED --cases CASES --out
// <run>/counterexamples --overwrite` and the canary `--component canary`) and lists them in steps.json with the root.
// This file reads the two census replies (a timeout, crash or missing envelope is excluded), checks skipped metrics and
// the negative control, builds the metric-relation pair rows (held, violated, unchecked or outside the declared
// kinds), writes pairs.json, reads the MG-715 suites' recorded verdict tables under the root, and returns the share of
// declared pairs that hold with the rule-of-three detectable rates (stats.rule_of_three, logged per call as stats.CALLS
// did) and the relation, family, inapplicable, identity, violation, canary and component secondaries. A check: counts
// and a rule-of-three rate, no interval, no p.
//
// Studio keys (condition 10): every key the old script read with `.get()` keeps its old default; `skipped` is indexed
// as the old script did once it is truthy, and the run rows' `state` is computed here, never read.
#include "entry.h"
#include "m4common.h"
#include "canonjson.h"
#include "m8common.h"
#include "pyjson.h"
#include "run.h"

#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <set>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m4::Call;
using m4::Reader;
using m8::object;
using m8::truthy;

const std::vector<std::string> kDeclared = {"invariant", "equivariant"};
const std::vector<std::string> kSuites = {"engines", "analyzers", "export"};  // the old SUITES dict order

std::vector<std::string> deviations() {
    return {
        "E41 method note: `studio validity metamorphic` takes no song and checks generated cases only, so the entry's "
        "song arm (24 R6-004 songs x 3 seeds) is not run; the census is 1,000 generated cases per metric-relation pair.",
        "E41 method note: engine, analyzer and export verdicts are the MG-715 suites' recorded tables (kept equal to "
        "the computed tables by CTest on the same commit), not a studio command run by this entry.",
        "E41 method note: the command has no identity relation; the identity baseline is the identity cases inside "
        "each run, and the negative control is the product's harness canary rather than a random pitch remap.",
        "E41 method note: the command also checks velocity scaling, which the entry does not list; its declared pairs "
        "enter the census like the others.",
    };
}

std::string suitePath(const std::string& s) { return "tests/r6/metamorphic/" + s + "/verdicts.json"; }

std::vector<Constant> constants() {
    Json suites = Json::object();
    for (const auto& s : kSuites) suites[s] = Json(suitePath(s));
    return {
        {"CASES", Json(std::int64_t{1000}), true},
        {"SEED", Json(std::int64_t{20261203}), true},
        {"TIMEOUT", Json(std::int64_t{3600}), false},
        {"DECLARED", m4::strArray(kDeclared), false},
        {"SUITES", suites, false},
        {"DEVIATIONS", m4::strArray(deviations()), false},
    };
}

Json get(const Json& obj, const char* key, const Json& dflt) {
    return obj.isObject() && obj.asObject().count(key) ? obj[key] : dflt;
}

// A dict key as json.dumps writes it; `kinds` collects str/number/null so mixed keys fail as sort_keys did.
std::string dictKey(const Json& k, std::set<int>& kinds) {
    if (k.isString()) {
        kinds.insert(0);
        return k.asString();
    }
    if (k.isBool()) {
        kinds.insert(1);
        return k.asBool() ? "true" : "false";
    }
    if (k.isNumber()) {
        kinds.insert(1);
        return m4::pyStr(k);
    }
    if (k.isNull()) {
        kinds.insert(2);
        return "null";
    }
    throw EvidenceError(kExitValidation, "entry.validation.key_type", "a dict key is not a scalar");
}

void sortable(const std::set<int>& kinds, const std::string& what) {
    if (kinds.size() > 1) throw EvidenceError(kExitValidation, "entry.validation.key_type", what + " mixes key types");
}

// d[key] = d.get(key, 0) + n with Python's int/float addition.
void addTo(Json& d, const std::string& key, const Json& n) {
    d[key] = m4::pyAdd(d.asObject().count(key) ? d[key] : Json(std::int64_t{0}), n);
}

std::string state(const Json& run) {
    bool declared = false;
    for (const auto& k : kDeclared) declared = declared || run["kind"] == Json(k);
    if (!declared) return "outside";
    if (truthy(run["violations"])) return "violated";
    return truthy(run["passed"]) ? "held" : "unchecked";
}

// repr() of the first three skipped metric ids (the old f"{metric['skipped'][:3]}").
std::string reprHead(const Json& xs) {
    if (!xs.isArray()) throw EvidenceError(kExitValidation, "entry.validation.key_type", "skipped is not a list");
    std::vector<std::string> parts;
    for (std::size_t i = 0; i < xs.size() && i < 3; ++i) {
        const Json& x = xs.asArray()[i];
        parts.push_back(x.isString() ? m4::pyReprStr(x.asString()) : m4::pyStr(x));
    }
    return "[" + m8::join(parts, ", ") + "]";
}

double ruleOfThree(EntryOutput& out, const Json& n) {
    out.statsCalls.push(object({{"function", Json("rule_of_three")}, {"method", Json("rule_of_three")}}));
    const double v = n.isBool() ? (n.asBool() ? 1.0 : 0.0) : n.asDouble();
    return v <= 0 ? std::numeric_limits<double>::quiet_NaN() : 3.0 / v;
}

// components(root): the recorded verdict tables of the MG-715 suites.
std::pair<Json, Json> components(const fs::path& root) {
    Json out = Json::object(), bad = Json::array();
    for (const auto& suite : kSuites) {
        const std::string rel = suitePath(suite);
        const fs::path path = root / pathFromUtf8(rel);
        std::error_code ec;
        if (!fs::is_regular_file(path, ec)) {
            out[suite] = object({{"status", Json("missing")}, {"path", Json(rel)}});
            continue;
        }
        const auto data = readBytes(path);
        if (!data) throw EvidenceError(kExitIo, "entry.io.input", "cannot read " + rel);
        std::string why;
        const auto parsed = parseJson(*data, &why);
        if (!parsed) throw EvidenceError(kExitValidation, "entry.validation.input", rel + " is not JSON: " + why);
        if (!parsed->isObject())  // the old json.loads(...).get(): AttributeError
            throw EvidenceError(kExitValidation, "entry.validation.key_type", rel + " is not a JSON object");
        const Json& doc = *parsed;
        const Json rows = m8::orArray(doc["verdicts"]);
        std::set<int> kinds;
        Json counts = Json::object();
        for (const auto& r : rows.asArray()) addTo(counts, dictKey(r["verdict"], kinds), Json(std::int64_t{1}));
        sortable(kinds, rel + " verdicts");
        Json fails = Json::array();
        for (const auto& r : rows.asArray())
            if (r["verdict"] == Json("fails")) {
                Json f = Json::object();
                for (const char* k : {"component", "relation", "cases", "applied"}) f[k] = r[k];
                fails.push(f);
                Json b = f;
                b["suite"] = Json(suite);
                bad.push(b);
            }
        out[suite] = object({{"path", Json(rel)}, {"sha256", Json(sha256(*data))}, {"verdicts", counts}, {"fails", fails}});
    }
    return {out, bad};
}

Json tally(const Json& rows, const std::function<Json(const Json&)>& key, const std::string& what) {
    std::set<int> kinds;
    Json out = Json::object();
    for (const auto& r : rows.asArray()) {
        const std::string k = dictKey(key(r), kinds);
        if (!out.asObject().count(k))
            out[k] = object({{"held", Json(std::int64_t{0})}, {"violated", Json(std::int64_t{0})},
                             {"unchecked", Json(std::int64_t{0})}, {"outside", Json(std::int64_t{0})}});
        const std::string st = r["state"].asString();
        out[k][st] = Json(out[k][st].asInt() + 1);
    }
    sortable(kinds, what);
    return out;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Reader rd{in, out};
    if (in.steps["release"] == Json(false)) {
        out.result = object({{"outcome", Json("not_estimable")}, {"reason", Json("no binaries for configuration release")},
                             {"coverage", Json(mg::JsonArray{object({{"arm", Json("release")},
                                                                     {"status", Json("no_binaries")}})})}});
        return out;
    }
    if (!m8::catalogIds(rd, in.steps["help_call"]).count("validity metamorphic")) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("midigenesis_ws (release) has no studio validity metamorphic")},
                             {"coverage", Json(mg::JsonArray{object({{"arm", Json("catalog")},
                                                                     {"status", Json("missing validity metamorphic")}})})}});
        return out;
    }
    // census_call: the result of an exit-0 reply, else an incomplete call (a timeout, crash or no envelope excluded)
    auto census = [&](const Json& number, const std::string& unit, std::vector<std::string>& incomplete) -> Json {
        const Call c = rd.call(number);
        if (!c.ok()) {
            rd.exclude(unit, "recorded input " + c.refused);
            incomplete.push_back(unit + ": recorded input " + c.refused);
            return Json();
        }
        const Json res = !c.timeout && c.code == 0 && c.env ? get(m8::orObject(*c.env), "result", Json()) : Json();
        if (res.isNull()) {
            if (c.timeout || c.code == 1 || !c.env) rd.exclude(unit, c.timeout ? "timeout" : "crash exit " + c.codeText());
            incomplete.push_back(unit + ": exit " + c.codeText());
        }
        return res;
    };
    std::vector<std::string> incomplete;
    const Json metric = census(in.steps["metric_call"], "metric census", incomplete);
    const Json canary = census(in.steps["canary_call"], "canary", incomplete);
    if (!metric.isNull() && truthy(metric["skipped"]))
        incomplete.push_back("metric census skipped " + std::to_string(metric["skipped"].size()) + " metric(s): " +
                             reprHead(metric["skipped"]));
    const bool flagged = truthy(canary) && truthy(m8::orObject(canary["totals"])["violation_pairs"]);
    if (!canary.isNull() && !flagged)
        incomplete.push_back("negative control not flagged: the canary showed no violation (the run is void)");
    Json coverage = Json(mg::JsonArray{
        object({{"arm", Json("metric census")}, {"status", truthy(metric) ? metric["outcome"] : Json("missing")}}),
        object({{"arm", Json("canary")}, {"status", Json(flagged ? "flagged" : "not flagged")}})});
    if (!incomplete.empty()) {
        const std::string more = incomplete.size() > 1 ? " (+" + std::to_string(incomplete.size() - 1) + " more)" : "";
        for (const auto& x : incomplete) coverage.push(object({{"incomplete", Json(x)}}));
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("incomplete census: " + incomplete[0] + more)}, {"coverage", coverage}});
        return out;
    }

    const fs::path root = pathFromUtf8(needString(in.steps, "root", "steps", "steps.json").asString());
    Json rows = Json::array(), inapplicable = Json::object(), violations = Json::array(), identity = Json::object();
    std::set<int> idKinds;
    for (const auto& run : m8::orArray(metric["runs"]).asArray()) {
        const std::string st = state(run);
        const Json& rel = run["relation"];
        Json row = Json::object();
        for (const char* k : {"metric", "relation", "kind", "cases", "applied", "passed", "violations", "unknown",
                              "not_checkable", "inapplicable", "identity"})
            row[k] = run[k];
        row["state"] = Json(st);
        rows.push(row);
        for (const auto& [reason, n] : m8::orObject(run["inapplicable"]).asObject()) addTo(inapplicable, reason, n);
        const Json idn = truthy(run["identity"]) ? run["identity"] : Json(std::int64_t{0});
        addTo(identity, dictKey(rel, idKinds), idn);
        if (st == "violated") {
            const Json ce = m8::orObject(run["counterexample"]);
            Json files = Json::array();
            for (const auto& f : m8::orArray(run["counterexample_files"]).asArray()) {
                if (!f.isString())
                    throw EvidenceError(kExitValidation, "entry.validation.key_type", "a counterexample file is not a path");
                files.push(Json(run::shortOf(root, f.asString())));
            }
            violations.push(object({{"metric", run["metric"]}, {"relation", rel}, {"case_seed", ce["case_seed"]},
                                    {"notes", ce["notes"]}, {"original_notes", ce["original_notes"]}, {"files", files}}));
        }
    }
    sortable(idKinds, "identity_cases");
    writeRunJson(in, out, "pairs.json", rows);
    const auto [comp, compBad] = components(root);
    std::int64_t nDeclared = 0, nHeld = 0, nUnchecked = 0;
    std::vector<double> bounds;
    for (const auto& r : rows.asArray()) {
        const std::string st = r["state"].asString();
        if (st == "outside") continue;
        ++nDeclared;
        nUnchecked += st == "unchecked" ? 1 : 0;
        if (st == "held") {
            ++nHeld;
            bounds.push_back(ruleOfThree(out, r["passed"]));
        }
    }
    std::set<int> oKinds;
    Json outside = Json::object();
    for (const auto& r : rows.asArray())
        if (r["state"] == Json("outside")) addTo(outside, dictKey(r["kind"], oKinds), Json(std::int64_t{1}));
    sortable(oKinds, "outside_primary");
    const Json man = m8::orObject(metric["manifest"]);
    Json byRelation = tally(rows, [](const Json& r) { return r["relation"]; }, "by_relation");
    Json byFamily = tally(
        rows,
        [](const Json& r) {
            const Json& m = r["metric"];
            if (!truthy(m)) return Json("");
            if (!m.isString()) throw EvidenceError(kExitValidation, "entry.validation.key_type", "a metric id is not a string");
            return Json(m.asString().substr(0, m.asString().find('.')));
        },
        "by_family");
    Json secondary = object({
        {"by_relation", byRelation},
        {"by_family", byFamily},
        {"inapplicable", inapplicable},
        {"identity_cases", identity},
        {"violations", violations},
        {"canary", object({{"flagged", Json(flagged)}, {"pairs", m8::orObject(canary["totals"])["violation_pairs"]}})},
        {"components", comp},
        {"component_fails", compBad},
        {"declarations_sha256", man["relation_declarations_sha256"]},
        {"registry_size", man["metric_registry_size"]},
        {"product_outcome", metric["outcome"]},
        {"outside_primary", outside},
        {"cases", metric["cases"]},
        {"seed", metric["seed"]},
    });
    Json maxBound;  // max(bounds): Python keeps the first value unless a later one is greater
    if (!bounds.empty()) {
        double m = bounds[0];
        for (std::size_t i = 1; i < bounds.size(); ++i)
            if (bounds[i] > m) m = bounds[i];
        maxBound = Json(m);
    }
    const bool bad = !violations.asArray().empty() || !compBad.asArray().empty();
    const Json nominal = Json(ruleOfThree(out, in.c("CASES")));
    out.result = object({
        {"outcome", Json(bad ? "contrary" : "support")},
        {"primary",
         object({{"metric", Json("share of declared (invariant or equivariant) metric-relation pairs that hold on every "
                                 "generated case")},
                 {"estimate", Json(nDeclared ? static_cast<double>(nHeld) / static_cast<double>(nDeclared) : 0.0)},
                 {"held", Json(nHeld)},
                 {"declared", Json(nDeclared)},
                 {"violated", Json(static_cast<std::int64_t>(violations.size()))},
                 {"unchecked", Json(nUnchecked)},
                 {"component_fails", Json(static_cast<std::int64_t>(compBad.size()))},
                 {"detectable_rate_max", maxBound},
                 {"detectable_rate_nominal", nominal},
                 {"mde", Json("not_applicable: check (counts and a rule-of-three detectable rate, no interval, no p)")}})},
        {"secondary", secondary},
        {"coverage", coverage},
    });
    return out;
}

}  // namespace

EntryDef e41Entry() {
    EntryDef e;
    e.id = "E41";
    e.summary = "metamorphic census of metrics, engines and analyzers (MG-798, R6-143; migrated by MG-949)";
    e.constants = constants();
    e.methods = {"rule_of_three"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
