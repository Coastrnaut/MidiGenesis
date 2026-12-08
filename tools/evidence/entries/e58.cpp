// E58 recorded-plan re-analysis (MG-813, R6-222; migrated by MG-944, Round 7 M5): the analysis of
// scripts/experiments/e58/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list lists the MG-286 sources absent from this checkout (corpus.missing_local_sources, as E04, E29 and E57),
// records `studio corpus read --root R --kind cell` when none is absent, and asks
//   --stage plan   the accepted cells (id, plan file, cell seed) and the engine seeds, or the not_estimable stop result
// what to realise. It realises each accepted plan with its cell seed (`snapshot`), then per engine seed `metrics`,
// `snapshot` and, when written, `adherence`. The full analysis replays the recorded calls: realise statuses, drift rows
// (recorded midi_sha256 vs the snapshot result's sha256) with causes from the plan's keywords, grammar keyword use per
// arm, the repair funnel over every cell, the variance split per provider and metric, the four run files and the outcome.
// Descriptive only: no test, no interval, no p.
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

const Json kNull;
const Json& get(const Json& o, const std::string& key) { return o.isObject() && o.contains(key) ? o[key] : kNull; }
bool truthy(const Json& v) {
    if (v.isNull()) return false;
    if (v.isBool()) return v.asBool();
    if (v.isInt()) return v.asInt() != 0;
    if (v.isNumber()) return v.asDouble() != 0.0;
    if (v.isString()) return !v.asString().empty();
    if (v.isArray() || v.isObject()) return v.size() > 0;
    return true;
}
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

const char* const kLlmArms[4] = {"claude-direct-mgl", "claude-tools", "local-llm", "local-llm-tools"};  // corpus.LLM_ARMS

std::vector<Constant> constants() {
    Json causes = Json::object();
    causes["a"] = strs({"CADENCE"});
    causes["b"] = strs({"ENERGY", "DENSITY"});
    Json nt = Json::object();
    nt["c"] = Json("export version-1 re-encoding: no studio command re-encodes an SMF as version 1 on this build");
    nt["d"] = Json("engine-version change: the loader's records carry no recorded engine version to compare");
    return {
        {"GRAMMAR", Json("docs/mgl/grammar/mgl-1.grammar.json"), false},
        {"N_SEEDS", Json(std::int64_t{5}), false},
        {"CAUSES", causes, false},
        {"NOT_TESTABLE", nt, false},
        {"LLM_ARMS", strs({kLlmArms[0], kLlmArms[1], kLlmArms[2], kLlmArms[3]}), false},
    };
}

std::vector<std::string> deviations() {
    return {
        "E58 method note: causes (c) export version-1 re-encoding and (d) engine-version change cannot be tested through "
        "the studio CLI and the R6-220 loader on this build; they are reported not_estimable, so 'unexplained' means a "
        "mismatch whose plan uses none of the constructs of causes (a) and (b).",
        "E58 method note: the loader keeps the recorded midi_sha256 only (no recorded SMF), so the first differing event of "
        "a drift row is not_estimable.",
        "E58 method note: the entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader now lives at "
        "scripts/experiments/corpus.py (folder renamed 2026-12-05).",
    };
}

// Path.read_text(encoding="utf-8"): universal newlines.
std::string universal(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r') {
            out.push_back('\n');
            if (i + 1 < s.size() && s[i + 1] == '\n') ++i;
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

// words(): set(re.findall(r"\b[A-Z_]+\b", re.sub(r'"[^"]*"', " ", text))) — runs of word characters made only of
// A-Z and '_' (non-ASCII bytes count as word characters, as letters do in Python's \w).
std::set<std::string> words(const std::string& text) {
    std::string t;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '"') {
            const auto close = text.find('"', i + 1);
            if (close != std::string::npos) {
                t.push_back(' ');
                i = close;
                continue;
            }
        }
        t.push_back(text[i]);
    }
    auto word = [](unsigned char ch) {
        return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch >= 0x80;
    };
    std::set<std::string> out;
    std::size_t i = 0;
    while (i < t.size()) {
        if (!word(static_cast<unsigned char>(t[i]))) {
            ++i;
            continue;
        }
        std::size_t j = i;
        bool upper = true;
        while (j < t.size() && word(static_cast<unsigned char>(t[j]))) {
            const char ch = t[j];
            upper = upper && ((ch >= 'A' && ch <= 'Z') || ch == '_');
            ++j;
        }
        if (upper) out.insert(t.substr(i, j - i));
        i = j;
    }
    return out;
}

