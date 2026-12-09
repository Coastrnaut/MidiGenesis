// E49 MGL grammar-fuzz census (MG-805, R6-174; migrated by MG-940, Round 7 M4): the analysis of
// scripts/experiments/e49/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list keeps the adaptive loop (research W6): per grammar and uniform arm `studio mgl fuzz` with successive
// seeds from 20261203 until the replies' cases reach TARGET or a call fails or returns no case; the byte arm's target
// spread over the seed documents; `studio mgl roundtrip` per seed document. It lists every call in steps.json
// `sequence` ({kind: fuzz|short|roundtrip}) in call order. This file classes the findings, writes calls.json and
// counterexamples.json and returns the old result: arm summaries, roundtrip rates, predicate counts, the bounded-failure
// rate of arms 1-3 with its rule-of-three bound when no case failed, and the outcome. A census: no family, no p.
#include "entry.h"
#include "m4common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <set>
#include <tuple>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m4::Call;
using m4::Reader;

Json object(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

std::vector<std::string> deviations() {
    return {
        "E49 method note: `studio mgl fuzz` takes at most 5000 cases per call and a grammar or uniform call returns fewer "
        "cases than requested; each arm runs successive seeds from 20261203 until the replies' cases add up to 20,000.",
        "E49 method note: the entry asks 2,000 invalid mutants per class over 10 classes; the studio CLI runs the "
        "product's campaign mix and reports only the valid/invalid split, so the invalid count is the campaign's.",
        "E49 method note: the entry's per-case budget is 2 s; the studio CLI reports only the product's 10 s hard cap "
        "(`timeout` findings), so a case between 2 s and 10 s is not seen.",
        "E49 method note: per-class expected-code match, diagnostic stability, the p99 time slope and shrinking are not "
        "reachable through the studio CLI on this build (reported not_estimable).",
    };
}

Json classMap() {
    return object({{"exception", Json("crash")}, {"timeout", Json("timeout")}, {"unbounded", Json("unbounded")},
                   {"unsanitized", Json("unbounded")}, {"disagreement", Json("rejected_grammar")},
                   {"roundtrip", Json("non_idempotent")}, {"expectation", Json("expectation")},
                   {"stability", Json("stability")}});
}

// PREDICATE keeps the old dict's insertion order (the predicate counts are built in that order; the dump sorts keys).
const std::vector<std::pair<std::string, std::string>>& predicateOrder() {
    static const std::vector<std::pair<std::string, std::string>> p = {
        {"crash", "crashes"}, {"timeout", "timeouts"}, {"unbounded", "unbounded_diagnostics"},
        {"rejected_grammar", "rejected_grammar_sentences"}, {"non_idempotent", "non_idempotent_formats"},
        {"unclassified", "unclassified_findings"}};
    return p;
}

Json unmeasured() {
    return object({
        {"expected_code_match_per_class", Json("the studio CLI lists invalid cases and expectation misses without their class")},
        {"diagnostic_stability", Json("`studio mgl fuzz` runs the campaign without the stability pass")},
        {"p99_time_vs_size", Json("the studio CLI reports no per-case time or input size")},
        {"soft_budget_2s", Json("the 2 s soft budget count is not in the studio CLI output (only the 10 s hard cap)")},
        {"shrunk_inputs", Json("the studio CLI campaign does not shrink; findings are listed with arm, seed and case index")},
    });
}

std::vector<Constant> constants() {
    Json predicate = Json::object();
    for (const auto& [k, v] : predicateOrder()) predicate[k] = Json(v);
    return {
        {"TARGET", Json(std::int64_t{20000}), true},
        {"SEED0", Json(std::int64_t{20261203}), false},
        // D16 (research ruling 2026-12-08): test-mode shift of every fuzz seed (grammar, uniform and bytes arms), as E05's
        // SEED_SHIFT; 0 when registered (registered mode refuses overrides), 10000000 in the dev and dry runs.
        {"SEED_SHIFT", Json(std::int64_t{0}), true},
        {"MAX_CASES_PER_CALL", Json(std::int64_t{5000}), true},
        {"MAX_CALLS", Json(std::int64_t{2000}), false},
        {"TIMEOUT", Json(std::int64_t{3600}), false},
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},  // the 24 R6-004 songs
        {"ROUND5", Json("tests/fixtures/round5"), false},        // the stored Round 5 MGL in the repository
        {"CLASS", classMap(), false},
        {"FAILING", m4::strArray({"crash", "timeout", "unbounded", "unclassified"}), false},
        {"PREDICATE", predicate, false},
        {"UNMEASURED", unmeasured(), false},
        {"DEVIATIONS", m4::strArray(deviations()), false},
    };
}

struct Census {
    std::vector<Json> calls, findings, coverage;
    std::vector<std::string> incomplete;
};

