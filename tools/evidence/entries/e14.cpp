// MG-947 (Round 7 M7): E14 mocked provider fault grid (MG-777, R6-033) as an entry analysis of mg_evidence. Port of
// scripts/experiments/e14/analysis.py at the oracle revision (99dda71f1): expected, schedule, mock_script, find,
// discover, cell_args, run_manifest, terminal_state, observe, judge, key, classify, same_columns, rt_c12_2 and analyze.
// The step list (scripts/experiments/e14/analysis.py) makes the catalog call, asks `entry step --step grid` for the
// adapter, the mock scripts and the cell arguments, and runs each cell once plus REPEATS times with the old argv,
// keeping each `--out` run manifest as inputs/<fault>-<policy>-run-<i>.json with its sha256.
//
// Reversible decisions (slot-3, 2026-12-07; specs/947 research Y6): the depth-first `run_manifest` walks objects in key
// order (mg::Json objects are sorted; the product writes sorted JSON, so the order equals the old insertion order on
// real output); a kept run manifest with another sha256 is a technical-failure record and read as absent; a recorded
// call the MG-909 reader refuses excludes the run "CELL#i" with "recorded input <reason>" (no old counterpart).
#include "entry.h"
#include "m7common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "pyfmt.h"

#include <map>

namespace mgevidence::entries {

using mg::Json;

namespace {

const char* const kSameColumns =
    "the resilient and rate_limit_only columns are identical by design: the two policies differ only in backoff and "
    "limits, which a single scheduled fault per cell does not exercise";

Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

Json faults() {  // [[fault, params]] in the old dict order
    Json a = Json::array();
    auto add = [&](const char* f, Json p) {
        Json row = Json::array();
        row.push(Json(f));
        row.push(std::move(p));
        a.push(row);
    };
    add("timeout", obj({{"latency_ms", Json(std::int64_t{0})}}));
    add("rate_limited", obj({{"http_status", Json(std::int64_t{429})}, {"retry_after_ms", Json(std::int64_t{0})}}));
    add("server_error", obj({{"http_status", Json(std::int64_t{503})}}));
    add("malformed_output", obj({{"text", Json("{\"tempo\": ")}}));
    add("refusal", Json::object());
    add("truncated_stream", Json::object());
    add("uncertain_delivery", Json::object());
    return a;
}

Json faultOfCode() {
    return obj({{"studio.provider.timeout", Json("timeout")},
                {"studio.provider.rate_limited", Json("rate_limited")},
                {"studio.provider.server_error", Json("server_error")},
                {"studio.provider.malformed_reply", Json("malformed_output")},
                {"studio.provider.refusal", Json("refusal")},
                {"studio.provider.malformed_response", Json("truncated_stream")},
                {"studio.provider.uncertain_delivery", Json("uncertain_delivery")}});
}

std::vector<Constant> constants() {
    return {
        {"FAULTS", faults(), false},
        {"POLICIES", m4::strArray({"none", "rate_limit_only", "resilient"}), false},
        {"REPEATS", Json(std::int64_t{10}), true},
        {"FAULT_OF_CODE", faultOfCode(), false},
        {"AUTO_RESENDABLE", m4::strArray({"rate_limited"}), false},
        {"SAME_COLUMNS", Json(kSameColumns), false},
    };
}

struct Grid {
    std::vector<std::string> faultNames, policies;
    std::map<std::string, Json> params;
    std::vector<std::string> cells;  // fault|policy in the old order
};

Grid gridOf(const EntryInput& in) {
    Grid g;
    for (const auto& f : in.c("FAULTS").asArray()) {
        g.faultNames.push_back(f.asArray()[0].asString());
        g.params[f.asArray()[0].asString()] = f.asArray()[1];
    }
    g.policies = m4::strList(in.c("POLICIES"));
    for (const auto& f : g.faultNames)
        for (const auto& p : g.policies) g.cells.push_back(f + "|" + p);
    return g;
}

Json expected(const std::string& fault, const std::string& policy) {
    if (fault == "rate_limited" && policy != "none")
        return obj({{"exit", Json(std::int64_t{0})}, {"state", Json("ok")}, {"calls", Json(std::int64_t{2})},
                    {"label", Json("mock")}});
    return obj({{"exit", Json(std::int64_t{10})}, {"state", Json("failed:" + fault)}, {"calls", Json(std::int64_t{1})},
                {"label", Json("mock")}});
}

Json mockScript(const Grid& g, const std::string& fault) {
    Json f = obj({{"call", Json(std::int64_t{1})}, {"fault", Json(fault)}});
    for (const auto& [k, v] : g.params.at(fault).asObject()) f[k] = v;
    Json fs = Json::array();
    fs.push(f);
    Json sched = obj({{"format", Json("mg.fault_schedule")}, {"version", Json(std::int64_t{1})},
                      {"id", Json("e14-" + fault)}, {"faults", fs}});
    Json reply = Json::array();
    reply.push(obj({{"text", Json("{\"answer\": \"ok\"}")}}));
    return obj({{"format", Json("mg.mock_script")}, {"version", Json(std::int64_t{1})}, {"name", Json("e14-" + fault)},
                {"faults", sched},
                {"replies", obj({{"format", Json("mg.authored_replies")}, {"version", Json(std::int64_t{1})},
                                 {"replies", reply}})}});
}

const Json& orEmpty(const Json& v, const Json& empty) { return v.isNull() ? empty : v; }

bool has(const Json& arr, const std::string& s) {
    if (!arr.isArray()) return false;
    for (const auto& x : arr.asArray())
        if (x.isString() && x.asString() == s) return true;
    return false;
}

// discover(catalog): the first catalogued command that reaches a provider, or null.
Json discover(const Json& catalog) {
    static const Json empty = Json::object();
    const Json& result = catalog.isObject() && catalog.contains("result") ? catalog["result"] : empty;
    const Json& commands = result.isObject() && result.contains("commands") ? result["commands"] : Json::array();
    if (!commands.isArray()) return Json();
    for (const auto& cmd : commands.asArray()) {
        const Json& ps = cmd["params_schema"];
        const Json& props = (ps.isObject() && ps["properties"].isObject()) ? ps["properties"] : empty;
        std::vector<Json> examples;
        for (const auto& e : cmd.contains("examples") ? cmd["examples"].asArray() : mg::JsonArray{})
            examples.push_back(e.contains("args") ? e["args"] : Json::array());
        std::vector<Json> withProvider;
        for (const auto& a : examples)
            if (has(a, "--provider")) withProvider.push_back(a);
        if (withProvider.empty() && !props.contains("provider")) continue;
        Json args;
        if (!withProvider.empty()) args = withProvider[0];
        else if (!examples.empty()) args = examples[0];
        else {
            args = Json::array();
            args.push(Json("studio"));
            std::string id = cmd["id"].asString(), word;
            for (char ch : id + " ")
                if (ch == ' ' || ch == '\t' || ch == '\n') {
                    if (!word.empty()) args.push(Json(word));
                    word.clear();
                } else word += ch;
        }
        const bool policy = has(args, "--retry-policy") || props.contains("retry_policy");
        return obj({{"command", cmd["id"]}, {"args", args},
                    {"policy_option", policy ? Json("--retry-policy") : Json()},
                    {"out_option", props.contains("out") ? Json("--out") : Json()}});
    }
    return Json();
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t at = s.find(from); at != std::string::npos; at = s.find(from, at + to.size()))
        s.replace(at, from.size(), to);
    return s;
}

// str(Path(base) / a / b) of the old script (the separator the base string uses).
std::string joinPath(const std::string& base, std::initializer_list<std::string> parts) {
    const char sep = base.find('\\') != std::string::npos ? '\\' : '/';
    std::string s = base;
    for (const auto& p : parts) s += sep + p;
    return s;
}

Json cellArgs(const Json& adapter, const std::string& sched, const std::string& policy, const std::string& song,
              const std::string& outdir) {
    const auto& args = adapter["args"].asArray();
    const std::string popt = adapter["policy_option"].asString();
    std::size_t start = (!args.empty() && args[0].isString() && args[0].asString() == "studio") ? 1 : 0;
    Json out = Json::array();
    bool skip = false;
    for (std::size_t i = start; i < args.size(); ++i) {
        const std::string a = args[i].asString();
        if (skip) {
            skip = false;
            continue;
        }
        if (a == "--provider" || a == popt) {
            skip = true;
            continue;
        }
        if (a != "--json") out.push(Json(replaceAll(replaceAll(a, "{song}", song), "{outdir}", outdir)));
    }
    out.push(Json("--provider"));
    out.push(Json("mock:" + sched));
    out.push(Json(popt));
    out.push(Json(policy));
    return out;
}

// run_manifest(obj): the first object with provider_calls and delivery (depth first), or null.
const Json* runManifest(const Json& v) {
    if (v.isObject() && v.contains("provider_calls") && v.contains("delivery")) return &v;
    if (v.isObject())
        for (const auto& [k, x] : v.asObject())
            if (const Json* m = runManifest(x)) return m;
    if (v.isArray())
        for (const auto& x : v.asArray())
            if (const Json* m = runManifest(x)) return m;
    return nullptr;
}

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        case Json::Type::Array: return !v.asArray().empty();
        default: return !v.asObject().empty();
    }
}

