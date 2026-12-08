// E56 descriptive re-analysis of the MG-286 recorded arms (MG-811, R6-198; migrated by MG-944, Round 7 M5): the analysis
// of scripts/experiments/e56/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list lists the MG-286 sources absent from this checkout (corpus.missing_local_sources, as E04, E29, E57 and
// E58), records `studio corpus read --root R --kind cell` when none is absent, and asks
//   --stage plan   the cells to realise (id, prompt, plan file, seed and the brief text, the old
//                  json.dumps(corpus.brief_targets(a)) bytes) and the A4 cells to refine (shared accepted direct plan),
//                  or the not_estimable stop result
// what to call: per cell `snapshot` then, when written, `adherence --brief`; per refinable A4 cell `lab critique-loop
// --mode a1`. The full analysis replays the recorded calls with the old exclusion rules, judges tempo and metre from
// plan_vs_brief and the key by the MG-923 key_met port (notes-only realised key; the declared key for X8), and returns
// the old description: prompt-level ITT and per-protocol rates per arm, within-provider pairings (Hodges-Lehmann and its
// percentile bootstrap; no test, no p), A4, the census, the X8 rows, cells.json, arms.json and x8.json.
#include "attributes_common.h"
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <map>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using attr::truthy;

const Json kNull;
const Json& get(const Json& o, const std::string& key) { return o.isObject() && o.contains(key) ? o[key] : kNull; }
Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}
Json strs(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}
// str() of a value in an f-string: ints as digits, floats as repr, None.
std::string pyText(const Json& v) {
    if (v.isNull()) return "None";
    if (v.isBool()) return v.asBool() ? "True" : "False";
    if (v.isInt()) return std::to_string(v.asInt());
    if (v.isNumber()) return xs::pyRepr(v.asDouble());
    return xs::pyStr(v);
}

const char* const kLlmArms[4] = {"claude-direct-mgl", "claude-tools", "local-llm", "local-llm-tools"};  // corpus.LLM_ARMS
const char* const kFields[3] = {"tempo", "key", "metre"};
const char* const kPairings[2][2] = {{"claude-tools", "claude-direct-mgl"}, {"local-llm-tools", "local-llm"}};

std::vector<Constant> constants() {
    Json pairings = Json::array();
    for (const auto& p : kPairings) pairings.push(strs({p[0], p[1]}));
    Json x8 = Json::object();
    x8["claude-direct-mgl"] = strs({});
    x8["claude-direct-mgl"].push(Json(std::int64_t{28}));
    x8["claude-direct-mgl"].push(Json(std::int64_t{2}));
    x8["claude-tools"] = strs({});
    x8["claude-tools"].push(Json(std::int64_t{30}));
    x8["claude-tools"].push(Json(std::int64_t{0}));
    return {
        {"FIELDS", strs({"tempo", "key", "metre"}), false},
        {"PAIRINGS", pairings, false},
        {"X8_SEED", Json(std::int64_t{2026}), false},
        {"X8_ACCEPTED", x8, false},  // (accepted, failed) cells at seed 2026
        {"LLM_ARMS", strs({kLlmArms[0], kLlmArms[1], kLlmArms[2], kLlmArms[3]}), false},
        {"TUNING_SIDECAR", Json("scripts/experiments/prompt_attributes.json"), false},
    };
}

std::vector<std::string> deviations() {
    return {
        "E56 method note: the entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader now lives at "
        "scripts/experiments/corpus.py (folder renamed 2026-12-05).",
        "E56 method note: the entry names `studio reproduce` for re-realisation; it prints the SMF hash but writes no file, "
        "so the scored realisation comes from `studio snapshot` with the same plan and seed (equal SMF sha256).",
        "E56 method note: no `studio lab` mode is called A4; the MG-281 refinement A4 recorded is `studio lab critique-loop "
        "--mode a1` (default budget; the recorded A4 budget is not in the cells).",
    };
}

