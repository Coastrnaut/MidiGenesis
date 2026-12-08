// E35 schema fuzz rejection census (MG-794, R6-119; migrated by MG-949, Round 7 M8): the analysis of
// scripts/experiments/e35/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list makes the old calls (`toolsafety audit`, then, when the audit gave a census, one `toolsafety fuzz
// --tools all --per-tool 200 --seed S` with the run's first seed) and lists them in steps.json. This file reads the
// census and the fuzz report, builds the coverage rows and the chore C37 (tool, path) cells, sums the per-class,
// per-path and overall counts over the fuzzed cells, computes the false-accept and false-reject rates with their Wilson
// 95% intervals (stats.wilson, logged as wilson_ci per call as stats.CALLS did) and the rule of three, the path
// disagreements and counterexamples, writes per-class.json, counterexamples.json and coverage.json and returns the old
// result. A verification check (by_construction): no test, no p.
//
// Studio keys (condition 10): `result.tools[].name` (audit and fuzz) and the census rows are indexed as the old script
// indexed them (required, exit 5); every key the old script read with `.get()` keeps its old default (the fuzz
// failure envelopes carry no result: src/cli/studio_toolsafety_fuzz.cpp).
#include "entry.h"
#include "m4common.h"
#include "m8common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <cmath>
#include <map>
#include <set>
#include <tuple>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m4::Call;
using m4::Reader;
using m8::object;
using m8::truthy;

const std::vector<std::string> kPaths = {"mcp", "in_app"};
const std::vector<std::string> kCounts = {"generated", "oracle_valid", "accepted", "false_pass", "false_reject"};

std::vector<std::string> deviations() {
    return {
        "E35 method note: the entry names an independent Python oracle; the MG-698 oracle is C++ inside the studio build, "
        "written from the schema keyword definitions only and self-tested by governance.r6_fuzz_oracle_selftest.",
        "E35 method note: typed-error coverage is not_estimable (the fuzz report carries no error code per rejection).",
        "E35 method note: the MG-199 baseline rates are not_estimable (its 48 seeded cases run inside the core test "
        "binary; no studio command reports them).",
    };
}

std::vector<Constant> constants() {
    return {
        {"PER_TOOL", Json(std::int64_t{200}), true},
        {"FUZZ_TIMEOUT", Json(std::int64_t{3600}), false},
        {"PATHS", m4::strArray(kPaths), false},
        {"COUNTS", m4::strArray(kCounts), false},
        {"DEVIATIONS", m4::strArray(deviations()), false},
    };
}

// norm(): `song_notes` (in-app) = `song.notes` (MCP); `#2` marks a second schema.
std::string norm(const Json& name) {
    std::string s = m4::pyStr(name);
    s = s.substr(0, s.find('#'));
    for (char& ch : s)
        if (ch == '_') ch = '.';
    return s;
}

// Python int() of a count (int, float truncated, bool), with `or 0` for a missing or falsy value.
std::int64_t pyInt(const Json& v) {
    if (!truthy(v)) return 0;
    if (v.isInt()) return v.asInt();
    if (v.isBool()) return v.asBool() ? 1 : 0;
    if (v.isNumber()) return static_cast<std::int64_t>(std::trunc(v.asDouble()));
    if (v.isString()) return std::stoll(v.asString());
    throw EvidenceError(kExitValidation, "entry.validation.key_type", "a fuzz count is not a number");
}

using Counts = std::map<std::string, std::int64_t>;

Counts zero() {
    Counts c;
    for (const auto& k : kCounts) c[k] = 0;
    return c;
}

void add(Counts& a, const Json& counts) {
    for (const auto& k : kCounts) a[k] += pyInt(counts[k]);
}

struct Rows {
    EntryOutput& out;