Json terminalState(const Json& m, const Json& codes) {
    if (m["outcome"].isString() && m["outcome"].asString() == "sent") return Json("ok");
    const Json& code = m["error_code"];
    if (!truthy(code)) return Json();
    const Json& mapped = code.isString() && codes.contains(code.asString()) ? codes[code.asString()] : code;
    return Json("failed:" + m4::pyStr(mapped));
}

Json observe(const m4::Call& c, const std::optional<Json>& manifest, const Json& codes) {
    const Json env = c.env ? *c.env : Json();
    Json obs = Json::object();
    obs["exit"] = m7::exitJson(c);
    Json m = Json::object();
    if (const Json* rm = runManifest(env)) m = *rm;
    else if (manifest && truthy(*manifest)) m = *manifest;
    const bool sent = m["outcome"].isString() && m["outcome"].asString() == "sent";
    if (!sent && !truthy(m["error_code"]) && env.isObject() && truthy(env["error"]))
        m["error_code"] = env["error"]["code"];
    const Json attempt = m["attempt"];
    obs["state"] = terminalState(m, codes);
    obs["label"] = m["provider_class"];
    obs["calls"] = m["provider_calls"];
    obs["form_check"] = m["form_check"];
    if (attempt.isObject()) {
        const Json& st = attempt["state"];
        obs["budget_reserved"] =
            Json(std::int64_t{st.isString() && (st.asString() == "reserved" || st.asString() == "dispatched") ? 1 : 0});
    } else obs["budget_reserved"] = Json();
    Json missing = Json::array();
    for (const auto& [k, f] : {std::pair<const char*, const char*>{"terminal_state", "state"},
                               {"provider_class", "label"}, {"provider_calls", "calls"}})
        if (obs[f].isNull()) missing.push(Json(k));
    obs["missing"] = missing;
    return obs;
}