double pvar(const std::vector<double>& v) {
    const double m = xs::pySum(v) / static_cast<double>(v.size());
    std::vector<double> sq;
    for (double x : v) sq.push_back((x - m) * (x - m));
    return xs::pySum(sq) / static_cast<double>(v.size());
}

struct Row {
    std::string prompt, plan;
    std::vector<Json> values;
};

// variance_split(): shares of total variance (population variances) per (prompt, plan, values per seed).
Json varianceSplit(const std::vector<Row>& in) {
    std::vector<std::pair<std::string, std::vector<double>>> rows;
    for (const auto& r : in) {
        if (r.values.empty() || std::any_of(r.values.begin(), r.values.end(), [](const Json& x) { return x.isNull(); }))
            continue;
        std::vector<double> v;
        for (const auto& x : r.values) v.push_back(x.isBool() ? (x.asBool() ? 1.0 : 0.0) : x.asDouble());
        rows.push_back({r.prompt, v});
    }
    std::vector<double> allv;
    for (const auto& [p, v] : rows) allv.insert(allv.end(), v.begin(), v.end());
    if (rows.size() < 2 || allv.size() < 2)
        return obj({{"status", Json("not_estimable")}, {"reason", Json("fewer than two plans with values")},
                    {"plans", Json(static_cast<std::int64_t>(rows.size()))}});
    const double n = static_cast<double>(allv.size());
    const double total = pvar(allv);
    std::vector<double> parts;
    for (const auto& [p, v] : rows) parts.push_back(pvar(v) * static_cast<double>(v.size()));
    const double seed = xs::pySum(parts) / n;
    std::vector<std::string> order;
    std::map<std::string, std::vector<double>> byPrompt;
    for (const auto& [p, v] : rows) {
        if (!byPrompt.count(p)) order.push_back(p);
        byPrompt[p].insert(byPrompt[p].end(), v.begin(), v.end());
    }
    const double grand = xs::pySum(allv) / n;
    std::vector<double> pp;
    for (const auto& p : order) {
        const auto& v = byPrompt[p];
        const double d = xs::pySum(v) / static_cast<double>(v.size()) - grand;
        pp.push_back(static_cast<double>(v.size()) * (d * d));
    }
    const double prompt = xs::pySum(pp) / n;
    const double residual = total - seed - prompt;
    auto share = [&](double x) { return total > 0 ? Json(pyRound(x / total, 6)) : Json(); };
    return obj({{"total", Json(pyRound(total, 9))}, {"prompt_share", share(prompt)}, {"plan_residual_share", share(residual)},
                {"seed_share", share(seed)}, {"plans", Json(static_cast<std::int64_t>(rows.size()))},
                {"prompts", Json(static_cast<std::int64_t>(order.size()))},
                {"llm_sample", Json("not_estimable: one recorded sample per cell, confounded with the recorded seed")}});
}

struct E58 {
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

    // The cells of corpus.LLM_ARMS from the recorded `corpus read --kind cell`, in loader order.
    std::vector<Json> cells(const Rec& r) const {
        if (!r.exit.isInt() || r.exit.asInt() != 0 || !r.env)
            throw AnalysisError("RuntimeError", "studio corpus read: exit " +
                                                    (r.exit.isInt() ? std::to_string(r.exit.asInt()) : std::string("timeout")));
        std::vector<Json> v;
        for (const auto& rec : needArray(needObject(*r.env, "result", "", r.path), "records", "result", r.path).asArray()) {
            const Json& arm = need(rec, "arm", "result.records[]", r.path);
            if (arm.isString() && std::find(std::begin(kLlmArms), std::end(kLlmArms), arm.asString()) != std::end(kLlmArms))
                v.push_back(rec);
        }
        return v;
    }
    static bool accepted(const Json& r) { return get(r, "grade").isString() && r["grade"].asString() == "bindable"; }

