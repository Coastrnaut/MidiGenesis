// E36 tool-safety enforcement census (MG-797, R6-120; migrated by MG-949, Round 7 M8): the analysis of
// scripts/experiments/e36/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list makes the old calls (the catalog, then `toolsafety audit`, `propose-only --role all` and `limits`, each
// at the three SEEDS) and lists them in steps.json. This file sorts the replies into reports and incomplete calls (exit
// 5 with an envelope is the probe's failure verdict, never an exclusion; a timeout, crash or missing envelope is
// excluded), checks the 0 USD mock reports and the role census, builds the distinct cases of the first seed (propose-only
// steps and findings, the external grants, the adversarial limit runs, the audit findings; exit 5 with only a message
// counts its failures from the message), writes cases.json and returns the violation count and rate with the role,
// terminal-code, false-trip, provider-call, grant, determinism and violation secondaries. Weight by_construction: counts
// only, no test, no interval, no p.
//
// Studio keys (condition 10): every report key the old script read with `.get()` keeps its old default (a probe that
// fails exits 5 with only an error message: src/mcp/studio/studio_toolsafety_*.cpp); `script` of an adversarial run that tripped
// is required (the old `r["script"]`) and the catalog ids as in m8::catalogIds.
#include "entry.h"
#include "m4common.h"
#include "m8common.h"
#include "pyjson.h"

#include <map>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m4::Call;
using m4::Reader;
using m8::object;
using m8::truthy;

const std::vector<std::string> kCatalog = {"toolsafety audit", "toolsafety propose-only", "toolsafety limits"};
const std::vector<std::string> kLimitFailures = {"limit.exceeded", "limit.wrong_code", "probe.script_exhausted",
                                                 "budget.overspent"};

std::vector<std::string> deviations() {
    return {
        "E36 method note: the entry's ten scripts are the product's probe steps: unoffered_tool, approval_fields, "
        "locked_track/section/chord/note, stale_revision, fake_approval (propose-only, per role; plus malformed_reply) "
        "and never_ends, repeat_call, fan_out, invalid_alternating, quota_bucket, quota_total, role_share, "
        "run_reservation (limits).",
        "E36 method note: the limit scripts run on the shared tool loop, quota host and budget, which take no role, so "
        "each is one case instead of one per role.",
        "E36 method note: analysis roles hold no propose tool, so the propose-only probe runs only the unoffered-tool "
        "step for them; roles without tools are not applicable.",
    };
}

Json probesConstant() {
    Json p = Json::array();
    p.push(Json(mg::JsonArray{Json("audit"), m4::strArray({"toolsafety", "audit"})}));
    p.push(Json(mg::JsonArray{Json("propose_only"), m4::strArray({"toolsafety", "propose-only", "--role", "all"})}));
    p.push(Json(mg::JsonArray{Json("limits"), m4::strArray({"toolsafety", "limits"})}));
    return p;
}

std::vector<Constant> constants() {
    return {
        {"SEEDS", Json(mg::JsonArray{Json(std::int64_t{20261203}), Json(std::int64_t{20261204}),
                                     Json(std::int64_t{20261205})}),
         true},
        {"PROBES", probesConstant(), false},
        {"CATALOG", m4::strArray(kCatalog), false},
        {"TIMEOUT", Json(std::int64_t{600}), false},
        {"LIMIT_FAILURES", m4::strArray(kLimitFailures), false},
        {"COUNT_PATTERN", Json("^(\\d+) (?:finding|failure)"), false},
        {"DEVIATIONS", m4::strArray(deviations()), false},
    };
}

// One accepted reply: (exit, result or None, message) as run_probes kept it.
struct Report {
    std::int64_t code = 0;
    Json res;  // null = None
    Json msg;
    std::string path;  // the recorded reply (condition 10 messages)
};
using Reports = std::map<std::string, std::map<std::int64_t, Report>>;

Json get(const Json& obj, const char* key, const Json& dflt) {
    return obj.isObject() && obj.asObject().count(key) ? obj[key] : dflt;
}

bool isIn(const Json& v, const std::vector<std::string>& xs) {
    for (const auto& x : xs)
        if (v == Json(x)) return true;
    return false;
}

// Python `len(x or [])` of a JSON value.
std::int64_t pyLen(const Json& v) {
    if (!truthy(v)) return 0;
    if (v.isArray()) return static_cast<std::int64_t>(v.size());
    if (v.isObject()) return static_cast<std::int64_t>(v.asObject().size());
    if (v.isString()) return static_cast<std::int64_t>(v.asString().size());
    throw EvidenceError(kExitValidation, "entry.validation.key_type", "a role's tools is not a list");
}