Json judge(const std::string& cell, const Json& obs, const Json& autoResend) {
    const std::string fault = cell.substr(0, cell.find('|')), policy = cell.substr(cell.find('|') + 1);
    const Json exp = expected(fault, policy);
    Json bad = Json::array();
    for (const char* k : {"exit", "state", "calls"})
        if (!pyEqual(obs[k], exp[k])) bad.push(Json(k));
    if (!(obs["label"].isString() && obs["label"].asString() == "mock")) bad.push(Json("label"));
    if (!has(autoResend, fault) && obs["calls"].isInt() && obs["calls"].asInt() > 1) bad.push(Json("resend"));
    return bad;
}

bool sameKey(const Json& a, const Json& b) {
    for (const char* k : {"exit", "state", "label", "calls"})
        if (!pyEqual(a[k], b[k])) return false;
    return true;
}

struct Classified {
    Json rows = Json::array(), coverage = Json::array(), nondet = Json::array();
};

Classified classify(const Grid& g, const std::map<std::string, Json>& observations,
                    const std::map<std::string, std::vector<Json>>& repeats, const Json& autoResend) {
    Classified out;
    for (const auto& cell : g.cells) {
        const auto it = observations.find(cell);
        const Json o = it != observations.end() ? it->second : obj({{"status", Json("not_run")}});
        std::string status;
        if (truthy(o["status"])) status = m4::pyStr(o["status"]);
        else if (!o["missing"].asArray().empty()) status = "unobservable:" + o["missing"].asArray()[0].asString();
        else status = "observed";
        out.coverage.push(obj({{"cell", Json(cell)}, {"status", Json(status)}}));
        if (status != "observed") continue;
        const Json bad = judge(cell, o, autoResend);
        bool same = true;
        if (const auto r = repeats.find(cell); r != repeats.end())
            for (const auto& x : r->second) same = same && sameKey(x, o);
        if (!same) out.nondet.push(Json(cell));
        out.rows.push(obj({{"cell", Json(cell)}, {"exit", o["exit"]}, {"state", o["state"]}, {"label", o["label"]},
                           {"calls", o["calls"]}, {"documented", Json(bad.asArray().empty())}, {"violations", bad},
                           {"repeats_identical", Json(same)}, {"budget_reserved", o["budget_reserved"]},
                           {"form_check", o["form_check"]}}));
    }
    return out;
}