    Json seeds() const {
        Json s = Json::array();
        const Json& all = get(get(in.steps, "context"), "seeds");
        if (all.isArray())
            for (const auto& x : all.asArray())
                if (static_cast<std::int64_t>(s.size()) < in.c("N_SEEDS").asInt()) s.push(x);
        return s;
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
        Json acc = Json::array();
        const auto& calls = callsList().asArray();
        if (calls.empty()) throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json lists no corpus call");
        for (const auto& c : cells(read(calls[0], "corpus")))
            if (accepted(c))
                acc.push(obj({{"id", need(c, "id", "records[]", "corpus")}, {"plan_file", need(c, "plan_file", "records[]", "corpus")},
                              {"seed", need(c, "seed", "records[]", "corpus")}}));
        r["accepted"] = acc;
        r["seeds"] = seeds();
        return out;
    }

    // realise(): the old status and, when observed, the snapshot result's sha256.
    std::pair<std::string, std::optional<std::string>> realise(const std::string& unit) {
        const Rec r = pop("snapshot", unit);
        if (r.exit.isNull()) {
            exclude(unit, "timeout");
            return {"excluded:timeout", std::nullopt};
        }
        const std::int64_t code = r.exit.asInt();
        if (code == 1 || (code != 0 && !r.env)) {
            exclude(unit, "crash exit " + std::to_string(code));
            return {"excluded:exit " + std::to_string(code), std::nullopt};
        }
        if (code != 0) return {"refused:exit " + std::to_string(code), std::nullopt};
        // research U6: required on the --out path, under result.output (studio_core.cpp:327-331 builds that object)
        const Json& res = needObject(needObject(*r.env, "result", "", r.path), "output", "result", r.path);
        const Json& written = need(res, "written", "result.output", r.path);
        const Json& sha = needString(res, "sha256", "result.output", r.path);
        if (!truthy(written)) return {"refused:exit 0", std::nullopt};
        return {"observed", sha.asString()};
    }