std::string classOf(const Json& classes, const Json& kind) {
    if (kind.isString() && classes.contains(kind.asString())) return classes[kind.asString()].asString();
    return "unclassified";
}

// Census.fuzz of the old script over one recorded call.
void fuzz(const Reader& rd, Census& cs, const Json& classes, const Json& s) {
    const std::string arm = s["arm"].asString(), mode = s["mode"].asString();
    const Json seed = s["seed"], doc = s["document"];
    const std::string unit = arm + " seed " + m4::pyStr(seed) + (doc.isString() ? " " + doc.asString() : "");
    const Call c = rd.call(s["call"]);
    auto failed = [&](const std::string& status) {
        cs.coverage.push_back(object({{"arm", Json(arm)}, {"seed", seed}, {"document", doc}, {"status", Json(status)}}));
        cs.incomplete.push_back(unit + ": " + status);
    };
    if (!c.ok()) {
        rd.exclude(unit, "recorded input " + c.refused);
        return failed("excluded:recorded_input");
    }
    const Json res = (!c.timeout && c.code == 0 && c.env) ? (*c.env)["result"] : Json();
    if (res.isNull()) {
        if (c.timeout || c.code == 1 || !c.env) {
            rd.exclude(unit, c.timeout ? "timeout" : "crash exit " + c.codeText());
            return failed(c.timeout ? "excluded:timeout" : "excluded:exit " + c.codeText());
        }
        return failed("refused:exit " + c.codeText());
    }
    if (!res.isObject())
        throw EvidenceError(kExitValidation, "entry.validation.key_type", "key result in " + c.path + " is not an object");
    need(res, "cases", "result", c.path);
    Json row = object({{"arm", Json(arm)}, {"seed", seed}, {"document", doc}});
    for (const auto& [k, v] : res.asObject())
        if (k != "finding_list") row[k] = v;
    cs.calls.push_back(row);
    const Json& list = need(res, "finding_list", "result", c.path);
    for (const auto& f : list.asArray()) {
        const Json& kind = need(f, "kind", "result.finding_list[]", c.path);
        Json fr = object({{"arm", Json(arm)}, {"mode", Json(mode)}, {"seed", seed}, {"document", doc},
                          {"index", need(f, "index", "result.finding_list[]", c.path)},
                          {"stage", need(f, "stage", "result.finding_list[]", c.path)}, {"kind", kind},
                          {"class", Json(classOf(classes, kind))}});
        cs.findings.push_back(fr);
    }
}

Json armSummary(const Census& cs, const std::string& arm) {
    std::vector<const Json*> calls;
    for (const auto& x : cs.calls)
        if (x["arm"].asString() == arm) calls.push_back(&x);
    Json out = Json::object();
    out["calls"] = Json(static_cast<std::int64_t>(calls.size()));
    Json cases(std::int64_t{0});
    for (const auto* x : calls) cases = m4::pyAdd(cases, x->contains("cases") ? (*x)["cases"] : Json(std::int64_t{0}));
    out["cases"] = cases;
    for (const char* key : {"valid", "invalid", "parsed", "compiled", "refused"}) {
        bool any = false;
        Json sum(std::int64_t{0});
        for (const auto* x : calls)
            if (x->contains(key)) {
                any = true;
                sum = m4::pyAdd(sum, (*x)[key]);
            }
        if (any) out[key] = sum;
    }
    for (const char* key : {"production_coverage", "alternative_coverage"}) {
        std::vector<Json> vals;
        for (const auto* x : calls)
            if ((*x)[key].isNumber()) vals.push_back((*x)[key]);
        if (!vals.empty()) {
            Json lo = vals[0], hi = vals[0];
            for (const auto& v : vals) {
                if (m4::pyLess(v, lo)) lo = v;
                if (m4::pyLess(hi, v)) hi = v;
            }
            out[key] = object({{"min", lo}, {"max", hi}});
        }
    }
    Json kinds = Json::object();
    std::set<std::string> distinct;
    for (const auto& f : cs.findings) {
        if (f["arm"].asString() != arm) continue;
        const std::string k = m4::pyStr(f["kind"]);
        kinds[k] = Json(kinds[k].asInt() + 1);
        distinct.insert(k + "@" + m4::pyStr(f["stage"]));
    }
    out["findings_by_kind"] = kinds;
    out["distinct_findings"] = m4::strArray({distinct.begin(), distinct.end()});
    return out;
}