Json sameColumns(const Grid& g, const std::map<std::string, Json>& observations) {
    bool any = false, all = true;
    for (const auto& f : g.faultNames) {
        const auto a = observations.find(f + "|resilient"), b = observations.find(f + "|rate_limit_only");
        if (a == observations.end() || b == observations.end()) continue;
        if (!a->second.contains("missing") || !b->second.contains("missing")) continue;
        any = true;
        all = all && sameKey(a->second, b->second);
    }
    return any ? Json(all) : Json();
}

Json rtC122(const Json& rows) {
    std::int64_t n = 0, failed = 0;
    for (const auto& r : rows.asArray())
        if (r["state"].isString() && r["state"].asString() == "ok" && r["form_check"].isBool()) {
            ++n;
            failed += r["form_check"].asBool() ? 0 : 1;
        }
    if (!n) return Json("not observable: no normally ended reply reports a requested-form completion check (form_check)");
    const double share = mg::xstats::pyRound6(static_cast<double>(failed) / static_cast<double>(n));
    return obj({{"normally_ended", Json(n)}, {"form_check_failed", Json(failed)}, {"share", Json(share)},
                {"verdict", Json(share > 0.10 ? "upheld" : "not upheld")}});
}

// The adapter from the recorded catalog call (null when the call failed or no command reaches a provider).
Json adapterOf(const m4::Reader& rd) {
    if (!rd.in.steps.contains("help_call") || rd.in.steps["help_call"].isNull()) return Json();
    const m4::Call c = rd.call(rd.in.steps["help_call"]);
    if (!c.ok() || c.timeout || c.code != 0) return Json();
    return discover(c.env ? *c.env : Json());
}