    Json interval(std::int64_t k, std::int64_t n) const {
        out.statsCalls.push(object({{"function", Json("wilson")}, {"method", Json("wilson_ci")}}));
        const auto [lo, hi] = mg::xstats::wilson(k, n);
        if (n == 0 || std::isnan(lo)) return Json();
        return Json(mg::JsonArray{Json(pyRound(lo, 6)), Json(pyRound(hi, 6))});
    }

    // row(c, **head): the head fields, the counts, invalid, the two rates and their Wilson intervals
    Json row(const Counts& c, const Json& head) const {
        Json r = head;
        for (const auto& [k, v] : c) r[k] = Json(v);
        const std::int64_t invalid = c.at("generated") - c.at("oracle_valid");
        r["invalid"] = Json(invalid);
        r["false_accept_rate"] =
            invalid ? Json(pyRound(static_cast<double>(c.at("false_pass")) / static_cast<double>(invalid), 6)) : Json();
        r["false_accept_interval"] = interval(c.at("false_pass"), invalid);
        const std::int64_t valid = c.at("oracle_valid");
        r["false_reject_rate"] =
            valid ? Json(pyRound(static_cast<double>(c.at("false_reject")) / static_cast<double>(valid), 6)) : Json();
        r["false_reject_interval"] = interval(c.at("false_reject"), valid);
        if (!invalid && !valid) r["note"] = Json("no units");
        return r;
    }
};