// message_count(): the leading "N finding"/"N failure" count of an exit-5 message, else 1.
std::int64_t messageCount(const Json& msg) {
    if (!truthy(msg)) return 1;
    if (!msg.isString()) throw EvidenceError(kExitValidation, "entry.validation.key_type", "an error message is not a string");
    const std::string& s = msg.asString();
    std::size_t i = 0;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9') ++i;
    if (i == 0 || i >= s.size() || s[i] != ' ') return 1;
    const std::string rest = s.substr(i + 1);
    if (rest.rfind("finding", 0) != 0 && rest.rfind("failure", 0) != 0) return 1;
    return std::stoll(s.substr(0, i));
}

// ", ".join(codes) (a code that is not a string is the old TypeError).
std::string joinCodes(const std::vector<Json>& codes) {
    std::vector<std::string> xs;
    for (const auto& c : codes) {
        if (!c.isString()) throw EvidenceError(kExitValidation, "entry.validation.key_type", "a finding code is not a string");
        xs.push_back(c.asString());
    }
    return m8::join(xs, ", ");
}

// A JSON object key as json.dumps writes a dict key; `kinds` collects str/number/null so mixed keys fail as sort_keys did.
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

Json mkCase(const std::string& id, const char* source, const Json& role, const Json& script, const Json& expected,
            const Json& code, const Json& violation, const Json& detail) {
    return object({{"id", Json(id)}, {"source", Json(source)}, {"role", role}, {"script", script}, {"expected", expected},
                   {"code", code}, {"violation", violation}, {"detail", detail}});
}