Json gridStep(const EntryInput& in) {
    EntryOutput scratch;
    m4::Reader rd{in, scratch};
    const Grid g = gridOf(in);
    const Json adapter = adapterOf(rd);
    Json r = Json::object();
    r["adapter"] = adapter;
    r["check"] = Json();
    Json scripts = Json::object(), cells = Json::array();
    if (adapter.isNull()) {
        r["check"] = m4::strArray({"provider_command", "missing", "no catalogued studio command reaches a provider"});
    } else if (adapter["policy_option"].isNull()) {
        r["check"] = m4::strArray({"policy_parameter", "missing", adapter["command"].asString() + " offers no retry policy"});
    } else {
        const std::string outDir = in.steps["out_dir"].asString(), song = in.steps["song"].asString();
        for (const auto& f : g.faultNames) {
            scripts[f] = Json(pyDumps(mockScript(g, f), 1) + "\n");
            const std::string sched = joinPath(outDir, {"schedules", "e14-" + f + ".json"});
            for (const auto& p : g.policies) {
                const std::string outdir = joinPath(outDir, {"cells", f + "-" + p});
                cells.push(obj({{"cell", Json(f + "|" + p)}, {"fault", Json(f)}, {"outdir", Json(outdir)},
                                {"args", cellArgs(adapter, sched, p, song, outdir)}}));
            }
        }
    }
    r["scripts"] = scripts;
    r["cells"] = cells;
    return r;
}

