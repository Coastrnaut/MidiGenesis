// E29 autonomous loop vs one-shot best-of-N at matched compute (MG-787, R6-097; migrated by MG-933, Round 7 M1): the
// analysis of scripts/experiments/e29/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list makes the old calls (a fresh workspace per run, `studio auto run` per arm, `studio auto log`, the song
// export, `studio auto curve`; O as 12 single runs stopping at the first failure, L24 to the ceiling, the rerun census
// and the recorded-plan stratum) and lists them in steps.json with each workspace import's exit (an import is a setup
// attempt, not a recorded call). This file reads the recorded `auto run` and `auto log` results: evaluation summaries
// (note-level share over brief.key and chord_fit.*, failed ids, plan_ok, objective, guards, seams), best-so-far traces,
// anytime AUC, first full share and the stop rules (the same rules as the MG-922 trace core, cross-checked against
// `studio auto log --trace` in research.r7_equiv_e29), and writes traces.jsonl, anytime-curves.json, stop-rules.json,
// objective-seam-ids.json, repair-vs-resample.json, the C13 raw table and the result. Exclusions stay in the step list
// (the old script excluded inline); a refused recorded read is a technical failure here.
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;

std::vector<std::string> deviations() {
    return {
        "E29 method note: O (best-of-12) is realised as 12 `studio auto run --arm single` runs at seeds s..s+11 in seed "
        "order, the realisations, check and lexicographic selection of the best-of-n arm, because only single runs write "
        "each realisation's checks to the decision log; `studio auto log` is read besides `auto run` and `auto curve`.",
        "E29 deviation: the 48 failed-constraint cases (former E21) are the brief x seed cells whose single-pass "
        "realisation fails exactly one note-level check, taken from the E29 traces in frozen order, not the R6-037 "
        "scripted case set (`studio auto run` takes no located constraint); a repair round r is evaluation r + 1.",
        "E29 method note: the stop-rule iteration is one evaluation of the 24-evaluation L trace.",
        "E29 method note: the head of each run's draft branch is exported with `studio export --format mid` only to keep the song "
        "for listening (runner song rule); the export is never read by the analysis.",
        "E29 method note: the runner manifest takes no per-entry block, so the seam ids read by L/R/G are listed in "
        "objective-seam-ids.json beside result.json and in result.json `secondary.guards`.",
    };
}

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

Json songIds() {
    Json a = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "main-%02d", n);
        a.push(Json(buf));
    }
    return a;
}

std::vector<Constant> constants() {
    Json stopD = Json::object();
    stopD["patience"] = Json(std::int64_t{2});
    stopD["margin"] = Json(0.01);
    stopD["max_iterations"] = Json(std::int64_t{8});
    Json stopT = Json::object();
    stopT["patience"] = Json(std::int64_t{8});
    stopT["margin"] = Json(std::int64_t{0});
    stopT["max_iterations"] = Json(std::int64_t{8});
    Json flags = Json::object();
    flags["L"] = Json("loop");
    flags["R"] = Json("resample");
    flags["G"] = Json("greedy");
    flags["S"] = Json("single");
    return {
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SIDECARS", Json("tests/fixtures/r6/main/sidecars"), false},
        {"SONG_IDS", songIds(), true},
        {"BUDGET", Json(std::int64_t{12}), false},
        {"TRACE_BUDGET", Json(std::int64_t{24}), false},
        {"N_O", Json(std::int64_t{12}), false},
        {"STOP_D", stopD, false},
        {"STOP_TRACE", stopT, false},
        {"ARMS", strs({"L", "R", "G", "S"}), false},
        {"ARM_FLAG", flags, false},
        {"PLAN_FIELDS", strs({"brief.tempo", "brief.metre", "brief.length", "brief.sections"}), false},
        {"GUARD_IDS", strs({"recurrence.exact_ceiling"}), false},
        {"CASES", Json(std::int64_t{48}), true},
        {"CENSUS_MIN", Json(std::int64_t{5}), false},
        {"RERUN_EVERY", Json(std::int64_t{10}), false},
        {"NI_MARGIN", Json(-0.05), false},
    };
}

const mg::JsonArray& arr(const Json& v) {
    static const mg::JsonArray empty;
    return v.isArray() ? v.asArray() : empty;
}

double num(const Json& v) { return v.isBool() ? (v.asBool() ? 1.0 : 0.0) : v.isNumber() ? v.asDouble() : 0.0; }

bool truthy(const Json& v) {
    if (v.isNull()) return false;
    if (v.isBool()) return v.asBool();
    if (v.isNumber()) return v.asDouble() != 0.0;
    if (v.isString()) return !v.asString().empty();
    if (v.isArray()) return v.size() > 0;
    if (v.isObject()) return !v.asObject().empty();
    return true;
}