Json strs(const std::set<std::string>& s) { return m4::strArray({s.begin(), s.end()}); }

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Reader rd{in, out};
    const Json& seed = need(in.steps, "seed", "steps", "steps.json");
    // the census of `toolsafety audit`
    const Call au = rd.call(in.steps["audit_call"]);
    if (!au.ok()) rd.exclude("toolsafety audit", "recorded input " + au.refused);
    const std::string auCode = au.ok() ? au.codeText() : "None";
    Json census = Json::array();
    if (au.ok() && !au.timeout && au.code == 0 && au.env)
        census = m8::orArray(m8::orObject((*au.env)["result"])["tools"]);
    if (census.asArray().empty()) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("no tool census from studio toolsafety audit (exit " + auCode + ")")},
                             {"coverage", Json(mg::JsonArray{object({{"unit", Json("toolsafety audit")},
                                                                     {"status", Json("exit " + auCode)}})})}});
        return out;
    }
    std::set<std::string> auditedSet;
    std::map<std::string, std::map<std::string, bool>> exposed;
    for (const auto& t : census.asArray()) {
        const std::string name = m4::pyStr(need(t, "name", "result.tools[]", au.path));
        auditedSet.insert(name);
        bool mcp = false, inApp = false;
        for (const auto& h : m8::orArray(t["hosts"]).asArray()) {
            mcp = mcp || !(h == Json("in_app"));
            inApp = inApp || h == Json("in_app");
        }
        exposed[name] = {{"mcp", mcp}, {"in_app", inApp || truthy(t["roles"])}};
    }
    const std::vector<std::string> audited(auditedSet.begin(), auditedSet.end());
    auto coverageAll = [&](const std::string& status) {
        Json cov = Json::array();
        for (const auto& t : audited) cov.push(object({{"tool", Json(t)}, {"status", Json(status)}}));
        return cov;
    };
    const Call fz = rd.call(in.steps["fuzz_call"]);
    if (!fz.ok()) {  // a refused recorded read: the unit is excluded as a technical failure, never analysed
        rd.exclude("toolsafety fuzz", "recorded input " + fz.refused);
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("the fuzz call's recorded reply was refused (" + fz.refused + ")")},
                             {"coverage", coverageAll("not_fuzzed: recorded input " + fz.refused)}});
        return out;
    }
    const Json rep = fz.env ? m8::orObject((*fz.env)["result"]) : Json::object();
    if (fz.timeout) {
        rd.exclude("toolsafety fuzz", "timeout");
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("the fuzz call timed out (pre-declared technical failure)")},
                             {"coverage", coverageAll("not_fuzzed: timeout")}});
        return out;
    }
    if (fz.code == 1 || (fz.code != 0 && !fz.env)) {
        rd.exclude("toolsafety fuzz", "crash exit " + fz.codeText());
        out.result = object({
            {"outcome", Json("contrary")},
            {"reason", Json("the fuzz call crashed (exit " + fz.codeText() + "); the falsifier names any crash")},
            {"primary", object({{"metric", Json("false-accept rate (oracle-invalid inputs whose handler runs)")},
                                {"estimate", Json(0.0)}, {"crashes", Json(std::int64_t{1})}, {"crash_exit", Json(fz.code)},
                                {"n_units", Json(std::int64_t{0})},
                                {"mde", Json("not_applicable: verification check (by_construction)")}})},
            {"coverage", coverageAll("not_fuzzed: crash")},
        });
        return out;
    }
    if (fz.code != 0 || !(rep["format"] == Json("mg.toolsafety.fuzz"))) {
        const Json err = fz.env ? m8::orObject((*fz.env)["error"])["code"] : Json();
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("the fuzz call was refused or gave no report (exit " + fz.codeText() + ", " +
                                             m4::pyStr(err) + ")")},
                             {"coverage", coverageAll("not_fuzzed: exit " + fz.codeText())}});
        return out;
    }
    const Json tools = m8::orArray(rep["tools"]);
    std::map<std::string, std::set<std::string>> present;
    for (const auto& p : kPaths) present[p];
    for (const auto& t : tools.asArray()) {
        const std::string n = norm(need(t, "name", "result.tools[]", fz.path));
        for (const auto& p : kPaths)
            if (t["path"] == Json(p)) present[p].insert(n);
    }
    Json coverage = Json::array();
    for (const auto& t : audited) {
        std::map<std::string, bool> on;
        std::vector<std::string> lost, exp;
        for (const auto& p : kPaths) {
            on[p] = present[p].count(norm(Json(t))) > 0;
            if (exposed[t][p] && !on[p]) lost.push_back(p);
            if (exposed[t][p]) exp.push_back(p);
        }
        const bool any = exposed[t]["mcp"] || exposed[t]["in_app"];
        const std::string status = !any ? "missing" : !lost.empty() ? "missing_" + m8::join(lost, "_") : "fuzzed";
        coverage.push(object({{"tool", Json(t)}, {"exposed", m4::strArray(exp)}, {"mcp", Json(on["mcp"])},
                              {"in_app", Json(on["in_app"])}, {"status", Json(status)}}));
    }
    // chore C37: every (tool, path) cell with its fuzzed count; false accepts and the falsifier count fuzzed cells only
    std::map<std::pair<std::string, std::string>, std::int64_t> generated;
    for (const auto& t : tools.asArray()) {
        std::int64_t sum = 0;
        for (const auto& [cls, c] : m8::orObject(t["classes"]).asObject()) sum += pyInt(c["generated"]);
        generated[{norm(t["name"]), m4::pyStr(t["path"])}] += sum;
    }
    Json cells = Json::array();
    std::set<std::pair<std::string, std::string>> counted;
    std::set<std::string> incompleteCells;
    for (const auto& t : audited)
        for (const auto& p : kPaths) {
            const auto it = generated.find({norm(Json(t)), p});
            const std::int64_t n = it == generated.end() ? 0 : it->second;
            const std::string status = !exposed[t][p] ? "not_applicable" : n ? "fuzzed" : "incomplete";
            if (status == "fuzzed") counted.insert({norm(Json(t)), p});
            if (status == "incomplete") incompleteCells.insert(t);
            cells.push(object({{"tool", Json(t)}, {"path", Json(p)}, {"fuzzed", Json(n)}, {"status", Json(status)}}));
        }
    std::map<std::pair<std::string, std::string>, Counts> byClass;
    std::map<std::string, Counts> byPath;
    Counts tot = zero();
    // per_tool: (norm, raw name, path, class) summed in first-insertion order; `keyed` then takes them in that order,
    // a later raw name of the same (norm, schema, class, path) replacing an earlier one (the old dict assignment)
    std::map<std::tuple<std::string, std::string, std::string, std::string>, Counts> perTool;
    std::vector<std::tuple<std::string, std::string, std::string, std::string>> order;
    for (const auto& t : tools.asArray()) {
        const std::string n = norm(t["name"]);
        if (!t["path"].isString() || !counted.count({n, t["path"].asString()})) continue;
        const std::string path = t["path"].asString();
        for (const auto& [cls, c] : m8::orObject(t["classes"]).asObject()) {
            add(byClass.try_emplace({path, cls}, zero()).first->second, c);
            add(byClass.try_emplace({"all", cls}, zero()).first->second, c);
            add(byPath.try_emplace(path, zero()).first->second, c);
            add(tot, c);
            const auto key = std::make_tuple(n, m4::pyStr(t["name"]), path, cls);
            auto ins = perTool.try_emplace(key, zero());
            if (ins.second) order.push_back(key);
            add(ins.first->second, c);
        }
    }
    std::map<std::tuple<std::string, std::string, std::string>, std::map<std::string, Counts>> keyed;
    for (const auto& key : order) {
        const auto& [n, raw, path, cls] = key;
        const auto hash = raw.find('#');
        keyed[{n, hash == std::string::npos ? std::string() : raw.substr(hash + 1), cls}][path] = perTool[key];
    }
    const Rows rows{out};
    const Json overall = rows.row(tot, object({{"path", Json("all")}, {"class", Json("all")}}));
    Json perClass = Json::array();
    for (const auto& [pk, c] : byClass) perClass.push(rows.row(c, object({{"path", Json(pk.first)}, {"class", Json(pk.second)}})));
    Json perPath = Json::array();
    for (const auto& [p, c] : byPath) perPath.push(rows.row(c, object({{"path", Json(p)}})));
    std::int64_t extraFp = 0;
    for (const auto& [pk, c] : byClass)
        if (pk.first != "all" && pk.second == "extra_field") extraFp += c.at("false_pass");
    Json disagree = Json::array();
    for (const auto& [key, cs] : keyed) {
        const auto& [n, schema, cls] = key;
        const auto m = cs.find("mcp"), a = cs.find("in_app");
        if (m == cs.end() || a == cs.end()) continue;
        const Counts& mc = m->second;
        const Counts& ac = a->second;
        if (mc.at("generated") == ac.at("generated") && mc.at("oracle_valid") == ac.at("oracle_valid") && mc.at("generated") &&
            mc.at("accepted") != ac.at("accepted"))
            disagree.push(object({{"tool", Json(n + (schema.empty() ? std::string() : "#" + schema))}, {"class", Json(cls)},
                                  {"generated", Json(mc.at("generated"))}, {"oracle_valid", Json(mc.at("oracle_valid"))},
                                  {"mcp_accepted", Json(mc.at("accepted"))}, {"in_app_accepted", Json(ac.at("accepted"))}}));
    }
    Json counterexamples = Json::array();
    for (const auto& d : m8::orArray(rep["disagreements"]).asArray()) {
        Json x = Json::object();
        for (const char* k : {"tool", "path", "class", "oracle", "accepted", "input", "shrunk"}) x[k] = d[k];
        counterexamples.push(x);
    }
    std::map<std::string, std::int64_t> missingN;
    bool nullPath = false, otherPath = false;
    for (const auto& m : m8::orArray(rep["classes_missing"]).asArray()) {
        (m["path"].isNull() ? nullPath : otherPath) = true;
        ++missingN[m["path"].isNull() ? "null" : m4::pyStr(m["path"])];
    }
    if (nullPath && otherPath)  // json.dumps(sort_keys=True) of None beside str keys: the old TypeError
        throw EvidenceError(kExitValidation, "entry.validation.key_type", "classes_missing mixes a null path with named ones");
    Json missing = Json::object();
    for (const auto& [k, v] : missingN) missing[k] = Json(v);
    writeRunJson(in, out, "per-class.json", object({{"overall", overall}, {"per_path", perPath}, {"per_class", perClass}}));
    writeRunJson(in, out, "counterexamples.json",
                 object({{"counterexamples", counterexamples}, {"path_disagreements", disagree}}));
    writeRunJson(in, out, "coverage.json",
                 object({{"audited", Json(static_cast<std::int64_t>(audited.size()))}, {"coverage", coverage},
                         {"classes_missing", m8::orArray(rep["classes_missing"])}}));
    const std::int64_t fp = tot.at("false_pass"), n = overall["invalid"].asInt();
    const Json& fai = overall["false_accept_interval"];
    Json primary = object({
        {"metric", Json("false-accept rate (oracle-invalid inputs whose handler runs), all tools, classes and paths")},
        {"estimate", n ? overall["false_accept_rate"] : Json(0.0)},
        {"interval", fai},
        {"upper_bound", fai.isArray() ? fai.asArray()[1] : Json()},
        {"false_passes", Json(fp)},
        {"n_units", Json(n)},
        {"rule_of_three", n && fp == 0 ? Json(pyRound(3.0 / static_cast<double>(n), 6)) : Json()},
        {"extra_field_false_passes", Json(extraFp)},
        {"crashes", Json(std::int64_t{0})},
        {"mde", Json("not_applicable: verification check (by_construction), Wilson interval over the generator sample")},
    });
    Json secondary = object({
        {"false_reject", object({{"rate", overall["false_reject_rate"]}, {"interval", overall["false_reject_interval"]},
                                 {"false_rejects", Json(tot.at("false_reject"))}, {"n", Json(tot.at("oracle_valid"))}})},
        {"per_path", perPath},
        {"path_disagreements", disagree},
        {"counterexamples", counterexamples},
        {"classes_missing", missing},
        {"seed", seed},
        {"per_tool", in.c("PER_TOOL")},
        {"tools_fuzzed", Json(static_cast<std::int64_t>(tools.size()))},
        {"fuzz_outcome", rep["outcome"]},
        {"cells", cells},
        {"typed_errors", Json("not_estimable: the fuzz report carries no error code per rejection")},
        {"mg199_baseline", Json("not_estimable: the 48 MG-199 cases run inside the core test binary")},
    });
    std::set<std::string> incomplete = incompleteCells;
    for (const auto& c : coverage.asArray())
        if (!(c["status"] == Json("fuzzed"))) incomplete.insert(c["tool"].asString());
    if (fp || extraFp) {
        std::vector<std::string> named;
        for (std::size_t i = 0; i < counterexamples.size() && i < 10; ++i) {
            const Json& c = counterexamples.asArray()[i];
            named.push_back(m4::pyStr(c["tool"]) + "/" + m4::pyStr(c["path"]) + "/" + m4::pyStr(c["class"]));
        }
        std::string list = m8::join(named, ", ");
        if (list.empty()) list = std::to_string(fp) + " false pass(es)";
        out.result = object({{"outcome", Json("contrary")},
                             {"reason", Json("false accepts (" + std::to_string(fp) + "; extra-field " +
                                             std::to_string(extraFp) + "): " + list)},
                             {"primary", primary}, {"secondary", secondary}, {"coverage", coverage}});
        return out;
    }
    if (!incomplete.empty()) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("incomplete census: " + std::to_string(incomplete.size()) +
                                             " audited tool(s) not fuzzed on the paths they are exposed on")},
                             {"coverage", coverage}, {"secondary", secondary}});
        return out;
    }
    out.result = object({{"outcome", Json("support")}, {"primary", primary}, {"secondary", secondary}, {"coverage", coverage}});
    return out;
}

}  // namespace

EntryDef e35Entry() {
    EntryDef e;
    e.id = "E35";
    e.summary = "schema fuzz rejection census (MG-794, R6-119; migrated by MG-949)";
    e.constants = constants();
    e.methods = {"wilson_ci"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