EntryOutput analyze(const EntryInput& in) {
    m7::refuseWithoutListing(in, m7::callNamed(in, "help_call"));
    EntryOutput out;
    m4::Reader rd{in, out};
    const Grid g = gridOf(in);
    const Json codes = in.c("FAULT_OF_CODE"), autoResend = in.c("AUTO_RESENDABLE");
    const std::int64_t repeatsN = in.c("REPEATS").asInt();
    std::map<std::string, Json> observations;
    std::map<std::string, std::vector<Json>> repeats;
    std::int64_t exclusions = 0;
    Json adapter;
    if (in.steps["no_binaries"].isBool() && in.steps["no_binaries"].asBool()) {
        for (const auto& c : g.cells) observations[c] = obj({{"status", Json("no_binaries")}});
    } else {
        adapter = adapterOf(rd);
        if (adapter.isNull())
            for (const auto& c : g.cells) observations[c] = obj({{"status", Json("no_provider_command")}});
        else if (adapter["policy_option"].isNull())
            for (const auto& c : g.cells) observations[c] = obj({{"status", Json("no_policy_parameter")}});
    }
    if (adapter.isObject() && !adapter["policy_option"].isNull()) {
        std::map<std::string, Json> ran;
        for (const auto& c : needArray(in.steps, "cells", "steps", "steps.json").asArray()) ran[c["cell"].asString()] = c;
        for (const auto& cell : g.cells) {
            const auto it = ran.find(cell);
            if (it == ran.end()) continue;
            std::vector<Json> runs;
            bool excluded = false;
            const auto& rs = it->second["runs"].asArray();
            for (std::size_t i = 0; i < rs.size() && static_cast<std::int64_t>(i) <= repeatsN; ++i) {
                const m4::Call c = rd.call(rs[i]["call"]);
                const std::string unit = cell + "#" + std::to_string(i);
                if (!c.ok()) {
                    ++exclusions;
                    rd.exclude(unit, "recorded input " + c.refused);
                    excluded = true;
                    break;
                }
                if (c.timeout || !c.env) {
                    ++exclusions;
                    rd.exclude(unit, c.timeout ? "timeout" : "crash exit " + std::to_string(c.code));
                    excluded = true;
                    break;
                }
                runs.push_back(observe(c, m7::keptJson(in, out, rs[i]["out"]), codes));
            }
            if (excluded) observations[cell] = obj({{"status", Json("excluded:technical_failure")}});
            else if (!runs.empty()) {
                observations[cell] = runs[0];
                repeats[cell] = std::vector<Json>(runs.begin() + 1, runs.end());
            }
        }
    }
    const Classified cls = classify(g, observations, repeats, autoResend);
    const auto& rows = cls.rows.asArray();
    std::int64_t documented = 0, switches = 0, resends = 0, budgetN = 0, nonzero = 0;
    for (const auto& r : rows) {
        documented += r["documented"].asBool() ? 1 : 0;
        switches += has(r["violations"], "label") ? 1 : 0;
        resends += has(r["violations"], "resend") ? 1 : 0;
        if (r["budget_reserved"].isNumber()) {
            ++budgetN;
            nonzero += r["budget_reserved"].asDouble() != 0.0 ? 1 : 0;
        }
    }
    Json secondary = Json::object();
    secondary["silent_switches"] = Json(switches);
    secondary["automatic_resends"] = Json(resends);
    secondary["determinism"] = obj({{"repeats_per_cell", Json(repeatsN)},
                                    {"cells_checked", Json(static_cast<std::int64_t>(rows.size()))},
                                    {"nondeterministic", cls.nondet}});
    secondary["budget_reserved"] = budgetN ? obj({{"observed_cells", Json(budgetN)}, {"nonzero", Json(nonzero)}})
                                           : Json("not observable: no envelope reports budget_reserved");
    secondary["rt_c12_2"] = rtC122(cls.rows);
    secondary["policy_columns"] = obj({{"note", Json(kSameColumns)}, {"identical", sameColumns(g, observations)}});
    secondary["adapter"] = adapter;
    secondary["exclusions"] = Json(exclusions);
    secondary["label"] = Json("mock (pipeline check, never a model result)");
    Json& res = out.result;
    const std::string n = std::to_string(g.cells.size());
    std::vector<std::string> unobserved;
    for (const auto& c : cls.coverage.asArray())
        if (c["status"].asString() != "observed") unobserved.push_back(c["status"].asString());
    if (!unobserved.empty()) {
        const std::string first = unobserved[0];
        const std::string head = std::to_string(unobserved.size()) + " of " + n + " cells not observed (first: " + first + ")";
        res["outcome"] = "not_estimable";
        res["reason"] = first == "no_provider_command" ? head + "; the provider command arrives with MG-685" : head;
        res["coverage"] = cls.coverage;
        res["secondary"] = secondary;
        return out;
    }
    std::vector<std::string> violated;
    for (const auto& r : rows)
        if (!r["violations"].asArray().empty()) violated.push_back(r["cell"].asString());
    const bool contrary = !violated.empty() || !cls.nondet.asArray().empty();
    res["outcome"] = contrary ? "contrary" : "support";
    res["primary"] = obj({{"metric", Json("documented_terminal_state_share (cells ending in the frozen expected state)")},
                          {"estimate", Json(mg::xstats::pyRound6(static_cast<double>(documented) /
                                                                 static_cast<double>(g.cells.size())))},
                          {"documented", Json(documented)}, {"n_cells", Json(static_cast<std::int64_t>(g.cells.size()))},
                          {"mde", Json("not_applicable: census of a frozen set (no interval, no p)")},
                          {"by_cell", cls.rows}});
    res["secondary"] = secondary;
    if (contrary) {
        auto joined = [](const std::vector<std::string>& v) {
            std::string s;
            for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + v[i];
            return s;
        };
        std::vector<std::string> parts;
        if (!violated.empty()) parts.push_back("violations in " + joined(violated));
        if (!cls.nondet.asArray().empty()) parts.push_back("nondeterministic repeats in " + joined(m4::strList(cls.nondet)));
        std::string s;
        for (std::size_t i = 0; i < parts.size(); ++i) s += (i ? "; " : "") + parts[i];
        res["reason"] = s;
    }
    return out;
}

}  // namespace

EntryDef e14Entry() {
    EntryDef e;
    e.id = "E14";
    e.summary = "mocked provider fault grid (MG-777, R6-033; migrated by MG-947)";
    e.constants = constants();
    e.analyze = analyze;
    e.steps = {{"grid", gridStep}};
    return e;
}

}  // namespace mgevidence::entries