    EntryOutput full() {
        const auto m = missing();
        if (!m.empty()) {
            out.result = missingStop(m);
            return out;
        }
        const auto all = cells(pop("corpus", "corpus"));
        Json excluded = Json::array();
        for (const auto& r : all)
            if (get(r, "reason").isString() && r["reason"].asString() == "mgl_sha256_mismatch") {
                excluded.push(obj({{"id", r["id"]}, {"reason", r["reason"]}, {"plan_file", get(r, "plan_file")}}));
                exclude(xs::pyStr(r["id"]), "plan file sha256 differs from its cell");
            }
        const std::string grammar = in.c("GRAMMAR").asString();
        const auto gbytes = readBytes(in.root / pathFromUtf8(grammar));
        if (!gbytes) throw AnalysisError("FileNotFoundError", "[Errno 2] No such file or directory: '" + grammar + "'");
        const auto gparsed = parseJson(*gbytes);
        if (!gparsed) throw AnalysisError("JSONDecodeError", grammar + " is not JSON");
        const Json& gdoc = *gparsed;
        std::vector<std::string> keywords;
        for (const auto& k : needArray(gdoc, "keywords", "", grammar).asArray()) keywords.push_back(k.asString());
        const Json seedList = seeds();
        Json drift = Json::array(), coverage = Json::array(), constructs = Json::object();
        std::vector<std::string> valueOrder;
        std::map<std::string, std::vector<Json>> values;
        std::map<std::string, const Json*> byId;
        std::vector<const Json*> acc;
        for (const auto& r : all)
            if (accepted(r)) acc.push_back(&r), byId[xs::pyStr(r["id"])] = &r;
        for (const auto* rp : acc) {
            const Json& r = *rp;
            const std::string id = xs::pyStr(r["id"]), arm = xs::pyStr(r["arm"]);
            const std::string planRel = xs::pyStr(r["plan_file"]);
            const auto pbytes = readBytes(in.root / pathFromUtf8(planRel));
            if (!pbytes) throw AnalysisError("FileNotFoundError", "[Errno 2] No such file or directory: '" + planRel + "'");
            const auto used = words(universal(*pbytes));
            if (!constructs.contains(arm))
                constructs[arm] = obj({{"provider", get(r, "provider")}, {"plans", Json(std::int64_t{0})}, {"keywords", Json::object()}});
            Json& a = constructs[arm];
            a["plans"] = Json(a["plans"].asInt() + 1);
            for (const auto& k : keywords)
                a["keywords"][k] = Json((a["keywords"].contains(k) ? a["keywords"][k].asInt() : 0) + (used.count(k) ? 1 : 0));
            const auto [status, sha] = realise(id);
            coverage.push(obj({{"id", r["id"]}, {"label", get(r, "label")}, {"status", Json(status)}}));
            if (sha && !(get(r, "midi_sha256").isString() && r["midi_sha256"].asString() == *sha)) {
                std::vector<std::string> causes;
                for (const auto& [c, kws] : in.c("CAUSES").asObject())
                    for (const auto& k : kws.asArray())
                        if (used.count(k.asString())) {
                            causes.push_back(c);
                            break;
                        }
                drift.push(obj({{"id", r["id"]}, {"arm", r["arm"]}, {"provider", get(r, "provider")}, {"label", get(r, "label")},
                                {"recorded_sha256", get(r, "midi_sha256")}, {"realised_sha256", Json(*sha)},
                                {"causes", strs(causes)}, {"unexplained", Json(causes.empty())},
                                {"first_difference", Json("not_estimable: the loader keeps the recorded hash only")}}));
            }
            for (const auto& s : seedList.asArray()) {  // part 4
                const std::string sv = xs::pyStr(s);
                const Rec mr = pop("metrics", id + "|metrics " + sv);
                Json vals = Json::object();
                if (mr.exit.isInt() && mr.exit.asInt() == 0) {
                    const Json empty = Json::object();
                    const Json& v = need(needObject(mr.env ? *mr.env : empty, "result", "", mr.path), "values", "result", mr.path);
                    if (v.isObject()) vals = v;
                }
                const auto [st, osha] = realise(id + "|seed " + sv);
                if (osha) {
                    const Rec ar = pop("adherence", id + "|adherence " + sv);
                    Json share;
                    if (ar.exit.isInt() && ar.exit.asInt() == 0) {
                        const Json empty = Json::object();
                        const Json& svp = needObject(needObject(ar.env ? *ar.env : empty, "result", "", ar.path), "score_vs_plan",
                                                     "result", ar.path);
                        std::int64_t k = 0, n = 0;
                        for (const auto& [f, v] : svp.asObject())
                            if (v.isObject() && !get(v, "pass").isNull()) ++n, k += truthy(v["pass"]);
                        if (n) share = Json(static_cast<double>(k) / static_cast<double>(n));
                    }
                    vals["adherence.pass_share"] = share;
                }
                if (!values.count(id)) valueOrder.push_back(id);
                values[id].push_back(vals);
            }
        }
        if (next != callsList().size())
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json lists " + std::to_string(callsList().size() - next) + " call(s) the old flow never makes (extra call)");
        Json funnel = Json::object();
        for (const auto& r : all) {  // part 3: every cell, failed ones included
            const std::string arm = xs::pyStr(r["arm"]);
            if (!funnel.contains(arm))
                funnel[arm] = obj({{"provider", get(r, "provider")}, {"cells", Json(std::int64_t{0})}, {"requests", Json(std::int64_t{0})},
                                   {"repairs", Json(std::int64_t{0})}, {"status", Json::object()}, {"accepted", Json(std::int64_t{0})}});
            Json& f = funnel[arm];
            auto add = [&](const char* k, const Json& v) {
                f[k] = truthy(v) ? (v.isInt() && f[k].isInt() ? Json(f[k].asInt() + v.asInt())
                                                               : Json(f[k].asDouble() + v.asDouble()))
                                 : f[k];
            };
            f["cells"] = Json(f["cells"].asInt() + 1);
            add("requests", get(r, "requests"));
            add("repairs", get(r, "repairs"));
            const std::string st = get(r, "status").isNull() ? "None" : xs::pyStr(r["status"]);
            f["status"][st] = Json((f["status"].contains(st) ? f["status"][st].asInt() : 0) + 1);
            f["accepted"] = Json(f["accepted"].asInt() + (accepted(r) ? 1 : 0));
        }
        for (auto& [arm, f] : funnel.mutObject()) {
            const double rep = f["repairs"].isInt() ? static_cast<double>(f["repairs"].asInt()) : f["repairs"].asDouble();
            f["repairs_per_cell"] = f["cells"].asInt() ? Json(pyRound(rep / static_cast<double>(f["cells"].asInt()), 6)) : Json();
        }
        for (auto& [arm, a] : constructs.mutObject()) {
            std::vector<std::string> never;
            for (const auto& [k, n] : a["keywords"].asObject())
                if (n.asInt() == 0) never.push_back(k);
            a["never_used"] = strs(never);  // sorted: object keys are sorted
        }
        Json variance = Json::object();
        std::set<std::string> providers;
        for (const auto* r : acc) providers.insert(xs::pyStr(get(*r, "provider")));
        for (const auto& prov : providers) {
            std::vector<std::string> ids;
            for (const auto& i : valueOrder)
                if (xs::pyStr(get(*byId[i], "provider")) == prov) ids.push_back(i);
            std::set<std::string> metrics;
            for (const auto& i : ids)
                for (const auto& v : values[i])
                    for (const auto& [mname, x] : v.asObject()) metrics.insert(mname);
            Json pv = Json::object();
            for (const auto& mname : metrics) {
                std::vector<Row> rows;
                for (const auto& i : ids) {
                    Row row{xs::pyStr(get(*byId[i], "prompt")), i, {}};
                    for (const auto& v : values[i]) row.values.push_back(get(v, mname));
                    rows.push_back(row);
                }
                pv[mname] = varianceSplit(rows);
            }
            variance[prov] = pv;
        }
        Json byCause = Json::object();
        for (const auto& [c, kws] : in.c("CAUSES").asObject()) {
            std::int64_t n = 0;
            for (const auto& d : drift.asArray())
                for (const auto& x : d["causes"].asArray()) n += x.asString() == c;
            byCause[c] = Json(n);
        }
        std::vector<std::string> unexplained;
        for (const auto& d : drift.asArray())
            if (d["unexplained"].asBool()) unexplained.push_back(xs::pyStr(d["id"]));
        writeRunJson(in, out, "drift-causes.json", obj({{"drift", drift}, {"by_cause", byCause}, {"not_testable", in.c("NOT_TESTABLE")},
                                                        {"excluded", excluded}}));
        writeRunJson(in, out, "constructs.json", constructs);
        writeRunJson(in, out, "funnel.json", funnel);
        writeRunJson(in, out, "variance.json", variance);
        Json vm = Json::object();
        for (const auto& [p, v] : variance.asObject()) vm[p] = Json(static_cast<std::int64_t>(v.size()));
        Json secondary = obj({{"mismatches", Json(static_cast<std::int64_t>(drift.size()))}, {"by_cause", byCause},
                              {"not_testable", in.c("NOT_TESTABLE")}, {"drift", drift}, {"excluded", excluded},
                              {"constructs", constructs}, {"funnel", funnel}, {"variance_metrics", vm}, {"seeds", seedList},
                              {"note", Json("Claude and local tables side by side, never pooled or compared")}});
        std::int64_t bad = 0;
        for (const auto& c : coverage.asArray()) bad += c["status"].asString() != "observed";
        if (bad) {
            out.result = obj({{"outcome", Json("not_estimable")},
                              {"reason", Json("incomplete census: " + std::to_string(bad) + " plan(s) not realised")},
                              {"coverage", coverage}, {"secondary", secondary}});
            return out;
        }
        Json res = obj({{"outcome", Json(unexplained.empty() ? "support" : "contrary")},
                        {"primary", obj({{"metric", Json("unexplained mismatches (accepted plans whose evidence-build SMF differs from the "
                                                         "recorded midi_sha256 for no listed cause)")},
                                         {"estimate", Json(static_cast<std::int64_t>(unexplained.size()))},
                                         {"mismatches", Json(static_cast<std::int64_t>(drift.size()))}, {"by_cause", byCause},
                                         {"n_units", Json(static_cast<std::int64_t>(acc.size()))},
                                         {"mde", Json("not_applicable: descriptive census of a frozen recorded set (no interval, no p)")}})},
                        {"secondary", secondary}, {"coverage", coverage}});
        if (!unexplained.empty()) {
            std::string ids;
            for (std::size_t i = 0; i < unexplained.size() && i < 10; ++i) ids += (i ? ", " : "") + unexplained[i];
            res["reason"] = Json("unexplained mismatch(es): " + ids);
        }
        out.result = res;
        return out;
    }

};

}  // namespace

EntryDef e58Entry() {
    EntryDef e;
    e.id = "E58";
    e.summary = "E58 recorded-plan re-analysis (MG-813; migrated by MG-944)";
    e.constants = constants();
    e.methods = {"descriptive (no test)"};
    e.deviations = deviations();
    e.needsRoot = true;
    e.stages = {"plan"};
    e.analyze = [](const EntryInput& in) {
        EntryOutput out;
        E58 run{in, out};
        return in.stage == "full" ? run.full() : run.stage();
    };
    return e;
}

}  // namespace mgevidence::entries