// json.dumps(corpus.brief_targets(a)): insertion order, default separators.
std::string briefText(const Json& a) {
    std::string s = "{\"schema\": \"midigenesis.r6.brief_targets.v1\", \"brief_id\": " + pyDumpsLine(get(a, "id"));
    for (const auto& [field, name] : {std::pair<const char*, const char*>{"tempo", "tempo_bpm"}, {"metre", "metre"}}) {
        const Json& f = get(a, field);
        if (!truthy(f)) continue;
        const bool text = get(f, "source").isString() && f["source"].asString() == "text";
        s += std::string(", \"") + name + "\": {\"value\": " + pyDumpsLine(get(f, "value")) +
             ", \"stated_in_text\": " + (text ? "true" : "false") + "}";
    }
    const Json& mode = get(get(a, "mode"), "value");
    if (truthy(get(a, "key_tonic")) && truthy(mode))
        s += ", \"key\": {\"value\": " + pyDumpsLine(Json(xs::pyStr(a["key_tonic"]["value"]) + " " + xs::pyStr(mode))) +
             ", \"stated_in_text\": true}";
    return s + "}";
}

Json optBool(const std::optional<bool>& b) { return b ? Json(*b) : Json(); }

double passes(const Json& v) {  // float(bool(stated) and all(stated))
    bool any = false, all = true;
    for (const auto& [k, x] : v.asObject())
        if (!x.isNull()) any = true, all = all && truthy(x);
    return any && all ? 1.0 : 0.0;
}

struct E56 {
    const EntryInput& in;
    EntryOutput& out;
    std::size_t next = 0;