Json strArray(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

Json optNum(const std::optional<double>& v) { return v ? Json(*v) : Json(); }

// ---------------------------------------------------------------------------------------------------- traces
struct Eval {
    Json revision;
    std::optional<double> noteShare;
    std::vector<std::string> noteFailed, failed, seamIds;
    bool planOk = true, guard = false;
    std::pair<double, double> objective;   // (satisfied_hard, -failed_distance)
    std::vector<std::pair<std::string, Json>> seams;  // seam.* -> number, in the evaluation's order
    bool hasSeam(const std::string& g) const {
        for (const auto& [k, v] : seams)
            if (k == g) return true;
        return false;
    }
    double seam(const std::string& g) const {
        for (const auto& [k, v] : seams)
            if (k == g) return num(v);
        return 0.0;
    }
};

struct RunT {
    std::string status;  // "ok", "excluded", "refused: <code>", ...
    std::vector<Eval> evals;
    std::map<std::string, std::int64_t> faults;
    bool hasFaults = false;  // the old dict carried `faults`
    Json outcome;            // null when the run has none
    bool ok() const { return status == "ok"; }
};

using Trace = std::vector<const Eval*>;

Trace bestTrace(const std::vector<Eval>& evals, std::size_t n) {
    Trace out;
    const Eval* best = nullptr;
    for (std::size_t i = 0; i < evals.size() && i < n; ++i) {
        if (!best || evals[i].objective > best->objective) best = &evals[i];
        out.push_back(best);
    }
    while (!out.empty() && out.size() < n) out.push_back(out.back());
    return out;
}

double share(const Eval* e) { return e && e->noteShare ? *e->noteShare : 0.0; }

std::optional<double> aucOf(const std::vector<Eval>& evals, std::size_t n) {
    const Trace t = bestTrace(evals, n);
    if (t.empty()) return std::nullopt;
    std::vector<double> v;
    for (auto* e : t) v.push_back(share(e));
    return xs::mean(v);
}

std::optional<std::int64_t> firstFull(const std::vector<Eval>& evals, std::size_t n) {
    const Trace t = bestTrace(evals, n);
    for (std::size_t i = 0; i < t.size(); ++i)
        if (share(t[i]) == 1.0) return static_cast<std::int64_t>(i + 1);
    return std::nullopt;
}

struct Rule {
    std::string kind;
    double a = 0, b = 0;
    std::string name;
};

std::vector<Rule> rules() {
    std::vector<Rule> r;
    for (int k : {1, 2, 3, 4, 8}) r.push_back({"fixed", double(k), 0, "fixed-" + std::to_string(k)});
    for (int p : {1, 2, 3})
        for (double m : {0.0, 0.01}) r.push_back({"patience", double(p), m, "patience-" + std::to_string(p) + "-" + xs::pyRepr(m)});
    r.push_back({"D", 0, 0, "D"});
    r.push_back({"oracle", 0, 0, "oracle"});
    return r;
}

std::int64_t stopIndex(const Trace& trace, const Rule& rule) {
    std::vector<double> vals;
    for (auto* e : trace) vals.push_back(share(e));
    const auto n = static_cast<std::int64_t>(vals.size());
    if (rule.kind == "fixed") return std::min<std::int64_t>(static_cast<std::int64_t>(rule.a), n);
    if (rule.kind == "oracle") {
        const auto it = std::max_element(vals.begin(), vals.end());  // first maximum, as list.index(max)
        return static_cast<std::int64_t>(it - vals.begin()) + 1;
    }
    std::int64_t p;
    double m;
    std::int64_t cap;
    if (rule.kind == "patience") {
        p = static_cast<std::int64_t>(rule.a);
        m = rule.b;
        cap = n;
    } else {
        p = 2;
        m = 0.01;
        cap = std::min<std::int64_t>(8, n);
    }
    for (std::int64_t t = 1; t <= n; ++t) {
        if (rule.kind == "D" && vals[t - 1] == 1.0) return t;
        if (t > p && vals[t - 1] - vals[t - 1 - p] <= m) return t;
        if (t >= cap) return t;
    }
    return n;
}

// ---------------------------------------------------------------------------------------------------- reading runs
struct Reader {
    const EntryInput& in;
    EntryOutput& out;
    std::set<std::string> planFields;

    // e29 `summary` of one evaluation (condition 10: revision, checks[].id|satisfied, satisfied_hard, failed_distance
    // and guard_flagged are emitted on every evaluation, autonomy_loop.cpp LoopEvaluation::toJson, and kept by the
    // decision log, autonomy_log.cpp reducedStep; an emitted null keeps the old handling. `seams` is optional: the
    // decision log drops it (autonomy_log.cpp:20), so `auto log` never carries it and the old default
    // `ev.get("seams") or {}` is kept exactly)
    Eval summary(const Json& ev, const std::string& f) const {
        Eval e;
        e.revision = need(ev, "revision", "evaluation", f);
        const Json& checks = need(ev, "checks", "evaluation", f);
        std::vector<std::pair<std::string, bool>> cs;
        for (const auto& c : arr(checks)) {
            const Json& id = need(c, "id", "evaluation.checks[]", f);
            const Json& sat = need(c, "satisfied", "evaluation.checks[]", f);
            cs.push_back({id.isString() ? id.asString() : xs::pyStr(id), truthy(sat)});
        }
        std::int64_t nNote = 0, nSat = 0;
        for (const auto& [id, sat] : cs) {
            const bool note = id == "brief.key" || id.rfind("chord_fit.", 0) == 0;
            if (note) {
                ++nNote;
                nSat += sat;
                if (!sat) e.noteFailed.push_back(id);
            }
            if (!sat) e.failed.push_back(id);
            if (planFields.count(id) && !sat) e.planOk = false;
            if (id.rfind("seam.", 0) == 0) e.seamIds.push_back(id);
        }
        if (nNote) e.noteShare = static_cast<double>(nSat) / static_cast<double>(nNote);
        std::sort(e.noteFailed.begin(), e.noteFailed.end());
        std::sort(e.failed.begin(), e.failed.end());
        std::sort(e.seamIds.begin(), e.seamIds.end());
        const Json& hard = need(ev, "satisfied_hard", "evaluation", f);
        const Json& dist = need(ev, "failed_distance", "evaluation", f);
        e.objective = {num(hard), -(dist.isNull() ? 0.0 : num(dist))};
        e.guard = truthy(need(ev, "guard_flagged", "evaluation", f));
        const Json& seams = ev.isObject() && ev.contains("seams") ? ev["seams"] : Json();
        if (seams.isObject())
            for (const auto& [k, v] : seams.asObject())
                if (v.isNumber() || v.isBool()) e.seams.push_back({k.rfind("seam.", 0) == 0 ? k : "seam." + k, v});
        return e;
    }

    std::optional<Json> envOf(const Json& call, std::string& path, std::string& refused, Json& exit) {
        refused.clear();
        path = "recorded/call-unknown.json";
        if (!call.isInt()) {
            refused = "recorded.unlisted";
            return std::nullopt;
        }
        const auto e = in.recorded->envelopeOfCall(call.asInt());
        path = e.path;
        refused = e.refused;
        exit = e.exit;
        return e.envelope;
    }

    // e29 `run_cell` + `run_arm` over the recorded calls: {import, run, log} call numbers and the import exit.
    RunT run(const Json& r) {
        RunT t;
        if (r.isNull() || !r.isObject()) {
            t.status = "excluded";
            return t;
        }
        if (r.contains("import")) {
            const Json& imp = r["import"];
            if (!(imp.isInt() && imp.asInt() == 0)) {
                t.status = !imp.isInt() || imp.asInt() == 1 ? "excluded" : "refused: import exit " + std::to_string(imp.asInt());
                return t;
            }
        }
        std::string path, refused;
        Json exit;
        auto env = envOf(r["run"], path, refused, exit);
        if (!refused.empty()) return refusedRead(t, path, refused);
        if (!exit.isInt() || exit.asInt() == 1 || (exit.asInt() != 0 && !env)) {
            t.status = "excluded";
            return t;
        }
        if (exit.asInt() != 0) {
            const Json& err = (*env)["error"];
            const Json code = err.isObject() ? err["code"] : Json();
            t.status = "refused: " + (code.isNull() ? std::string("None") : xs::pyStr(code));
            return t;
        }
        if (!env) throw EvidenceError(kExitValidation, "entry.validation.missing_key", "required key result missing in " + path);
        const Json& res = needObject(*env, "result", "", path);
        need(res, "run", "result", path);
        t.outcome = need(res, "outcome", "result", path);
        std::string lpath;
        auto log = envOf(r["log"], lpath, refused, exit);
        if (!refused.empty()) return refusedRead(t, lpath, refused);
        if (!exit.isInt() || exit.asInt() != 0 || !log || !truthy(*log)) {
            t.status = "excluded";
            t.outcome = Json();
            return t;
        }
        const Json& lres = needObject(*log, "result", "", lpath);
        for (const auto& rec : needArray(lres, "records", "result", lpath).asArray()) {
            const Json& step = need(rec, "step", "result.records[]", lpath);
            if (!step.isObject()) continue;
            const Json& kind = need(step, "kind", "result.records[].step", lpath);
            // evaluation and fault are optional: omitted when absent (autonomy_log.cpp record JSON)
            if (kind.isString() && kind.asString() == "check" && step.contains("evaluation") && truthy(step["evaluation"]))
                t.evals.push_back(summary(step["evaluation"], lpath));
            if (kind.isString() && kind.asString() == "locate" && step.contains("fault") && step["fault"].isObject()) {
                const Json& c = step["fault"]["code"];
                if (truthy(c)) t.faults[xs::pyStr(c)] += 1;
            }
        }
        t.status = "ok";
        t.hasFaults = true;
        return t;
    }

    RunT refusedRead(RunT& t, const std::string& path, const std::string& reason) {
        out.technicalFailures.push(technicalFailure(path, reason));
        t.status = "excluded";
        return t;
    }
};

struct Cell {
    std::string brief;
    std::int64_t seed = 0;
    std::vector<std::pair<std::string, RunT>> arms;  // insertion order: L R G S O L24
    const RunT* arm(const std::string& a) const {
        for (const auto& [k, v] : arms)
            if (k == a) return &v;
        return nullptr;
    }
    bool okArm(const std::string& a) const {
        const RunT* t = arm(a);
        return t && t->ok();
    }
};

struct Stats {
    const EntryInput& in;
    Json& calls;
    void log(const char* f, const char* m) {
        Json c = Json::object();
        c["function"] = Json(f);
        c["method"] = Json(m);
        calls.push(c);
    }
    Json paired(const std::vector<double>& d) {
        const bool fallback = in.steps["context"]["fallback_active"].isBool() && in.steps["context"]["fallback_active"].asBool();
        Json t;
        std::string method;
        if (fallback) {
            log("sign_test", "sign_test");
            t = xs::signTest(d);
            method = "sign_test";
        } else {
            log("wilcoxon_signed_rank", "wilcoxon_signed_rank_exact");
            t = xs::wilcoxonSignedRank(d);
            method = "wilcoxon_signed_rank_exact";
        }
        log("hodges_lehmann", "hodges_lehmann");
        const Json hl = xs::hodgesLehmann(d);
        Json r = Json::object();
        r["estimate"] = hl["estimate"];
        r["interval"] = hl["interval"];
        r["method"] = Json(method);
        r["interval_method"] = Json("percentile_bootstrap_ci");
        r["p_raw"] = t["p_greater"];
        r["n_units"] = Json(static_cast<std::int64_t>(d.size()));
        return r;
    }
};

using Value = std::function<std::optional<double>(const RunT&)>;

// `brief_means` + `contrast`: ids (sorted) and per-brief seed-mean differences a - b
std::pair<std::vector<std::string>, std::vector<double>> contrast(const std::vector<Cell>& cells, const std::string& a,
                                                                  const std::string& b, const Value& value) {
    auto means = [&](const std::string& arm) {
        std::map<std::string, std::vector<double>> by;
        for (const auto& c : cells) {
            const RunT* t = c.arm(arm);
            if (t && t->ok())
                if (auto v = value(*t)) by[c.brief].push_back(*v);
        }
        std::map<std::string, double> out;
        for (const auto& [k, v] : by) out[k] = xs::mean(v);
        return out;
    };
    const auto ma = means(a), mb = means(b);
    std::vector<std::string> ids;
    std::vector<double> d;
    for (const auto& [k, v] : ma)
        if (mb.count(k)) {
            ids.push_back(k);
            d.push_back(v - mb.at(k));
        }
    return {ids, d};
}

void writeJson(const EntryInput& in, EntryOutput& out, const std::string& name, const std::string& text) {
    if (!writeText(in.runDir / pathFromUtf8(name), text)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write " + name);
    out.written[name] = Json(*fileSha256(in.runDir / pathFromUtf8(name)));
}

Json earlyResult(const Json& early) {
    Json r = Json::object();
    Json cov = Json::array();
    Json row = Json::object();
    const std::string kind = early["kind"].asString();
    r["outcome"] = Json("not_estimable");
    if (kind == "no_binaries") {
        r["reason"] = Json("no binaries for configuration release");
        row["arm"] = Json("release");
        row["status"] = Json("no_binaries");
    } else {
        r["reason"] = Json("the build has no `studio auto run` (" + early["status"].asString() + ")");
        row["brief"] = early["brief"];
        row["seed"] = early["seed"];
        row["status"] = Json("no_command");
    }
    cov.push(row);
    r["coverage"] = cov;
    return r;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Json statsCalls = Json::array();
    Stats st{in, statsCalls};
    const Json& steps = in.steps;
    if (steps.contains("early") && !steps["early"].isNull()) {
        out.result = earlyResult(steps["early"]);
        out.statsCalls = statsCalls;
        return out;
    }
    // FR-004: without the run's MG-909 listing no recorded call can be read; refuse instead of excluding every unit
    if (!in.recorded || !in.recorded->hasListing())
        throw EvidenceError(kExitRefused, "entry.refused.recorded.no_manifest", "the run folder has no recorded-call listing");
    Reader rd{in, out, {}};
    for (const auto& f : arr(in.c("PLAN_FIELDS"))) rd.planFields.insert(f.asString());
    const std::size_t budget = static_cast<std::size_t>(in.c("BUDGET").asInt());
    const std::size_t traceBudget = static_cast<std::size_t>(in.c("TRACE_BUDGET").asInt());

    std::vector<Cell> cells;
    for (const auto& c : arr(need(steps, "cells", "steps", "steps.json"))) {
        Cell cell;
        cell.brief = c["brief"].asString();
        cell.seed = c["seed"].asInt();
        for (const char* a : {"L", "R", "G", "S"}) cell.arms.push_back({a, rd.run(c["arms"][a])});
        // O: the S run and singles at seeds s+1.., stopping at the first failure (realisation i = evaluation i + 1)
        RunT o;
        std::vector<Eval> evals;
        std::string bad;
        const auto& singles = arr(c["arms"]["O"]);
        const auto nO = static_cast<std::size_t>(in.c("N_O").asInt());
        for (std::size_t i = 0; i < nO; ++i) {
            RunT x = i == 0 ? *cell.arm("S") : (i - 1 < singles.size() ? rd.run(singles[i - 1]) : RunT{"excluded"});
            if (!x.ok() || x.evals.empty()) {
                bad = x.status;
                break;
            }
            evals.push_back(x.evals[0]);
        }
        if (!bad.empty()) {
            o.status = bad;
        } else {
            o.status = "ok";
            o.evals = evals;
            o.hasFaults = true;
            o.outcome = Json("best_of_12");
        }
        cell.arms.push_back({"O", o});
        cell.arms.push_back({"L24", rd.run(c["arms"]["L24"])});
        cells.push_back(std::move(cell));
    }

    // rerun census: every RERUN_EVERY-th cell rerun with L to the ceiling under stop D
    Json census = Json::object();
    {
        std::int64_t reproduced = 0;
        Json rows = Json::array();
        const auto& reruns = arr(need(steps, "census", "steps", "steps.json"));
        const auto every = static_cast<std::size_t>(in.c("RERUN_EVERY").asInt());
        std::vector<std::size_t> picked;
        for (std::size_t i = 0; i < cells.size(); i += every) picked.push_back(i);
        if (picked.empty() && !cells.empty()) picked.push_back(0);
        for (std::size_t k = 0; k < picked.size(); ++k) {
            const Cell& c = cells[picked[k]];
            const RunT* tr = c.arm("L24");
            const RunT again = rd.run(k < reruns.size() ? reruns[k] : Json());
            bool ok = tr && tr->ok() && again.ok() && !again.evals.empty() && again.evals.size() <= tr->evals.size();
            if (ok)
                for (std::size_t i = 0; i < again.evals.size(); ++i) ok = ok && again.evals[i].revision == tr->evals[i].revision;
            // a longer rerun can never equal a prefix of the original (the old list comparison)
            reproduced += ok;
            Json r = Json::object();
            r["brief"] = Json(c.brief);
            r["seed"] = Json(c.seed);
            r["reproduced"] = Json(ok);
            rows.push(r);
        }
        census["cells"] = Json(static_cast<std::int64_t>(picked.size()));
        census["reproduced"] = Json(reproduced);
        census["rows"] = rows;
    }

    // recorded-plan stratum (descriptive)
    Json recorded = Json::object();
    {
        const Json& rec = need(steps, "recorded", "steps", "steps.json");
        if (!rec["absent_reason"].isNull()) {
            recorded["outcome"] = Json("not_estimable");
            recorded["reason"] = rec["absent_reason"];
        } else {
            struct Row {
                std::string key, status;
                std::optional<double> aucL, aucO;
            };
            std::vector<Row> rows;
            for (const auto& r : arr(rec["rows"])) {
                Row row{r["provider"].asString() + "|" + r["label"].asString(), r["status"].asString(), {}, {}};
                if (row.status == "bindable") {
                    const Json& imp = r["import"];
                    if (!(imp.isInt() && imp.asInt() == 0)) {
                        row.status = "excluded";
                    } else {
                        const RunT lt = rd.run(r["L"]);
                        std::vector<Eval> oev;
                        for (const auto& s : arr(r["singles"])) {
                            const RunT o = rd.run(s);
                            if (o.ok() && !o.evals.empty()) oev.push_back(o.evals[0]);
                        }
                        row.status = "accepted";
                        if (lt.ok()) row.aucL = aucOf(lt.evals, budget);
                        if (!oev.empty()) row.aucO = aucOf(oev, budget);
                    }
                }
                rows.push_back(row);
            }
            std::vector<std::string> order;
            std::map<std::string, std::vector<const Row*>> by;
            for (const auto& r : rows) {
                if (!by.count(r.key)) order.push_back(r.key);
                by[r.key].push_back(&r);
            }
            Json groups = Json::object();
            for (const auto& k : order) {
                std::vector<double> l, o;
                std::int64_t acc = 0;
                for (auto* x : by[k])
                    if (x->status == "accepted" && x->aucL) {
                        ++acc;
                        l.push_back(*x->aucL);
                        if (x->aucO) o.push_back(*x->aucO);
                    }
                Json g = Json::object();
                g["itt_cells"] = Json(static_cast<std::int64_t>(by[k].size()));
                g["per_protocol_cells"] = Json(acc);
                g["mean_auc_l"] = acc ? Json(xs::mean(l)) : Json();
                g["mean_auc_o"] = acc ? Json(xs::mean(o)) : Json();
                groups[k] = g;
            }
            recorded["outcome"] = Json("descriptive");
            recorded["groups"] = groups;
            recorded["excluded"] = rec["excluded"];
            recorded["note"] = Json("mechanism result on recorded LLM-written plans; every later step offline; never a model result");
        }
    }

    // ---- finish: run files
    Json rows = Json::array();
    std::string traces;
    for (const auto& c : cells)
        for (const auto& [a, t] : c.arms) {
            Json r = Json::object();
            r["brief"] = Json(c.brief);
            r["seed"] = Json(c.seed);
            r["arm"] = Json(a);
            r["status"] = Json(t.status);
            r["outcome"] = t.outcome;
            r["evaluations"] = Json(static_cast<std::int64_t>(t.evals.size()));
            if (t.hasFaults) {
                Json f = Json::object();
                for (const auto& [k, v] : t.faults) f[k] = Json(v);
                r["faults"] = f;
            } else {
                r["faults"] = Json();
            }
            Json ev = Json::array();
            for (const auto& e : t.evals) {
                Json x = Json::object();
                x["revision"] = e.revision;
                x["note_share"] = optNum(e.noteShare);
                x["failed"] = strArray(e.failed);
                x["guard_flagged"] = Json(e.guard);
                ev.push(x);
            }
            r["evals"] = ev;
            traces += pyDumpsLine(r) + "\n";
            rows.push(r);
        }
    writeJson(in, out, "traces.jsonl", traces);
    const std::vector<std::string> curveArms = {"L", "O", "R", "G", "S"};
    {
        Json curves = Json::object();
        for (const auto& a : curveArms) {
            Json pts = Json::array();
            for (std::size_t t = 0; t < budget; ++t) {
                std::vector<double> v;
                for (const auto& c : cells)
                    if (c.okArm(a) && !c.arm(a)->evals.empty()) v.push_back(share(bestTrace(c.arm(a)->evals, budget)[t]));
                if (v.empty()) v.push_back(0.0);
                pts.push(Json(xs::mean(v)));
            }
            curves[a] = pts;
        }
        writeJson(in, out, "anytime-curves.json", pyDumps(curves, 1));
    }

    // stop rules over the L24 traces
    Json stops = Json::object();
    {
        const auto rs = rules();
        std::vector<std::vector<std::tuple<double, std::int64_t, double>>> per(rs.size());
        bool any = false;
        for (const auto& c : cells) {
            const RunT* tr = c.arm("L24");
            if (!tr || !tr->ok() || tr->evals.empty()) continue;
            any = true;
            const Trace trace = bestTrace(tr->evals, tr->evals.size());
            double oracle = 0;
            for (std::size_t i = 0; i < trace.size(); ++i) oracle = i == 0 ? share(trace[i]) : std::max(oracle, share(trace[i]));
            for (std::size_t k = 0; k < rs.size(); ++k) {
                const auto i = stopIndex(trace, rs[k]);
                const double s = share(trace[static_cast<std::size_t>(i - 1)]);
                per[k].push_back({s, i, oracle - s});
            }
        }
        Json srows = Json::array();
        if (any)
            for (std::size_t k = 0; k < rs.size(); ++k) {
                std::vector<double> a, b, c2;
                for (const auto& [x, y, z] : per[k]) {
                    a.push_back(x);
                    b.push_back(static_cast<double>(y));
                    c2.push_back(z);
                }
                Json r = Json::object();
                r["rule"] = Json(rs[k].name);
                r["cells"] = Json(static_cast<std::int64_t>(per[k].size()));
                r["mean_satisfaction"] = Json(xs::mean(a));
                r["mean_evaluations"] = Json(xs::mean(b));
                r["mean_regret"] = Json(xs::mean(c2));
                srows.push(r);
            }
        std::vector<double> d;
        const std::size_t iD = rs.size() - 2, iF8 = 4;
        for (std::size_t i = 0; i < per[iD].size() && i < per[iF8].size(); ++i)
            d.push_back(std::get<0>(per[iD][i]) - std::get<0>(per[iF8][i]));
        Json ni;
        if (!d.empty()) {
            st.log("percentile_bootstrap_ci", "percentile_bootstrap_ci");
            ni = xs::percentileBootstrapCi(d, [](const std::vector<double>& v) { return xs::mean(v); }, xs::kBootstrapResamples,
                                           xs::kBootstrapSeed, 0.90, "D_minus_fixed8");
        }
        std::int64_t late = 0;
        for (const auto& c : cells)
            if (c.okArm("L24")) late += firstFull(c.arm("L24")->evals, traceBudget).value_or(0) > 3;
        const double margin = in.c("NI_MARGIN").asDouble();
        Json dm = Json::object();
        dm["n"] = Json(static_cast<std::int64_t>(d.size()));
        dm["estimate"] = d.empty() ? Json() : Json(xs::mean(d));
        dm["lower_bound_95_one_sided"] = ni.isNull() ? Json() : ni["interval"].asArray()[0];
        dm["margin"] = in.c("NI_MARGIN");
        const Json lo = ni.isNull() ? Json() : ni["interval"].asArray()[0];
        dm["non_inferior"] = Json(!ni.isNull() && lo.isNumber() && lo.asDouble() > margin);
        stops["rows"] = srows;
        stops["d_minus_fixed8"] = dm;
        stops["first_full_after_iteration_3"] = Json(late);
        stops["rerun_census"] = census;
        writeJson(in, out, "stop-rules.json", pyDumps(stops, 1));
    }

    // guards: seam ids the objective read (L/R/G) and the guard seams reported per arm
    Json guards = Json::object();
    {
        std::set<std::string> objective, seen;
        for (const auto& c : cells) {
            for (const char* a : {"L", "R", "G"})
                if (c.okArm(a))
                    for (const auto& e : c.arm(a)->evals)
                        for (const auto& i : e.seamIds) objective.insert(i);
            for (const auto& [a, t] : c.arms)
                if (t.ok())
                    for (const auto& e : t.evals)
                        for (const auto& [k, v] : e.seams) seen.insert(k);
        }
        std::vector<std::string> guardIds;
        for (const auto& g : arr(in.c("GUARD_IDS")))
            if (!objective.count(g.asString())) guardIds.push_back(g.asString());
        for (const auto& g : seen)
            if (!objective.count(g)) guardIds.push_back(g);
        Json perArm = Json::object();
        for (const char* a : {"L", "R", "G", "S", "O"}) {
            std::vector<const Eval*> finals;
            for (const auto& c : cells)
                if (c.okArm(a) && !c.arm(a)->evals.empty()) finals.push_back(bestTrace(c.arm(a)->evals, budget).back());
            std::int64_t flagged = 0;
            for (auto* e : finals) flagged += e->guard;
            Json seams = Json::object();
            for (const auto& g : guardIds) {
                std::vector<double> v;
                for (auto* e : finals)
                    if (e->hasSeam(g)) v.push_back(e->seam(g));
                if (!v.empty()) seams[g] = Json(xs::mean(v));
            }
            Json pa = Json::object();
            pa["cells"] = Json(static_cast<std::int64_t>(finals.size()));
            pa["recurrence_flagged"] = Json(flagged);
            pa["seams"] = seams;
            perArm[a] = pa;
        }
        guards["objective_seam_ids"] = strArray(std::vector<std::string>(objective.begin(), objective.end()));
        guards["guard_ids"] = strArray(guardIds);
        guards["per_arm"] = perArm;
        // json.dumps(indent=1) without sort_keys: objective_seam_ids before guard_ids, as the old dict
        const std::string text = "{\n \"objective_seam_ids\": " + indentTail(pyDumps(guards["objective_seam_ids"], 1)) +
                                 ",\n \"guard_ids\": " + indentTail(pyDumps(guards["guard_ids"], 1)) + "\n}";
        writeJson(in, out, "objective-seam-ids.json", text);
    }

    // failed-constraint cases (repair vs resample)
    Json fc = Json::object();
    {
        auto restoredBy = [&](const std::vector<Eval>& evals, const std::string& check, const std::vector<std::string>& initial,
                              std::size_t r) {
            const Trace t = bestTrace(evals, r + 1);
            if (t.empty()) return false;
            const Eval* e = t.back();
            if (std::find(e->failed.begin(), e->failed.end(), check) != e->failed.end()) return false;
            std::set<std::string> allowed(initial.begin(), initial.end());
            allowed.erase(check);
            for (const auto& f : e->failed)
                if (!allowed.count(f)) return false;
            return true;
        };
        Json cases = Json::array();
        std::int64_t byc = 0, b = 0, cc = 0;
        std::vector<std::int64_t> perL(4, 0), perR(4, 0);
        const auto maxCases = static_cast<std::size_t>(in.c("CASES").asInt());
        for (const auto& c : cells) {
            const RunT *s = c.arm("S"), *lt = c.arm("L"), *rt = c.arm("R");
            if (!(s && s->ok() && !s->evals.empty() && lt && rt && lt->ok() && rt->ok())) continue;
            const Eval& first = s->evals[0];
            if (first.noteFailed.size() != 1) continue;
            const std::string chk = first.noteFailed[0];
            bool same = lt->evals.size() == rt->evals.size();
            for (std::size_t i = 0; same && i < lt->evals.size(); ++i) same = lt->evals[i].revision == rt->evals[i].revision;
            Json row = Json::object();
            row["brief"] = Json(c.brief);
            row["seed"] = Json(c.seed);
            row["check"] = Json(chk);
            row["label"] = Json(same ? "by_construction" : "contrast");
            Json lr = Json::array(), rr = Json::array();
            std::vector<bool> lv, rv;
            for (std::size_t r = 1; r <= 4; ++r) {
                lv.push_back(restoredBy(lt->evals, chk, first.failed, r));
                rv.push_back(restoredBy(rt->evals, chk, first.failed, r));
                lr.push(Json(bool(lv.back())));
                rr.push(Json(bool(rv.back())));
            }
            row["l_rounds"] = lr;
            row["r_rounds"] = rr;
            cases.push(row);
            if (same) ++byc;
            else {
                b += lv[1] && !rv[1];
                cc += rv[1] && !lv[1];
            }
            for (std::size_t r = 0; r < 4; ++r) {
                perL[r] += lv[r];
                perR[r] += rv[r];
            }
            if (cases.size() == maxCases) break;
        }
        fc["cases"] = cases;
        fc["n"] = Json(static_cast<std::int64_t>(cases.size()));
        fc["by_construction"] = Json(byc);
        fc["requested"] = in.c("CASES");
        Json mc = Json::object();
        mc["b_l_only"] = Json(b);
        mc["c_r_only"] = Json(cc);
        fc["mcnemar"] = mc;
        st.log("mcnemar_exact", "exact_mcnemar");
        fc["mcnemar_p_raw"] = Json(xs::mcnemarExact(b, cc, "greater"));
        Json pr = Json::object();
        Json l = Json::array(), r = Json::array();
        for (auto x : perL) l.push(Json(x));
        for (auto x : perR) r.push(Json(x));
        pr["l"] = l;
        pr["r"] = r;
        fc["restored_per_round"] = pr;
        writeJson(in, out, "repair-vs-resample.json", pyDumps(fc, 1));
    }
    Json coverage = Json::array();
    for (const auto& r : rows.asArray()) {
        Json c = Json::object();
        for (const char* k : {"brief", "seed", "arm", "status"}) c[k] = r[k];
        coverage.push(c);
    }

    // census k: briefs whose single-pass share changes with the seed (O realisations, every seed)
    std::int64_t k = 0;
    {
        std::map<std::string, std::set<double>> values;
        for (const auto& c : cells)
            if (c.okArm("O"))
                for (const auto& e : c.arm("O")->evals) values[c.brief].insert(share(&e));
        for (const auto& [b, v] : values) k += v.size() > 1;
    }
    const Value aucV = [budget](const RunT& t) { return aucOf(t.evals, budget); };
    const auto [ids, d] = contrast(cells, "L", "O", aucV);

    // C13 raw table: per brief and seed, AUC(L) minus AUC(O)
    {
        std::vector<Json> raw;
        std::vector<std::string> briefs;
        for (const auto& c : cells)
            if (std::find(briefs.begin(), briefs.end(), c.brief) == briefs.end()) briefs.push_back(c.brief);
        for (const auto& b : briefs) {
            SeedValues va, vb;
            std::vector<std::int64_t> seeds;
            for (const auto& c : cells) {
                if (c.brief != b) continue;
                seeds.push_back(c.seed);
                for (auto [arm, sv] : {std::pair<const char*, SeedValues*>{"L", &va}, {"O", &vb}})
                    if (c.okArm(arm)) {
                        const auto v = aucOf(c.arm(arm)->evals, budget);
                        bool found = false;
                        for (auto& [s, x] : *sv)
                            if (s == c.seed) {
                                x = v;
                                found = true;
                            }
                        if (!found) sv->push_back({c.seed, v});
                    }
            }
            for (auto& r : rawArmRows(b, "O", seeds, va, vb)) raw.push_back(r);
        }
        writeRawTable(in, out, raw, "O");
    }

    Json secondary = Json::object();
    secondary["census_k"] = Json(k);
    {
        Json eob = Json::object(), etf = Json::object();
        for (const auto& a : curveArms) {
            std::vector<double> v;
            for (const auto& c : cells)
                if (c.okArm(a) && !c.arm(a)->evals.empty())
                    v.push_back(share(bestTrace(c.arm(a)->evals, budget).back()) == 1.0 ? 1.0 : 0.0);
            if (v.empty()) v.push_back(0.0);
            eob[a] = Json(xs::mean(v));
        }
        for (const char* a : {"L", "O", "R", "G"}) {
            std::vector<double> v;
            for (const auto& c : cells)
                if (c.okArm(a))
                    if (auto x = firstFull(c.arm(a)->evals, budget)) v.push_back(static_cast<double>(*x));
            if (v.empty()) v.push_back(0.0);
            etf[a] = Json(xs::mean(v));
        }
        secondary["end_of_budget_full"] = eob;
        secondary["evaluations_to_first_full"] = etf;
    }
    secondary["guards"] = guards;
    {
        Json f = Json::object();
        for (const char* a : {"L", "R", "G"}) {
            std::map<std::string, std::int64_t> sum;
            for (const auto& c : cells)
                if (const RunT* t = c.arm(a))
                    for (const auto& [code, n] : t->faults) sum[code] += n;
            Json s = Json::object();
            for (const auto& [code, n] : sum) s[code] = Json(n);
            f[a] = s;
        }
        secondary["faults"] = f;
        Json pl = Json::object();
        for (const char* a : {"L", "O", "S"}) {
            std::int64_t n = 0, m = 0;
            for (const auto& c : cells)
                if (c.okArm(a) && !c.arm(a)->evals.empty()) {
                    ++n;
                    m += c.arm(a)->evals[0].planOk;
                }
            if (!n) continue;
            Json x = Json::object();
            x["cells"] = Json(n);
            x["plan_fields_met_at_first"] = Json(m);
            pl[a] = x;
        }
        secondary["plan_level_by_construction"] = pl;
        Json sr = Json::object();
        sr["rows"] = Json(static_cast<std::int64_t>(stops["rows"].size()));
        sr["d_minus_fixed8"] = stops["d_minus_fixed8"];
        sr["rerun_reproduced"] = Json(std::to_string(census["reproduced"].asInt()) + "/" + std::to_string(census["cells"].asInt()));
        secondary["stop_rules"] = sr;
        Json rv = Json::object();
        for (const char* key : {"n", "by_construction", "mcnemar", "restored_per_round"}) rv[key] = fc[key];
        secondary["repair_vs_resample"] = rv;
        secondary["recorded_plan_stratum"] = recorded;
    }
    Json secondaries = Json::array();
    for (const char* other : {"R", "G", "S"}) {
        const auto [i2, d2] = contrast(cells, "L", other, aucV);
        Json s = Json::object();
        s["id"] = Json(std::string("L-") + other);
        if (!d2.empty()) {
            const Json pr = st.paired(d2);  // keep the result alive for the loop (no range-for over a temporary's member)
            for (const auto& [kk, v] : pr.asObject()) s[kk] = v;
        } else {
            s["p_raw"] = Json();
            s["n_units"] = Json(std::int64_t{0});
        }
        secondaries.push(s);
    }
    {
        Json m = Json::object();
        m["id"] = Json("repair_vs_resample.mcnemar");
        m["method"] = Json("exact_mcnemar");
        m["b_l_only"] = fc["mcnemar"]["b_l_only"];
        m["c_r_only"] = fc["mcnemar"]["c_r_only"];
        m["p_raw"] = fc["mcnemar_p_raw"];
        secondaries.push(m);
    }
    Json res = Json::object();
    const auto nSongs = in.c("SONG_IDS").size();
    if (d.empty() || ids.size() < nSongs) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("incomplete: " + std::to_string(ids.size()) + " of " + std::to_string(nSongs) +
                             " briefs observed in both L and O");
        res["coverage"] = coverage;
        res["secondary"] = secondary;
        res["secondaries"] = secondaries;
        out.result = res;
        out.statsCalls = statsCalls;
        return out;
    }
    Json primary = st.paired(d);
    const auto n = static_cast<std::int64_t>(d.size());
    const double mde = xs::mde([n](double e) { return xs::powerWilcoxon(n, e)["power"].asDouble(); }, xs::kPowerTarget, 0.0, 5.0);
    primary["metric"] = Json("brief-level anytime AUC of the best-so-far note-level share over evaluations 1-12, "
                             "L minus O (seed mean)");
    primary["census_k"] = Json(k);
    primary["mde"] = std::isnan(mde) ? Json() : Json(mde);
    primary["mde_note"] = std::isnan(mde) ? Json("power 0.8 not reached for d <= 5 at n = " + std::to_string(n)) : Json();
    const auto censusMin = in.c("CENSUS_MIN").asInt();
    if (k < censusMin) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("not testable on this fixture set: seed-sensitivity census k = " + std::to_string(k) + " < " +
                             std::to_string(censusMin));
        res["primary"] = primary;
        res["secondary"] = secondary;
        res["secondaries"] = secondaries;
        res["coverage"] = coverage;
        out.result = res;
        out.statsCalls = statsCalls;
        return out;
    }
    const double p = primary["p_raw"].asDouble();
    const double est = primary["estimate"].isNumber() ? primary["estimate"].asDouble() : xs::kNaN;
    const Json& iv = primary["interval"];
    std::string outcome = "null";
    if (p < 0.05 && est > 0) outcome = "support";
    else if (est < 0 && iv.isArray() && iv.size() > 1 && iv.asArray()[1].isNumber() && iv.asArray()[1].asDouble() < 0)
        outcome = "contrary";
    res["outcome"] = Json(outcome);
    res["primary"] = primary;
    res["secondary"] = secondary;
    res["secondaries"] = secondaries;
    res["coverage"] = coverage;
    out.result = res;
    out.statsCalls = statsCalls;
    return out;
}

}  // namespace

EntryDef e29Entry() {
    EntryDef e;
    e.id = "E29";
    e.summary = "autonomous loop vs one-shot best-of-N at matched compute (MG-787, R6-097; migrated by MG-933)";
    e.constants = constants();
    e.methods = {"wilcoxon_signed_rank_exact", "sign_test", "hodges_lehmann", "percentile_bootstrap_ci", "exact_mcnemar"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