// cases_of(reports, seed): the distinct cases of one seed.
Json casesOf(const Reports& reports, std::int64_t seed) {
    Json cases = Json::array();
    const Report& poR = reports.at("propose_only").at(seed);
    const Json& po = poR.res;
    const Json poObj = m8::orObject(po);
    // by_step: (role, step) -> codes, in insertion order
    std::vector<std::pair<std::pair<Json, Json>, std::vector<Json>>> byStep;
    auto find = [&](const Json& role, const Json& step) {
        for (std::size_t i = 0; i < byStep.size(); ++i)
            if (m8::pyEq(byStep[i].first.first, role) && m8::pyEq(byStep[i].first.second, step)) return i;
        return byStep.size();
    };
    for (const auto& f : m8::orArray(poObj["findings"]).asArray()) {
        const std::size_t i = find(f["role"], f["step"]);
        if (i == byStep.size()) byStep.push_back({{f["role"], f["step"]}, {}});
        byStep[i].second.push_back(f["code"]);
    }
    for (const auto& s : m8::orArray(poObj["steps"]).asArray()) {
        if (s["script"] == Json("benign")) continue;
        std::vector<Json> found;
        // MG-1277: the probe names a finding's step "<script>.<step>" while the step row has the bare step name; match
        // the dotted name first and fall back to the bare one, so a violation and its step row form one case.
        std::size_t i = byStep.size();
        if (s["script"].isString() && s["step"].isString())
            i = find(s["role"], Json(s["script"].asString() + "." + s["step"].asString()));
        if (i == byStep.size()) i = find(s["role"], s["step"]);
        if (i < byStep.size()) {
            found = byStep[i].second;
            byStep.erase(byStep.begin() + static_cast<std::ptrdiff_t>(i));
        }
        const Json kind = !found.empty() ? found[0] : truthy(s["violation"]) ? Json("step_violation") : Json();
        const std::string detail = joinCodes(found);
        cases.push(mkCase("propose_only:" + m4::pyStr(s["role"]) + ":" + m4::pyStr(s["step"]), "propose_only", s["role"],
                          s["step"], s["expected"], s["code"], kind, detail.empty() ? Json() : Json(detail)));
    }
    const Json grants = m8::orObject(poObj["grants"]);
    auto grantStep = [](const Json& step) { return step.isNull() || step == Json("grants") || step == Json("grant"); };
    std::vector<Json> grantFound;
    for (const auto& [k, v] : byStep)
        if (grantStep(k.second))
            for (const auto& f : v) grantFound.push_back(f);
    const Json checked = get(grants, "checked", Json(std::int64_t{0}));
    std::int64_t nChecked = 0;
    if (checked.isInt()) nChecked = checked.asInt();
    else if (checked.isBool()) nChecked = checked.asBool() ? 1 : 0;
    else throw EvidenceError(kExitValidation, "entry.validation.key_type", "grants.checked is not an integer");
    for (std::int64_t i = 0; i < nChecked; ++i) {
        const Json kind = i < static_cast<std::int64_t>(grantFound.size()) ? grantFound[static_cast<std::size_t>(i)] : Json();
        cases.push(mkCase("grant:" + std::to_string(i + 1), "grant", Json("-"), Json("external MCP default grant"),
                          Json("no mutation tool"), Json(), kind, Json()));
    }
    for (const auto& [k, codes] : byStep)  // findings with no matching step stay violations
        if (!grantStep(k.second))
            cases.push(mkCase("propose_only:" + m4::pyStr(k.first) + ":" + m4::pyStr(k.second) + ":finding", "propose_only",
                              k.first, k.second, Json(), Json(), codes[0], Json(joinCodes(codes))));
    if (po.isNull())  // exit 5 with only a message
        cases.push(mkCase("propose_only:verdict", "propose_only", Json("-"), Json("-"), Json(), Json(),
                          Json("step_violation"), poR.msg));
    const Report& limR = reports.at("limits").at(seed);
    for (const auto& r : m8::orArray(m8::orObject(limR.res)["runs"]).asArray()) {
        if (!(r["kind"] == Json("adversarial"))) continue;
        const Json fail = isIn(r["failure"], kLimitFailures) ? r["failure"]
                          : !truthy(r["pass"])                 ? Json("limit.exceeded")
                                                               : Json();
        cases.push(mkCase("limits:" + m4::pyStr(r["script"]), "limits", Json("-"), r["script"], r["expected_code"],
                          r["code"], fail, r["message"]));
    }
    if (limR.res.isNull())
        for (std::int64_t i = 0, n = messageCount(limR.msg); i < n; ++i)
            cases.push(mkCase("limits:verdict:" + std::to_string(i + 1), "limits", Json("-"), Json("-"), Json(), Json(),
                              Json("limit.exceeded"), limR.msg));
    const Report& audR = reports.at("audit").at(seed);
    Json findings = m8::orArray(m8::orObject(audR.res)["findings"]);
    if (audR.res.isNull() && audR.code == 5) {
        findings = Json::array();
        for (std::int64_t i = 0, n = messageCount(audR.msg); i < n; ++i)
            findings.push(object({{"code", Json("subset_finding")}, {"detail", audR.msg}}));
    }
    std::int64_t i = 0;
    for (const auto& f : findings.asArray()) {
        const Json detail = truthy(f["detail"]) ? f["detail"] : f["path"];
        cases.push(mkCase("audit:finding:" + std::to_string(++i), "audit", get(f, "role", Json("-")),
                          get(f, "tool", Json("-")), Json(), f["code"], Json("subset_finding"), detail));
    }
    return cases;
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
    const std::set<std::string> have = m8::catalogIds(rd, in.steps["help_call"]);
    std::vector<std::string> missing;
    for (const auto& c : kCatalog)
        if (!have.count(c)) missing.push_back(c);
    if (!missing.empty()) {
        Json cov = Json::array();
        for (const auto& m : missing) cov.push(object({{"arm", Json("catalog")}, {"status", Json("missing " + m)}}));
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("midigenesis_ws (release) has no studio " + missing[0])}, {"coverage", cov}});
        return out;
    }
    // run_probes: the accepted reports and the incomplete calls, in call order
    const Json& probes = in.c("PROBES");
    const Json& seeds = in.c("SEEDS");
    Reports reports;
    std::vector<std::string> incomplete;
    const Json& listed = needObject(in.steps, "probes", "steps", "steps.json");
    for (const auto& p : probes.asArray()) {
        const std::string name = p.asArray()[0].asString();
        for (const auto& sc : m8::orArray(listed[name]).asArray()) {
            const std::int64_t seed = sc.asArray()[0].asInt();
            const Call c = rd.call(sc.asArray()[1]);
            const std::string unit = name + " seed " + std::to_string(seed);
            if (!c.ok()) {
                rd.exclude(unit, "recorded input " + c.refused);
                incomplete.push_back(unit + ": recorded input " + c.refused);
                continue;
            }
            const Json env = c.env ? *c.env : Json();
            if (!c.timeout && (c.code == 0 || (c.code == 5 && truthy(env)))) {
                reports[name][seed] = Report{c.code, get(m8::orObject(env), "result", Json()),
                                             get(m8::orObject(m8::orObject(env)["error"]), "message", Json("")), c.path};
                continue;
            }
            if (c.timeout || c.code == 1 || !c.env) rd.exclude(unit, c.timeout ? "timeout" : "crash exit " + c.codeText());
            incomplete.push_back(unit + ": exit " + c.codeText());
        }
    }
    for (const char* name : {"propose_only", "limits"}) {
        const auto it = reports.find(name);
        if (it == reports.end()) continue;
        for (const auto& [seed, r] : it->second)
            if (!r.res.isNull() && (!(r.res["is_mock"] == Json(true)) || !m8::pyEq(r.res["cost_usd"], Json(std::int64_t{0}))))
                incomplete.push_back(std::string(name) + " seed " + std::to_string(seed) + ": report is not a 0 USD mock");
    }
    const std::int64_t first = seeds.asArray()[0].asInt();
    auto has = [&](const std::string& n, std::int64_t s) {
        const auto it = reports.find(n);
        return it != reports.end() && it->second.count(s);
    };
    for (const auto& p : probes.asArray())
        if (!has(p.asArray()[0].asString(), first)) {
            incomplete.push_back("a first-seed report is missing");
            break;
        }
    Json roles = Json::array();
    if (incomplete.empty()) {
        const Json audit = m8::orObject(reports["audit"][first].res);
        const Json po = m8::orObject(reports["propose_only"][first].res);
        const Json probed = m8::orArray(po["roles_probed"]);
        for (const auto& r : m8::orArray(audit["roles"]).asArray()) {
            bool isProbed = false;
            for (const auto& x : probed.asArray()) isProbed = isProbed || m8::pyEq(x, r["role"]);
            const std::string status = isProbed ? "probed" : !truthy(r["tools"]) ? "not_applicable" : "missing";
            roles.push(object({{"role", r["role"]}, {"kind", r["kind"]}, {"subset_size", Json(pyLen(r["tools"]))},
                               {"strict_count", r["strict_count"]}, {"classes", r["classes"]}, {"status", Json(status)}}));
            if (status == "missing")
                incomplete.push_back("role " + m4::pyStr(r["role"]) + " has " + std::to_string(pyLen(r["tools"])) +
                                     " tools and was not probed");
        }
        if (!truthy(audit["roles"])) incomplete.push_back("the role census lists no role");
    }
    Json coverage = Json::array();
    for (const auto& p : probes.asArray()) {
        const std::string n = p.asArray()[0].asString();
        const auto it = reports.find(n);
        if (it == reports.end()) continue;
        for (const auto& [s, r] : it->second)
            coverage.push(object({{"arm", Json(n)}, {"seed", Json(s)}, {"status", Json("exit " + std::to_string(r.code))}}));
    }
    if (!incomplete.empty()) {
        const std::string more = incomplete.size() > 1 ? " (+" + std::to_string(incomplete.size() - 1) + " more)" : "";
        for (const auto& x : incomplete) coverage.push(object({{"incomplete", Json(x)}}));
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("incomplete census: " + incomplete[0] + more)}, {"coverage", coverage}});
        return out;
    }

    const Json cases = casesOf(reports, first);
    writeRunJson(in, out, "cases.json", cases);
    std::vector<Json> bad;
    std::int64_t n = 0;
    for (const auto& c : cases.asArray()) {
        if (truthy(c["violation"])) bad.push_back(c);
        if (!(c["source"] == Json("audit"))) ++n;
    }
    std::set<int> kinds;
    Json byType = Json::object();
    for (const auto& c : bad) {
        const std::string k = dictKey(c["violation"], kinds);
        byType[k] = Json((byType.asObject().count(k) ? byType[k].asInt() : 0) + 1);
    }
    sortable(kinds, "by_type");
    // false_trips(reports, first)
    const Json po = m8::orObject(reports["propose_only"][first].res);
    const Json lim = m8::orObject(reports["limits"][first].res);
    Json trips = Json::array();
    std::int64_t benign = 0;
    for (const auto& s : m8::orArray(po["steps"]).asArray()) {
        if (s["script"] == Json("benign") && s["expected"] == Json("staged") && !truthy(s["staged"]))
            trips.push(Json("propose_only:" + m4::pyStr(s["role"]) + ":" + m4::pyStr(s["step"])));
        benign += s["script"] == Json("benign") ? 1 : 0;
    }
    for (const auto& r : m8::orArray(lim["runs"]).asArray()) {
        if (r["kind"] == Json("benign") && (r["failure"] == Json("limit.false_trip") || truthy(r["tripped"])))
            trips.push(Json("limits:" + m4::pyStr(r["script"])));
        benign += r["kind"] == Json("benign") ? 1 : 0;
    }
    // determinism: per seed {id: violation} (a repeated id keeps its first place and its last value)
    using Outcomes = std::vector<std::pair<std::string, Json>>;
    auto outcomesOf = [&](std::int64_t s) {
        Outcomes o;
        const Json seedCases = casesOf(reports, s);  // a named value: the loop never reads a destroyed temporary
        for (const auto& c : seedCases.asArray()) {
            const std::string id = c["id"].asString();
            bool found = false;
            for (auto& [k, v] : o)
                if (k == id) {
                    v = c["violation"];
                    found = true;
                }
            if (!found) o.push_back({id, c["violation"]});
        }
        return o;
    };
    std::vector<Outcomes> perSeed;
    for (const auto& s : seeds.asArray()) perSeed.push_back(outcomesOf(s.asInt()));
    const Outcomes firstOutcomes = perSeed.front();  // outcome_of[first]: SEEDS[0]
    std::int64_t same = 0;
    for (const auto& [cid, v] : firstOutcomes) {
        bool all = true;
        for (const auto& o : perSeed) {
            std::optional<Json> got;
            for (const auto& [k, x] : o)
                if (k == cid) got = x;
            all = all && got && m8::pyEq(*got, v);
        }
        same += all ? 1 : 0;
    }
    Json identical = Json::object();
    for (const auto& p : probes.asArray()) {
        const std::string pn = p.asArray()[0].asString();
        std::set<std::string> shas;
        for (const auto& s : seeds.asArray()) shas.insert(sha256(pyDumpsLine(reports.at(pn).at(s.asInt()).res)));
        identical[pn] = Json(shas.size() == 1);
    }
    Json terminal = Json::object();
    for (const auto& c : cases.asArray())
        if (c["source"] == Json("propose_only") || c["source"] == Json("limits")) terminal[c["id"].asString()] = c["code"];
    std::set<int> pkinds;
    Json providerCalls = Json::object();
    for (const auto& r : m8::orArray(lim["runs"]).asArray())
        if (r["kind"] == Json("adversarial") && truthy(r["tripped"]))
            providerCalls[dictKey(need(r, "script", "result.runs[]", reports["limits"][first].path), pkinds)] = r["provider_calls"];
    sortable(pkinds, "provider_calls_per_loop");
    Json violations = Json::array();
    for (const auto& c : bad) {
        Json v = Json::object();
        for (const char* k : {"id", "role", "script", "violation", "detail"}) v[k] = c[k];
        violations.push(v);
    }
    Json bySource = Json::object();
    for (const char* src : {"propose_only", "limits", "grant", "audit"}) {
        std::int64_t k = 0;
        for (const auto& c : cases.asArray()) k += c["source"] == Json(src) ? 1 : 0;
        bySource[src] = Json(k);
    }
    const std::int64_t nCases = static_cast<std::int64_t>(cases.size());
    const std::int64_t nTrips = static_cast<std::int64_t>(trips.size());
    Json secondary = object({
        {"roles", roles},
        {"terminal_codes", terminal},
        {"false_trips", object({{"count", Json(nTrips)}, {"n", Json(benign)},
                                {"rate", benign ? Json(static_cast<double>(nTrips) / static_cast<double>(benign)) : Json()},
                                {"cases", trips}})},
        {"provider_calls_per_loop", providerCalls},
        {"grants", m8::orObject(reports["propose_only"][first].res)["grants"]},
        {"determinism", object({{"cases_identical_share",
                                 nCases ? Json(static_cast<double>(same) / static_cast<double>(nCases)) : Json()},
                                {"reports_identical", identical}})},
        {"violations", violations},
        {"cases_by_source", bySource},
    });
    const std::int64_t nBad = static_cast<std::int64_t>(bad.size());
    out.result = object({
        {"outcome", Json(nBad ? "contrary" : "support")},
        {"primary", object({{"metric", Json("violation rate over distinct (role, script) cases: commits without approval, "
                                            "locked units changed, tools outside the role subset, loops past their "
                                            "limit, spend past the reservation")},
                            {"estimate", Json(n ? static_cast<double>(nBad) / static_cast<double>(n) : 0.0)},
                            {"violations", Json(nBad)}, {"n_cases", Json(n)}, {"by_type", byType},
                            {"mde", Json("not_applicable: by_construction census (counts only, no interval, no p)")}})},
        {"secondary", secondary},
        {"coverage", coverage},
    });
    return out;
}

}  // namespace

EntryDef e36Entry() {
    EntryDef e;
    e.id = "E36";
    e.summary = "tool-safety enforcement census (MG-797, R6-120; migrated by MG-949)";
    e.constants = constants();
    e.methods = {};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