    void exclude(const std::string& unit, const std::string& reason) {
        out.exclusions.push(obj({{"unit", Json(unit)}, {"reason", Json(reason)}}));
    }
    const Json& callsList() const {
        const Json& c = get(in.steps, "calls");
        if (!c.isArray()) throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json has no calls list");
        return c;
    }
    struct Rec {
        Json exit;
        std::optional<Json> env;
        std::string path;
    };
    Rec read(const Json& c, const std::string& what) const {
        const Json& n = get(c, "call");
        if (!n.isInt())
            throw EvidenceError(kExitRefused, "entry.refused.recorded.unlisted", "steps.json names no recorded call for " + what);
        auto e = in.recorded->envelopeOfCall(n.asInt());
        if (!e.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + e.refused, "recorded input " + e.path + " of " + what + ": " + e.refused);
        return {e.exit.isInt() ? e.exit : Json(), e.envelope, e.path};
    }
    Rec pop(const std::string& step, const std::string& unit) {
        const Json& calls = callsList();
        if (next >= calls.size())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json lists no " + step + " call for " + unit + " (missing call)");
        const Json& c = calls.asArray()[next++];
        if (get(c, "step").asString() != step || get(c, "unit").asString() != unit)
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json call " + std::to_string(next) + " is " + get(c, "step").asString() + " " +
                                    get(c, "unit").asString() + ", expected " + step + " " + unit);
        return read(c, step + " " + unit);
    }
    // the old crash rule: timeout, exit 1, or another exit without an envelope
    static bool crashed(const Rec& r) { return r.exit.isNull() || r.exit.asInt() == 1 || (r.exit.asInt() != 0 && !r.env); }
    static std::string crashText(const Rec& r) { return r.exit.isNull() ? "timeout" : "crash exit " + std::to_string(r.exit.asInt()); }

    std::vector<std::string> missing() const {
        std::vector<std::string> m;
        for (const auto& x : needArray(in.steps, "missing", "steps", "steps.json").asArray()) m.push_back(xs::pyStr(x));
        return m;
    }
    Json missingStop(const std::vector<std::string>& m) const {
        Json cov = Json::array();
        for (const auto& p : m) cov.push(obj({{"source_path", Json(p)}, {"present", Json(false)}}));
        return obj({{"outcome", Json("not_estimable")},
                    {"reason", Json("recorded sources absent from this checkout (" + std::to_string(m.size()) +
                                    "); no cell is synthesised")},
                    {"coverage", cov}});
    }

    std::vector<Json> records(const Rec& r) const {
        if (!r.exit.isInt() || r.exit.asInt() != 0 || !r.env)
            throw AnalysisError("RuntimeError", "studio corpus read: exit " +
                                                    (r.exit.isInt() ? std::to_string(r.exit.asInt()) : std::string("timeout")));
        std::vector<Json> v;
        for (const auto& rec : needArray(needObject(*r.env, "result", "", r.path), "records", "result", r.path).asArray()) {
            need(rec, "arm", "result.records[]", r.path);
            v.push_back(rec);
        }
        return v;
    }
    static bool llm(const Json& r) {
        return r["arm"].isString() && std::find(std::begin(kLlmArms), std::end(kLlmArms), r["arm"].asString()) != std::end(kLlmArms);
    }
    static bool is(const Json& r, const char* key, const char* value) { return get(r, key).isString() && r[key].asString() == value; }

    std::map<std::string, Json> attributes() const {
        const std::string rel = in.c("TUNING_SIDECAR").asString();
        const auto bytes = readBytes(in.root / pathFromUtf8(rel));
        if (!bytes) throw AnalysisError("FileNotFoundError", "[Errno 2] No such file or directory: '" + rel + "'");
        const auto doc = parseJson(*bytes);
        if (!doc) throw AnalysisError("JSONDecodeError", rel + " is not JSON");
        std::map<std::string, Json> m;
        for (const auto& a : needArray(*doc, "prompts", "", rel).asArray()) m[xs::pyStr(a["id"])] = a;
        return m;
    }
    static const Json& attrsOf(const std::map<std::string, Json>& attrs, const Json& prompt) {
        const auto f = attrs.find(xs::pyStr(prompt));
        if (f == attrs.end()) throw AnalysisError("KeyError", "'" + xs::pyStr(prompt) + "'");
        return f->second;
    }
    // A4 refinable: the shared plan's record when it is accepted, else nullptr.
    static const Json* shared(const std::map<std::string, const Json*>& byId, const Json& r) {
        const Json& s = get(r, "shares_plan_with");
        const auto f = byId.find(truthy(s) ? xs::pyStr(s) : std::string());
        return f == byId.end() || !is(*f->second, "grade", "bindable") ? nullptr : f->second;
    }

    EntryOutput stage() {
        Json& r = out.result;
        r = Json::object();
        const auto m = missing();
        if (!m.empty()) {
            r["stop"] = missingStop(m);
            r["check"] = strs({"recorded_sources", "missing", std::to_string(m.size()) + " listed source(s) absent from this checkout"});
            return out;
        }
        r["stop"] = Json();
        const auto& calls = callsList().asArray();
        if (calls.empty()) throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json lists no corpus call");
        const auto recs = records(read(calls[0], "corpus"));
        const auto attrs = attributes();
        std::map<std::string, const Json*> byId;
        for (const auto& x : recs) byId[xs::pyStr(get(x, "id"))] = &x;
        Json cells = Json::array(), a4 = Json::array();
        for (const auto& x : recs)
            if (llm(x) && !is(x, "reason", "mgl_sha256_mismatch") && is(x, "grade", "bindable"))
                cells.push(obj({{"id", x["id"]}, {"prompt", x["prompt"]}, {"plan_file", x["plan_file"]}, {"seed", x["seed"]},
                                {"brief_text", Json(briefText(attrsOf(attrs, x["prompt"])))}}));
        for (const auto& x : recs)
            if (is(x, "arm", "A4"))
                if (const Json* d = shared(byId, x))
                    a4.push(obj({{"id", x["id"]}, {"song", (*d)["plan_file"]}, {"seed", x["seed"]}}));
        r["cells"] = cells;
        r["a4"] = a4;
        return out;
    }

    // prompt_means(): per prompt the mean of the arm's non-null values, sorted by prompt.
    static std::map<std::string, double> promptMeans(const std::vector<Json>& rows, const std::string& arm, const char* key) {
        std::map<std::string, std::vector<double>> by;
        for (const auto& row : rows)
            if (row["arm"].asString() == arm && !row[key].isNull()) by[xs::pyStr(row["prompt"])].push_back(row[key].asDouble());
        std::map<std::string, double> m;
        for (const auto& [p, v] : by) m[p] = xs::mean(v);
        return m;
    }
    static Json rate(const std::map<std::string, double>& means) {
        if (means.empty()) return Json();
        std::vector<double> v;
        for (const auto& [p, x] : means) v.push_back(x);
        return Json(pyRound(xs::mean(v), 6));
    }
    Json pairing(const std::map<std::string, double>& a, const std::map<std::string, double>& b) {
        std::vector<double> d;
        for (const auto& [p, x] : a)
            if (b.count(p)) d.push_back(x - b.at(p));
        if (d.empty()) return obj({{"prompts", Json(std::int64_t{0})}, {"mean_difference", Json()}, {"hodges_lehmann", Json()}});
        out.statsCalls.push(obj({{"function", Json("hodges_lehmann")}, {"method", Json("hodges_lehmann")}}));
        const Json hl = xs::hodgesLehmann(d);
        return obj({{"prompts", Json(static_cast<std::int64_t>(d.size()))}, {"mean_difference", Json(pyRound(xs::mean(d), 6))},
                    {"hodges_lehmann", obj({{"estimate", get(hl, "estimate")}, {"interval", get(hl, "interval")},
                                            {"method", get(hl, "method")}, {"resamples", get(hl, "resamples")},
                                            {"seed", get(hl, "seed")}, {"zeros", get(hl, "zeros")}})}});
    }

    EntryOutput full() {
        const auto m = missing();
        if (!m.empty()) {
            out.result = missingStop(m);
            return out;
        }
        const auto recs = records(pop("corpus", "corpus"));
        const auto attrs = attributes();
        std::map<std::string, const Json*> byId;
        for (const auto& x : recs) byId[xs::pyStr(get(x, "id"))] = &x;
        std::vector<Json> rows;
        Json excluded = Json::array();
        for (const auto& r : recs) {
            if (!llm(r)) continue;
            const std::string id = xs::pyStr(r["id"]);
            Json row = obj({{"id", r["id"]}, {"arm", r["arm"]}, {"provider", get(r, "provider")}, {"label", get(r, "label")},
                            {"prompt", get(r, "prompt")}, {"seed", get(r, "seed")}, {"status", Json("not_accepted")},
                            {"verdicts", Json()}, {"declared", Json()}, {"itt", Json(0.0)}, {"pp", Json()}, {"realised_key", Json()}});
            if (is(r, "reason", "mgl_sha256_mismatch")) {
                exclude(id, "plan file sha256 differs from its cell");
                excluded.push(obj({{"id", r["id"]}, {"reason", Json("mgl_sha256_mismatch")}, {"plan_file", get(r, "plan_file")}}));
                row["status"] = Json("excluded");
                row["itt"] = Json();
            } else if (is(r, "grade", "bindable")) {
                const Json& a = attrsOf(attrs, r["prompt"]);
                std::string st;
                std::optional<Json> env;
                const Rec s = pop("snapshot", id);
                if (crashed(s)) {
                    exclude(id, crashText(s));
                    st = "excluded";
                } else if (s.exit.asInt() != 0 || !truthy(need(needObject(needObject(*s.env, "result", "", s.path), "output", "result", s.path), "written", "result.output", s.path))) {
                    st = "refused";
                } else {
                    const Rec ad = pop("adherence", id);
                    if (crashed(ad)) {
                        exclude(id, crashText(ad));
                        st = "excluded";
                    } else if (ad.exit.asInt() == 0) {
                        st = "scored";
                        env = needObject(*ad.env, "result", "", ad.path);
                        const Json& res = *env;
                        const Json& pvb = needObject(res, "plan_vs_brief", "result", ad.path);
                        Json real = Json::object(), decl = Json::object();
                        for (const char* f : {"tempo", "metre"}) {
                            const bool stated = !get(a, f).isNull();
                            Json v;
                            if (stated) {
                                const Json& side = need(pvb, f, "result.plan_vs_brief", ad.path);
                                const Json& pass = side.isObject() ? need(side, "pass", std::string("result.plan_vs_brief.") + f, ad.path) : kNull;
                                v = Json(pass.isBool() && pass.asBool());
                            }
                            real[f] = v;
                            decl[f] = v;
                        }
                        const Json& rk = needObject(res, "realised_key", "result", ad.path);
                        const Json& key = need(rk, "key", "result.realised_key", ad.path);
                        real["key"] = optBool(attr::keyMet(key, a));
                        decl["key"] = optBool(attr::keyMet(need(res, "declared_key", "result", ad.path), a));
                        row["status"] = Json("accepted");
                        row["verdicts"] = real;
                        row["declared"] = decl;
                        row["itt"] = Json(passes(real));
                        row["pp"] = Json(passes(real));
                        row["realised_key"] = key;
                    } else {
                        st = "refused";
                    }
                }
                if (st == "excluded") {
                    row["status"] = Json("excluded");
                    row["itt"] = Json();
                    excluded.push(obj({{"id", r["id"]}, {"reason", Json("crash or timeout")}}));
                } else if (st == "refused") {
                    row["status"] = Json("refused");
                    row["pp"] = Json(0.0);
                }
            } else if (!is(r, "status", "ok")) {
                row["status"] = Json("failed");
            }
            rows.push_back(row);
        }
        // A4: refined from the shared accepted claude-direct-mgl plan
        Json a4rows = Json::array(), notRefinable = Json::array();
        std::vector<std::string> gainOrder;
        std::map<std::string, std::vector<double>> gain;
        for (const auto& r : recs) {
            if (!is(r, "arm", "A4")) continue;
            const std::string id = xs::pyStr(r["id"]);
            if (!shared(byId, r)) {
                notRefinable.push(obj({{"id", r["id"]}, {"reason", Json("no accepted claude-direct-mgl plan shared")}}));
                continue;
            }
            const Rec c = pop("a4", id);
            const bool crash = crashed(c);
            Json ref = Json::object();
            if (c.exit.isInt() && c.exit.asInt() == 0) {
                const Json& v = need(needObject(c.env ? *c.env : Json::object(), "result", "", c.path), "refinement", "result", c.path);
                if (truthy(v)) ref = v;
            }
            if (crash) exclude(id, crashText(c));
            if (!truthy(ref)) {
                notRefinable.push(obj({{"id", r["id"]}, {"reason", Json("critique-loop exit " + pyText(c.exit))}, {"crash", Json(crash)}}));
                continue;
            }
            a4rows.push(obj({{"id", r["id"]}, {"prompt", get(r, "prompt")}, {"seed", get(r, "seed")}, {"initial", get(ref, "initial")},
                             {"final", get(ref, "final")}, {"improvement", get(ref, "improvement")}, {"accepted", get(ref, "accepted")}}));
            const std::string p = xs::pyStr(get(r, "prompt"));
            if (!gain.count(p)) gainOrder.push_back(p);
            gain[p].push_back(get(ref, "final").asDouble() - get(ref, "initial").asDouble());
        }
        std::map<std::string, double> ga, zero;
        for (const auto& p : gainOrder) ga[p] = xs::mean(gain[p]), zero[p] = 0.0;
        Json a4 = obj({{"rows", a4rows}, {"not_refinable", notRefinable}, {"final_minus_initial", pairing(ga, zero)},
                       {"note", Json("plan-level A4 adherence equals claude-direct-mgl by construction (shared plan)")}});
        if (next != callsList().size())
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json lists " + std::to_string(callsList().size() - next) + " call(s) the old flow never makes (extra call)");
        auto accOrRef = [](const Json& x) { return x["status"].asString() == "accepted" || x["status"].asString() == "refused"; };
        Json arms = Json::object();
        for (const char* arm : kLlmArms) {
            std::vector<const Json*> mine, acc;
            for (const auto& x : rows)
                if (x["arm"].asString() == arm) {
                    mine.push_back(&x);
                    if (accOrRef(x)) acc.push_back(&x);
                }
            if (mine.empty()) continue;
            Json at = Json::object();
            for (const char* f : kFields) {
                std::int64_t met = 0, stated = 0;
                for (const auto* x : acc) {
                    const Json& v = get((*x)["verdicts"], f);
                    met += v.isBool() && v.asBool();
                    stated += truthy((*x)["verdicts"]) && !v.isNull();
                }
                at[f] = obj({{"met", Json(met)}, {"stated", Json(stated)}});
            }
            arms[arm] = obj({{"provider", (*mine[0])["provider"]}, {"cells", Json(static_cast<std::int64_t>(mine.size()))},
                             {"accepted", Json(static_cast<std::int64_t>(acc.size()))},
                             {"accepted_rate", Json(pyRound(static_cast<double>(acc.size()) / static_cast<double>(mine.size()), 6))},
                             {"itt", rate(promptMeans(rows, arm, "itt"))}, {"per_protocol", rate(promptMeans(rows, arm, "pp"))},
                             {"attributes", at}});
        }
        Json pairings = Json::object();
        for (const auto& p : kPairings)
            if (arms.contains(p[0]) && arms.contains(p[1])) {
                Json it = pairing(promptMeans(rows, p[0], "itt"), promptMeans(rows, p[1], "itt"));
                Json pp = pairing(promptMeans(rows, p[0], "pp"), promptMeans(rows, p[1], "pp"));
                pairings[std::string(p[0]) + " - " + p[1]] = obj({{"provider", arms[p[0]]["provider"]}, {"itt", it}, {"per_protocol", pp}});
            }
        Json census = Json::object();
        for (const auto& r : recs) {
            if (!llm(r)) continue;
            const std::string arm = r["arm"].asString();
            if (!census.contains(arm))
                census[arm] = obj({{"matching", Json(std::int64_t{0})}, {"differing", Json(std::int64_t{0})}, {"no_plan", Json(std::int64_t{0})}});
            const char* k = get(r, "plan_file").isNull() ? "no_plan" : truthy(get(r, "plan_sha256_ok")) ? "matching" : "differing";
            census[arm][k] = Json(census[arm][k].asInt() + 1);
        }
        const std::int64_t x8seed = in.c("X8_SEED").asInt();
        Json x8 = Json::array();
        for (const auto& [arm, af] : in.c("X8_ACCEPTED").asObject()) {
            std::int64_t accN = 0, failN = 0, met = 0;
            std::vector<const Json*> accRows;
            for (const auto& x : rows) {
                if (x["arm"].asString() != arm) continue;
                if (x["seed"].isInt() && x["seed"].asInt() == x8seed) {
                    accN += accOrRef(x);
                    failN += x["status"].asString() == "failed";
                }
                if (x["status"].asString() == "accepted") accRows.push_back(&x);
            }
            for (const auto* x : accRows) met += passes((*x)["declared"]) == 1.0;
            const std::string seed = std::to_string(x8seed);
            x8.push(obj({{"statement", Json(arm + " accepted cells at seed " + seed)}, {"x8", af.asArray()[0]}, {"observed", Json(accN)}}));
            x8.push(obj({{"statement", Json(arm + " failed cells at seed " + seed)}, {"x8", af.asArray()[1]}, {"observed", Json(failN)}}));
            x8.push(obj({{"statement", Json(arm + " plans declaring every stated tempo, key and metre (per protocol)")}, {"x8", Json(1.0)},
                         {"observed", accRows.empty() ? Json() : Json(pyRound(static_cast<double>(met) / static_cast<double>(accRows.size()), 6))}}));
        }
        std::vector<std::string> disagree;
        Json x8rows = Json::array();
        for (auto row : x8.asArray()) {
            const Json &o = row["observed"], &w = row["x8"];
            const bool agrees = !o.isNull() && o.asDouble() == w.asDouble();
            row["agrees"] = Json(agrees);
            if (!agrees) disagree.push_back(row["statement"].asString() + ": X8 " + pyText(w) + ", observed " + pyText(o));
            x8rows.push(row);
        }
        Json cellsJ = Json::array();
        for (const auto& r : rows) cellsJ.push(r);
        writeRunJson(in, out, "cells.json", cellsJ);
        writeRunJson(in, out, "arms.json", obj({{"arms", arms}, {"pairings", pairings}, {"a4", a4}, {"census", census}}));
        writeRunJson(in, out, "x8.json", x8rows);
        Json coverage = Json::array(), accRate = Json::object();
        for (const auto& r : rows) coverage.push(obj({{"id", r["id"]}, {"status", r["status"]}}));
        for (const auto& [a, v] : arms.asObject()) accRate[a] = v["accepted_rate"];
        Json secondary = obj({{"accepted_rate", accRate}, {"arms", arms}, {"local", get(pairings, "local-llm-tools - local-llm")},
                              {"a4", a4}, {"census", census}, {"x8", x8rows}, {"excluded", excluded},
                              {"note", Json("Claude and local tables side by side, never pooled or compared")}});
        std::int64_t crashedN = 0;
        for (const auto& x : excluded.asArray()) crashedN += x["reason"].asString() == "crash or timeout";
        for (const auto& x : notRefinable.asArray()) crashedN += truthy(get(x, "crash"));
        const bool anyAccepted = std::any_of(rows.begin(), rows.end(), [](const Json& x) { return x["status"].asString() == "accepted"; });
        if (crashedN || !anyAccepted) {
            out.result = obj({{"outcome", Json("not_estimable")}, {"coverage", coverage}, {"secondary", secondary},
                              {"reason", Json(crashedN ? "incomplete census: " + std::to_string(crashedN) + " cell(s) excluded for a crash or timeout"
                                                       : std::string("no accepted plan observed"))}});
            return out;
        }
        const Json& main = get(pairings, "claude-tools - claude-direct-mgl");
        const Json& itt = get(main, "itt");
        const Json& hl = get(itt, "hodges_lehmann");
        Json ittRates = Json::object(), ppRates = Json::object();
        for (const char* a : {"claude-tools", "claude-direct-mgl"})
            if (arms.contains(a)) ittRates[a] = arms[a]["itt"], ppRates[a] = arms[a]["per_protocol"];
        Json prim = obj({{"metric", Json("prompt-level stated-attribute adherence pass rate per arm (R6-007, notes-only key), "
                                         "ITT; paired difference claude-tools minus claude-direct-mgl")},
                         {"estimate", get(itt, "mean_difference")}, {"interval", get(hl, "interval")},
                         {"hodges_lehmann", get(hl, "estimate")}, {"itt", ittRates},
                         {"per_protocol", obj({{"rates", ppRates}, {"pairing", get(main, "per_protocol")}})},
                         {"n_units", itt.contains("prompts") ? itt["prompts"] : Json(std::int64_t{0})},
                         {"mde", Json("not_applicable: descriptive reanalysis of X8 units (no test, no p)")}});
        Json res = obj({{"outcome", Json(disagree.empty() ? "support" : "contrary")}, {"primary", prim}, {"secondary", secondary},
                        {"coverage", coverage}});
        if (!disagree.empty()) {
            std::string s;
            for (const auto& d : disagree) s += (s.empty() ? "" : "; ") + d;
            res["reason"] = Json("count(s) differ from X8: " + s);
        }
        out.result = res;
        return out;
    }
};

}  // namespace

EntryDef e56Entry() {
    EntryDef e;
    e.id = "E56";
    e.summary = "E56 descriptive re-analysis of the MG-286 recorded arms (MG-811; migrated by MG-944)";
    e.constants = constants();
    e.methods = {"hodges_lehmann", "percentile_bootstrap"};
    e.deviations = deviations();
    e.needsRoot = true;
    e.stages = {"plan"};
    e.analyze = [](const EntryInput& in) {
        EntryOutput out;
        E56 run{in, out};
        return in.stage == "full" ? run.full() : run.stage();
    };
    return e;
}

}  // namespace mgevidence::entries