Json notEstimable(const std::string& reason, Json coverage) {
    return object({{"outcome", Json("not_estimable")}, {"reason", Json(reason)}, {"coverage", std::move(coverage)}});
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Reader rd{in, out};
    const Json& st = in.steps;
    if (st["no_binaries"].asBool()) {
        out.result = notEstimable("no binaries for configuration release",
                                  Json(mg::JsonArray{object({{"arm", Json("release")}, {"status", Json("no_binaries")}})}));
        return out;
    }
    // catalog: the old `{c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}`
    std::set<std::string> have;
    {
        const Call c = rd.call(st["help_call"]);
        if (c.ok() && c.env && c.env->isObject() && (*c.env)["result"].isObject()) {
            const Json& res = (*c.env)["result"];
            for (const auto& cmd : needArray(res, "commands", "result", c.path).asArray())
                have.insert(needString(cmd, "id", "result.commands[]", c.path).asString());
        }
    }
    std::vector<std::string> missing;
    for (const char* cmd : {"mgl fuzz", "mgl roundtrip"})
        if (!have.count(cmd)) missing.push_back(cmd);
    if (!missing.empty()) {
        Json cov = Json::array();
        for (const auto& m : missing) cov.push(object({{"arm", Json("catalog")}, {"status", Json("missing " + m)}}));
        out.result = notEstimable("midigenesis_ws (release) has no studio " + missing[0], cov);
        return out;
    }
    const Json& docs = st["seed_documents"];
    if (docs.asArray().empty()) {
        out.result = notEstimable("no seed documents",
                                  Json(mg::JsonArray{object({{"arm", Json("seeds")}, {"status", Json("none")}})}));
        return out;
    }
    const Json classes = in.c("CLASS");
    const std::int64_t target = in.c("TARGET").asInt();
    Census cs;
    Json held = Json::object(), failedP = Json::object();
    for (int i = 1; i <= 5; ++i) {
        held["P" + std::to_string(i)] = Json(std::int64_t{0});
        failedP["P" + std::to_string(i)] = Json(std::int64_t{0});
    }
    std::int64_t rtDocs = 0;
    Json notLoadable = Json::array();
    for (const auto& s : st["sequence"].asArray()) {
        const std::string kind = s["kind"].asString();
        if (kind == "fuzz") {
            fuzz(rd, cs, classes, s);
        } else if (kind == "short") {
            cs.incomplete.push_back(s["arm"].asString() + ": " + m4::pyStr(s["total"]) + " of " + std::to_string(target) +
                                    " cases after " + m4::pyStr(s["calls"]) + " calls");
        } else if (kind == "roundtrip") {
            const std::string name = s["document"].asString();
            const Call c = rd.call(s["call"]);
            if (c.ok() && !c.timeout && c.code == 4) {
                notLoadable.push(Json(name));
                continue;
            }
            if (!c.ok() || c.timeout || c.code != 0 || !c.env) {
                const std::string code = c.ok() ? c.codeText() : "recorded_input";
                rd.exclude("roundtrip " + name, !c.ok() ? "recorded input " + c.refused
                                                         : (c.timeout ? "timeout" : "exit " + code));
                cs.coverage.push_back(object({{"arm", Json("roundtrip")}, {"document", Json(name)},
                                              {"status", Json("excluded:exit " + code)}}));
                cs.incomplete.push_back("roundtrip " + name + ": exit " + code);
                continue;
            }
            ++rtDocs;
            const Json& res = rd.result(c, "roundtrip of " + name);
            for (const auto& p : needArray(res, "properties", "result", c.path).asArray()) {
                const std::string outcome = needString(p, "outcome", "result.properties[]", c.path).asString();
                if (outcome != "held" && outcome != "failed") continue;
                const std::string id = needString(p, "id", "result.properties[]", c.path).asString();
                Json& bucket = outcome == "held" ? held : failedP;
                if (!bucket.contains(id))  // the old `rt[outcome][p["id"]] += 1` raised KeyError (condition 5: a crash)
                    throw EvidenceError(kExitInternal, "entry.internal.e49_property",
                                        "roundtrip property " + id + " in " + c.path + " is not P1..P5");
                bucket[id] = Json(bucket[id].asInt() + 1);
                if (outcome == "failed")
                    cs.findings.push_back(object({{"arm", Json("roundtrip")}, {"mode", Json("roundtrip")}, {"seed", Json()},
                                                  {"document", s["short"]}, {"index", Json()}, {"stage", Json("format")},
                                                  {"kind", Json("roundtrip_property")}, {"property", Json(id)},
                                                  {"reason", need(p, "reason", "result.properties[]", c.path)},
                                                  {"class", Json("non_idempotent")}}));
            }
        } else {
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json sequence kind " + kind + " unknown");
        }
    }
    Json rates = Json::object();
    for (const auto& [p, h] : held.asObject()) {
        const std::int64_t n = h.asInt() + failedP[p].asInt();
        rates[p] = n ? Json(static_cast<double>(h.asInt()) / static_cast<double>(n)) : Json();
    }
    Json rt = object({{"documents", Json(rtDocs)}, {"not_loadable", notLoadable}, {"held", held}, {"failed", failedP},
                      {"rates", rates}});

    std::set<std::string> predicateClasses;
    for (const auto& [k, v] : predicateOrder()) predicateClasses.insert(k);
    Json calls = Json(mg::JsonArray(cs.calls.begin(), cs.calls.end()));
    Json bad = Json::array();
    for (const auto& f : cs.findings)
        if (predicateClasses.count(f["class"].asString())) bad.push(f);
    writeRunJson(in, out, "calls.json", calls);
    writeRunJson(in, out, "counterexamples.json", bad);
    Json coverage = Json::array();
    if (!cs.coverage.empty()) {
        for (const auto& c : cs.coverage) coverage.push(c);
    } else {
        for (const char* a : {"grammar", "bytes", "uniform", "roundtrip"})
            coverage.push(object({{"arm", Json(a)}, {"status", Json("observed")}}));
    }
    if (!cs.incomplete.empty()) {
        const std::string more = cs.incomplete.size() > 1 ? " (+" + std::to_string(cs.incomplete.size() - 1) + " more)" : "";
        for (const auto& x : cs.incomplete) coverage.push(object({{"incomplete", Json(x)}}));
        out.result = notEstimable("incomplete census: " + cs.incomplete[0] + more, coverage);
        return out;
    }
    Json arms = Json::object();
    for (const char* a : {"grammar", "bytes", "uniform"}) arms[a] = armSummary(cs, a);
    const Json nJ = m4::pyAdd(arms["grammar"]["cases"], arms["bytes"]["cases"]);
    const std::set<std::string> failing = {"crash", "timeout", "unbounded", "unclassified"};
    std::set<std::string> failed;  // (arm, seed, document, index) as a canonical text key
    for (const auto& f : cs.findings) {
        const std::string arm = f["arm"].asString();
        if ((arm == "grammar" || arm == "bytes") && failing.count(f["class"].asString()))
            failed.insert(Json(mg::JsonArray{f["arm"], f["seed"], f["document"], f["index"]}).dump());
    }
    Json predicate = Json::object();
    bool anyPredicate = false;
    for (const auto& [k, v] : predicateOrder()) {
        std::int64_t n = 0;
        for (const auto& f : cs.findings) n += f["class"].asString() == k;
        predicate[v] = Json(n);
        anyPredicate = anyPredicate || n != 0;
    }
    auto invalidOf = [&](const char* a) { return arms[a].contains("invalid") ? arms[a]["invalid"] : Json(std::int64_t{0}); };
    const Json invalid = m4::pyAdd(invalidOf("grammar"), invalidOf("uniform"));
    std::int64_t misses = 0, stability = 0;
    for (const auto& f : cs.findings) {
        misses += f["class"].asString() == "expectation";
        stability += f["class"].asString() == "stability";
    }
    const std::int64_t nFailed = static_cast<std::int64_t>(failed.size());
    const double n = nJ.asDouble();
    Json bound;
    if (failed.empty()) {
        bound = mg::xstats::ruleOfThree(nFailed, nJ.asInt())["upper"];
        Json call = Json::object();
        call["function"] = Json("rule_of_three");
        call["method"] = Json("rule_of_three");
        out.statsCalls.push(call);
    }
    Json ecm = object({{"invalid", invalid}, {"misses", Json(misses)},
                       {"rate", invalid.asDouble() != 0.0
                                    ? Json((invalid.asDouble() - static_cast<double>(misses)) / invalid.asDouble())
                                    : Json()}});
    Json secondary = object({{"predicate", predicate}, {"arms", arms}, {"roundtrip", rt}, {"expected_code_match", ecm},
                             {"stability_findings", Json(stability)}, {"unmeasured", in.c("UNMEASURED")},
                             {"seed_documents", docs}});
    Json primary = object({
        {"metric", Json("bounded-failure rate: share of arm 1-3 cases (grammar campaign and byte baseline) with no crash, "
                        "timeout or unbounded/unsanitized diagnostics")},
        {"estimate", Json(n != 0.0 ? 1.0 - static_cast<double>(nFailed) / n : 0.0)},
        {"failures", Json(nFailed)},
        {"n_units", nJ},
        {"rule_of_three_upper", bound},
        {"mde", Json("not_applicable: census (weight check; counts and a rule-of-three bound, no p)")},
    });
    out.result = object({{"outcome", Json(anyPredicate ? "contrary" : "support")}, {"primary", primary},
                         {"secondary", secondary}, {"coverage", coverage}});
    return out;
}

}  // namespace

EntryDef e49Entry() {
    EntryDef e;
    e.id = "E49";
    e.summary = "MGL grammar-fuzz census (MG-805, R6-174; migrated by MG-940)";
    e.constants = constants();
    e.methods = {"rule_of_three"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
