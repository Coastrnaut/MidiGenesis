// MG-286 comparative benchmark. See include/midigenesis/evolution/comparative_benchmark.h. Pure C++20, no Qt, no
// network: no provider is ever called here.
#include "midigenesis/evolution/comparative_benchmark.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>

#include "midigenesis/ai/ai.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/critic_guided.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/midi/smf.h"

namespace mg::bench {

namespace {

double round6(double v) {
    if (!std::isfinite(v)) return v;
    char b[64];
    std::snprintf(b, sizeof b, "%.6f", v);
    double r = std::strtod(b, nullptr);
    return r == 0.0 ? 0.0 : r;
}

Json num(double v) { return std::isfinite(v) ? Json(round6(v)) : Json(nullptr); }

// p-values keep 6 significant digits (tiny p must not print as 0).
Json numP(double v) {
    if (!std::isfinite(v)) return Json(nullptr);
    char b[64];
    std::snprintf(b, sizeof b, "%.6g", v);
    return Json(std::strtod(b, nullptr));
}

std::string pairKey(const std::string& prompt, std::uint64_t seed) { return prompt + "#" + std::to_string(seed); }

std::map<std::string, const analysis::MetricValue*> byId(const std::vector<analysis::MetricValue>& v) {
    std::map<std::string, const analysis::MetricValue*> m;
    for (const auto& x : v) m[x.id] = &x;
    return m;
}

double fitnessOf(const Composition& c) {
    const auto all = analysis::computeSymbolicMetrics(c);
    const auto m = byId(all);
    double sum = 0.0;
    int n = 0;
    for (const auto& id : fitnessMetrics()) {
        auto it = m.find(id);
        if (it == m.end() || it->second->unknown) continue;
        sum += it->second->value;
        ++n;
    }
    return n ? sum / n : 0.0;
}

// Identity fingerprint of a benchmark cell: SMF export version 1 bytes, so the committed comparative report stays
// comparable across the version 2 export change (owner 2026-12-01).
std::string midiHash(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V1))); }

ai::ConstraintSet constraintsFor(const Prompt& p) {
    auto c = ai::compilePrompt(p.text);
    if (!c.tempo && p.tempoHint) c.tempo = *p.tempoHint;
    if (!c.genre && p.genreHint && gen::findPreset(*p.genreHint)) c.genre = *p.genreHint;
    return c;
}

Result<Composition> viaMgl(const ai::SongPlan& plan, std::uint64_t seed) {
    using R = Result<Composition>;
    auto mig = mgl::migrateJson(ai::planToJson(plan));
    if (!mig.ok()) return R::fail("bench.generation_failed", "MGL migration of the plan failed" + (mig.diagnostics.empty() ? std::string() : ": " + mig.diagnostics.front().message));
    auto doc = mgl::fromJson(*mig.json);
    if (!doc.ok()) return R::fail("bench.generation_failed", "MGL load failed" + (doc.diagnostics.empty() ? std::string() : ": " + doc.diagnostics.front().message));
    mgl::CompileOptions opt;
    opt.seed = seed;
    auto res = mgl::compile(*doc.document, opt);
    if (!res.ok()) return R::fail("bench.generation_failed", "MGL compile failed" + (res.diagnostics.empty() ? std::string() : ": " + res.diagnostics.front().message));
    return *res.composition;
}

void refine(Composition& c, std::uint64_t seed, int budget, Cell* cell) {
    const evo::ScoreFn fit = [](const Composition& x) { return fitnessOf(x); };
    const double start = fitnessOf(c);
    if (cell) { cell->fitnessStart = round6(start); cell->fitnessEnd = round6(start); cell->evaluations = 1; }
    const auto critique = evo::offlineCritique(c);
    const auto plan = evo::critiqueToOperators(critique, c);
    auto run = evo::critiqueGuidedSearch(c, plan, budget, seed, fit);
    if (!run) {
        if (cell) cell->note = "refinement skipped: " + run.error().code + " (" + run.error().message + ")";
        return;
    }
    c = run.value().best;
    if (cell) {
        cell->proposals = run.value().proposals;
        cell->accepted = run.value().accepted;
        cell->evaluations = run.value().evaluations;
        cell->fitnessEnd = round6(run.value().final);
    }
}

}  // namespace

std::string promptSetSha256(std::string_view text) {
    std::string norm;
    norm.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n') continue;
        norm += text[i];
    }
    return sha256Hex(norm);
}

Result<PromptSet> loadPromptSet(std::string_view text, const std::string& expectedSha256, PromptMode mode) {
    using R = Result<PromptSet>;
    const auto sha = promptSetSha256(text);
    if (mode == PromptMode::FinalEvaluation && expectedSha256.empty())
        return R::fail("bench.sealed", "the final evaluation needs the holdout hash committed in a frozen preregistration");
    if (!expectedSha256.empty() && sha != expectedSha256)
        return R::fail("bench.hash_mismatch", "prompt file hash " + sha.substr(0, 12) + " does not match the expected " + expectedSha256.substr(0, 12) + "; not read");
    auto j = Json::parse(text);
    if (!j || !j.value().isObject()) return R::fail("bench.bad_prompts", "prompt file is not a JSON object");
    PromptSet s;
    s.sha256 = sha;
    s.set = j.value()["set"].asString();
    if (j.value()["schema"].asString() != "midigenesis.prompts" || (s.set != "tuning" && s.set != "holdout"))
        return R::fail("bench.bad_prompts", "not a midigenesis.prompts tuning or holdout set");
    if (mode == PromptMode::Development && s.set == "holdout")
        return R::fail("bench.sealed", "the holdout set is sealed; development runs use the tuning set only");
    if (mode == PromptMode::FinalEvaluation && s.set != "holdout")
        return R::fail("bench.sealed", "the final evaluation runs on the holdout set only");
    if (!j.value()["prompts"].isArray() || j.value()["prompts"].asArray().empty()) return R::fail("bench.bad_prompts", "no prompts");
    std::set<std::string> ids;
    for (const auto& p : j.value()["prompts"].asArray()) {
        Prompt q;
        q.id = p["id"].asString();
        q.text = p["text"].asString();
        if (q.id.empty() || q.text.empty() || !ids.insert(q.id).second) return R::fail("bench.bad_prompts", "prompt needs a unique id and text");
        const auto& h = p["hints"];
        if (h.isObject()) {
            if (h["genre"].isString()) q.genreHint = h["genre"].asString();
            if (h["tempo"].isNumber()) q.tempoHint = h["tempo"].asDouble();
        }
        s.prompts.push_back(q);
    }
    return s;
}

const std::vector<Outcome>& outcomes() {
    static const std::vector<Outcome> o = {{"O1", "harmony.cadence_coverage", true},
                                           {"O2", "longform.final_resolution", false},
                                           {"O3", "longform.energy_arc_fit", true},
                                           {"O4", "melody.phrase_development", false},
                                           {"O5", "interval.gap_fill", false}};
    return o;
}

const std::vector<std::string>& offlineArms() {
    static const std::vector<std::string> a = {"A0", "A1", "A2", "A3"};
    return a;
}

std::vector<std::string> fitnessMetrics() {
    std::vector<std::string> out;
    for (const auto& id : evo::defaultOfflineCriticMetrics()) {
        const auto* s = analysis::findMetricSpec(id);
        if (s && s->kind == analysis::MetricKind::Conformance) out.push_back(id);
    }
    return out;
}

const std::vector<BlockedArm>& blockedArms() {
    static const std::vector<BlockedArm> b = {
        {"local-llm", "Local Qwen model through an LM Studio endpoint planning MGL", "blocked",
         "no owner-enabled local endpoint or model in this run; no call was made"},
        {"claude-direct-mgl", "Claude writing MGL directly (official API)", "blocked",
         "no owner consent, credentials or budget (MG-167..181); no call was made"},
        {"claude-tools", "Claude orchestrating the MCP musical tools", "blocked",
         "no owner consent, credentials or budget (MG-167..181); no call was made"},
        {"A4", "Preregistered arm A4: A1 with the optional Claude planner", "blocked",
         "no owner consent, credentials or budget; comparison A4 vs A1 not run and counted as p = 1 in the Holm family"}};
    return b;
}

Status validateConfig(const BenchConfig& c) {
    auto bad = [](const std::string& m) { return Status::fail("bench.bad_config", m); };
    if (c.seeds.empty() || c.seeds.size() > 10) return bad("1..10 seeds");
    if (c.arms.empty()) return bad("no arms");
    for (const auto& a : c.arms)
        if (std::find(offlineArms().begin(), offlineArms().end(), a) == offlineArms().end()) return bad("unknown offline arm " + a);
    if (c.critiqueBudget < 1 || c.critiqueBudget > 10000) return bad("critique budget must be 1..10000");
    if (c.maxPrompts < 0) return bad("maxPrompts must be >= 0");
    if (c.resamples < 1 || c.resamples > 1000000) return bad("resamples must be 1..1000000");
    if (!(c.alpha > 0 && c.alpha < 1)) return bad("alpha must be in (0, 1)");
    return okStatus();
}

namespace {
Result<Composition> generateArmImpl(const std::string& arm, const Prompt& p, std::uint64_t seed, const BenchConfig& cfg, Cell* cell) {
    using R = Result<Composition>;
    if (arm != "A0" && arm != "A1" && arm != "A2" && arm != "A3") return R::fail("bench.unknown_arm", "no offline generator for arm " + arm);
    const auto t0 = std::chrono::steady_clock::now();
    if (cell) { *cell = Cell{}; cell->arm = arm; cell->promptId = p.id; cell->seed = seed; cell->status = "failed"; }
    const auto c = constraintsFor(p);
    Result<Composition> comp = R::fail("bench.generation_failed", "not generated");
    if (arm == "A3") {
        gen::ComposeRequest req;
        req.preset = c.genre.value_or("progressive_trance");
        req.tempo = c.tempo;
        req.key = c.key;
        if (c.meter) { req.meterNumerator = c.meter->first; req.meterDenominator = c.meter->second; }
        req.seed = seed;
        comp = gen::composeSong(req);
    } else {
        auto plan = ai::planFromConstraints(c, seed);
        if (!plan) comp = R::fail("bench.generation_failed", "planner: " + plan.error().message);
        else if (arm == "A0") comp = gen::composeSong(ai::requestFromPlan(plan.value(), seed));
        else comp = viaMgl(plan.value(), seed);
    }
    if (!comp) {
        if (cell) { cell->error = comp.error().code + ": " + comp.error().message; cell->millis = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); }
        return comp;
    }
    Composition out = comp.value();
    if (cell) cell->evaluations = 1;
    if (arm == "A1" || arm == "A3") refine(out, seed, cfg.critiqueBudget, cell);
    if (cell) {
        const auto all = analysis::computeSymbolicMetrics(out);
        const auto m = byId(all);
        for (const auto& o : outcomes()) {
            auto it = m.find(o.metric);
            if (it == m.end() || it->second->unknown) cell->outcomes[o.id] = std::nullopt;
            else cell->outcomes[o.id] = round6(it->second->value);
        }
        cell->midiSha256 = midiHash(out);
        cell->status = "ok";
        cell->millis = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    }
    return out;
}
}  // namespace

Result<Composition> generateArm(const std::string& arm, const Prompt& p, std::uint64_t seed, const BenchConfig& cfg, Cell* cell) {
    // An exception from an engine is recorded as a failed cell with its message (never dropped, never fatal).
    try {
        return generateArmImpl(arm, p, seed, cfg, cell);
    } catch (const std::exception& e) {
        if (cell) { cell->status = "failed"; cell->error = std::string("bench.engine_exception: ") + e.what(); cell->outcomes.clear(); cell->midiSha256.clear(); }
        return Result<Composition>::fail("bench.engine_exception", e.what());
    }
}

void computeComparisons(BenchReport& r) {
    r.comparisons.clear();
    std::map<std::string, std::map<std::string, const Cell*>> byArm;   // arm -> prompt#seed -> cell
    for (const auto& c : r.cells) byArm[c.arm][pairKey(c.promptId, c.seed)] = &c;
    static const std::vector<std::pair<std::string, std::pair<std::string, std::string>>> cmps = {
        {"A1 vs A0", {"A1", "A0"}}, {"A2 vs A1", {"A2", "A1"}}, {"A3 vs A1", {"A3", "A1"}}, {"A4 vs A1", {"A4", "A1"}}};
    for (const auto& [id, arms] : cmps) {
        for (const auto& o : outcomes()) {
            ComparisonResult res;
            res.comparison = id;
            res.outcome = o.id;
            res.metric = o.metric;
            res.primary = o.primary;
            auto t = byArm.find(arms.first), ref = byArm.find(arms.second);
            if (t == byArm.end() || ref == byArm.end()) {
                res.note = "arm " + (t == byArm.end() ? arms.first : arms.second) + " not run (blocked or absent)";
                r.comparisons.push_back(res);
                continue;
            }
            std::set<std::string> keys;
            for (const auto& [k, v] : t->second) keys.insert(k);
            for (const auto& [k, v] : ref->second) keys.insert(k);
            std::vector<double> diffs;
            for (const auto& k : keys) {
                auto a = t->second.find(k), b = ref->second.find(k);
                if (a == t->second.end() || b == ref->second.end() || a->second->status != "ok" || b->second->status != "ok") { ++res.excluded; continue; }
                auto va = a->second->outcomes.find(o.id), vb = b->second->outcomes.find(o.id);
                if (va == a->second->outcomes.end() || vb == b->second->outcomes.end() || !va->second || !vb->second) { ++res.excluded; continue; }
                diffs.push_back(*va->second - *vb->second);
            }
            res.pairs = static_cast<int>(diffs.size());
            if (diffs.empty()) { res.note = "no complete pair: all " + std::to_string(res.excluded) + " pairs excluded (unknown value or failed cell)"; r.comparisons.push_back(res); continue; }
            res.run = true;
            res.meanDifference = stats::mean(diffs);
            res.test = stats::wilcoxonSignedRank(diffs);
            res.r = stats::rankBiserial(res.test);
            res.ci = stats::bootstrapRankBiserial(diffs, r.config.resamples, r.config.bootstrapSeed);
            if (res.test.n == 0) res.note = "no non-zero differences";
            r.comparisons.push_back(res);
        }
    }
    // Holm over the 12 preregistered primary cells: O1, O3 (here) and O6 (human study, owner-blocked: not run)
    std::vector<stats::FamilyCell> cells;
    for (const char* oid : {"O1", "O3", "O6"})
        for (const auto& [id, arms] : cmps) {
            stats::FamilyCell f;
            f.id = std::string(oid) + ":" + id;
            for (const auto& c : r.comparisons)
                if (c.outcome == oid && c.comparison == id && c.run) f.p = c.test.pTwoSided;
            cells.push_back(f);
        }
    r.family = stats::holm(cells, r.config.alpha);
    for (auto& c : r.comparisons)
        for (const auto& h : r.family)
            if (h.id == c.outcome + ":" + c.comparison) { c.holmAdjustedP = h.adjustedP; c.holmRejected = h.rejected; }
    r.limitations = {
        "Tuning-set (development) results: exploratory. The preregistered confirmatory analysis runs on the sealed holdout in the owner-run final evaluation, which has not been run.",
        "Outcomes are registered conformance metrics (estimates of conventional stylistic properties); a difference is not a difference in musical quality.",
        "Critique refinement (A1, A3) maximises the mean of " + std::to_string(fitnessMetrics().size()) +
            " conformance metrics that include interval.gap_fill (O5); A1/A3 gains on O5 are partly by construction. No primary outcome is in the fitness.",
        "Arm mapping operationalises the preregistration v1 arm descriptions with the current code; A0 runs today's round-1 code path, not the frozen round-1 binary.",
        "Human outcome O6 (owner-blocked study, MG-285) and arm A4 (no consent, credentials or budget) are not run and count as p = 1 in the Holm family.",
        "Real-model arms (local LLM, Claude direct MGL, Claude tools) are blocked; no provider was called; mocks are not results.",
        "Wall time is measured on one development machine and reported separately from the deterministic results."};
    std::map<std::string, std::pair<int, std::string>> failed;
    for (const auto& c : r.cells)
        if (c.status != "ok") { auto& f = failed[c.arm]; if (f.first++ == 0) f.second = c.error; }
    for (const auto& [arm, f] : failed)
        r.limitations.push_back(std::to_string(f.first) + " cell(s) of arm " + arm + " failed and are excluded from every pair (first error: " + f.second +
                                "); the errors are recorded per cell.");
    std::map<std::string, std::map<std::string, int>> unknown;
    for (const auto& c : r.cells)
        for (const auto& o : outcomes()) {
            auto it = c.outcomes.find(o.id);
            if (c.status == "ok" && (it == c.outcomes.end() || !it->second)) ++unknown[c.arm][o.id];
        }
    for (const auto& [arm, byOutcome] : unknown)
        for (const auto& [oid, n] : byOutcome)
            r.limitations.push_back("Outcome " + oid + " is unknown for arm " + arm + " in " + std::to_string(n) +
                                    " cell(s) (the metric reports insufficient input, e.g. no chord map); those pairs are excluded and counted.");
}

Result<BenchReport> runBenchmark(const PromptSet& set, const BenchConfig& cfg, const std::atomic<bool>* cancel) {
    using R = Result<BenchReport>;
    if (auto st = validateConfig(cfg); !st) return R::fail(st.error().code, st.error().message);
    BenchReport r;
    r.config = cfg;
    r.promptSet = set.set;
    r.promptSha256 = set.sha256;
    const std::size_t n = cfg.maxPrompts > 0 ? std::min<std::size_t>(static_cast<std::size_t>(cfg.maxPrompts), set.prompts.size()) : set.prompts.size();
    r.prompts = static_cast<int>(n);
    for (std::size_t i = 0; i < n; ++i)
        for (auto seed : cfg.seeds)
            for (const auto& arm : cfg.arms) {
                if (cancel && cancel->load()) return R::fail("bench.cancelled", "benchmark cancelled");
                Cell c;
                (void)generateArm(arm, set.prompts[i], seed, cfg, &c);
                r.cells.push_back(c);
            }
    computeComparisons(r);
    return r;
}

Json reportToJson(const BenchReport& r) {
    Json j = Json::object();
    j["schema"] = kReportSchema;
    j["version"] = kReportVersion;
    j["disclaimer"] = kDisclaimer;
    j["preregistration_version"] = 1;
    Json cfg = Json::object();
    Json seeds = Json::array();
    for (auto s : r.config.seeds) seeds.push(static_cast<std::int64_t>(s));
    cfg["seeds"] = seeds;
    Json armList = Json::array();
    for (const auto& a : r.config.arms) armList.push(a);
    cfg["arms"] = armList;
    cfg["critique_budget"] = r.config.critiqueBudget;
    cfg["max_prompts"] = r.config.maxPrompts;
    cfg["resamples"] = r.config.resamples;
    cfg["bootstrap_seed"] = static_cast<std::int64_t>(r.config.bootstrapSeed);
    cfg["alpha"] = r.config.alpha;
    j["config"] = cfg;
    Json ps = Json::object();
    ps["set"] = r.promptSet;
    ps["sha256"] = r.promptSha256;
    ps["prompts"] = r.prompts;
    j["prompt_set"] = ps;
    Json arms = Json::object();
    arms["A0"] = "round-1 path: prompt compiler -> algorithmic planner -> song request -> composeSong";
    arms["A1"] = "A2 followed by offline critique-guided refinement (MG-281) with the shared proposal budget";
    arms["A2"] = "same plan as round-1 plan JSON -> MGL migration 0 -> 1 -> MGL compiler (round-2 path), no critique";
    arms["A3"] = "direct preset request (no plan sections) followed by the same refinement and budget";
    j["arms"] = arms;
    Json fit = Json::object();
    Json fm = Json::array();
    Json overlap = Json::array();
    for (const auto& m : fitnessMetrics()) {
        fm.push(m);
        for (const auto& o : outcomes()) if (o.metric == m) overlap.push(o.id);
    }
    fit["metrics"] = fm;
    fit["definition"] = "mean normalised value of the listed metrics, unknown values skipped";
    fit["overlap_with_outcomes"] = overlap;
    fit["budget_per_cell"] = r.config.critiqueBudget;
    j["fitness"] = fit;
    Json oc = Json::array();
    for (const auto& o : outcomes()) {
        Json x = Json::object();
        x["id"] = o.id;
        x["metric"] = o.metric;
        x["primary"] = o.primary;
        oc.push(x);
    }
    j["outcomes"] = oc;
    Json cells = Json::array();
    for (const auto& c : r.cells) {
        Json x = Json::object();
        x["arm"] = c.arm;
        x["prompt"] = c.promptId;
        x["seed"] = static_cast<std::int64_t>(c.seed);
        x["status"] = c.status;
        if (!c.error.empty()) x["error"] = c.error;
        Json ov = Json::object();
        for (const auto& [k, v] : c.outcomes) ov[k] = v ? num(*v) : Json(nullptr);
        x["outcomes"] = ov;
        x["midi_sha256"] = c.midiSha256;
        x["evaluations"] = c.evaluations;
        x["proposals"] = c.proposals;
        x["accepted"] = c.accepted;
        x["fitness_start"] = num(c.fitnessStart);
        x["fitness_end"] = num(c.fitnessEnd);
        if (!c.note.empty()) x["note"] = c.note;
        cells.push(x);
    }
    j["cells"] = cells;
    Json cmp = Json::array();
    for (const auto& c : r.comparisons) {
        Json x = Json::object();
        x["comparison"] = c.comparison;
        x["outcome"] = c.outcome;
        x["metric"] = c.metric;
        x["primary"] = c.primary;
        x["run"] = c.run;
        x["note"] = c.note;
        x["pairs"] = c.pairs;
        x["excluded_pairs"] = c.excluded;
        if (c.run) {
            x["mean_difference"] = num(c.meanDifference);
            x["zeros"] = c.test.zeros;
            x["n_nonzero"] = c.test.n;
            x["w_plus"] = num(c.test.wPlus);
            x["w_minus"] = num(c.test.wMinus);
            x["p"] = numP(c.test.pTwoSided);
            x["exact"] = c.test.exact;
            x["rank_biserial"] = num(c.r);
            x["ci95"] = Json(JsonArray{num(c.ci.low), num(c.ci.high)});
        }
        if (c.primary) {
            x["holm_adjusted_p"] = numP(c.holmAdjustedP);
            x["holm_rejected"] = c.holmRejected;
        }
        cmp.push(x);
    }
    j["comparisons"] = cmp;
    Json fam = Json::array();
    for (const auto& h : r.family) {
        Json x = Json::object();
        x["cell"] = h.id;
        x["run"] = h.run;
        x["p"] = numP(h.p);
        x["adjusted_p"] = numP(h.adjustedP);
        x["rejected"] = h.rejected;
        fam.push(x);
    }
    j["holm_family"] = fam;
    Json blocked = Json::array();
    for (const auto& b : blockedArms()) {
        Json x = Json::object();
        x["id"] = b.id;
        x["description"] = b.description;
        x["status"] = b.status;
        x["reason"] = b.reason;
        x["results"] = Json(nullptr);
        blocked.push(x);
    }
    j["blocked_arms"] = blocked;
    Json cost = Json::object();
    cost["usd"] = 0.0;
    cost["tokens"] = 0;
    cost["network_calls"] = 0;
    cost["note"] = "offline arms only; no provider was called";
    j["cost"] = cost;
    Json lim = Json::array();
    for (const auto& l : r.limitations) lim.push(l);
    j["limitations"] = lim;
    return j;
}

Json timingToJson(const BenchReport& r) {
    Json j = Json::object();
    j["schema"] = "midigenesis.comparative-benchmark-timing";
    j["note"] = "Wall-clock milliseconds per cell on the machine that ran the benchmark; indicative only, not deterministic.";
    Json arms = Json::object();
    for (const auto& arm : offlineArms()) {
        std::vector<double> ms;
        int evals = 0;
        for (const auto& c : r.cells) if (c.arm == arm) { ms.push_back(c.millis); evals += c.evaluations; }
        Json x = Json::object();
        x["cells"] = static_cast<std::int64_t>(ms.size());
        double total = 0.0;
        for (double v : ms) total += v;
        x["total_ms"] = std::round(total);
        x["median_ms"] = ms.empty() ? 0.0 : std::round(stats::median(ms) * 10.0) / 10.0;
        x["evaluations"] = evals;
        arms[arm] = x;
    }
    j["arms"] = arms;
    return j;
}

Result<BenchReport> reportFromJson(const Json& j) {
    using R = Result<BenchReport>;
    auto bad = [](const std::string& m) { return R::fail("bench.bad_report", m); };
    if (!j.isObject() || j["schema"].asString() != kReportSchema || j["version"].asInt() != kReportVersion) return bad("not a comparative benchmark report v1");
    BenchReport r;
    const auto& cfg = j["config"];
    r.config.seeds.clear();
    for (const auto& s : cfg["seeds"].asArray()) r.config.seeds.push_back(static_cast<std::uint64_t>(s.asInt()));
    r.config.arms.clear();
    for (const auto& a : cfg["arms"].asArray()) r.config.arms.push_back(a.asString());
    r.config.critiqueBudget = static_cast<int>(cfg["critique_budget"].asInt());
    r.config.maxPrompts = static_cast<int>(cfg["max_prompts"].asInt());
    r.config.resamples = static_cast<int>(cfg["resamples"].asInt());
    r.config.bootstrapSeed = static_cast<std::uint64_t>(cfg["bootstrap_seed"].asInt());
    r.config.alpha = cfg["alpha"].asDouble();
    if (auto st = validateConfig(r.config); !st) return bad(st.error().message);
    r.promptSet = j["prompt_set"]["set"].asString();
    r.promptSha256 = j["prompt_set"]["sha256"].asString();
    r.prompts = static_cast<int>(j["prompt_set"]["prompts"].asInt());
    if (r.promptSet != "tuning" && r.promptSet != "holdout") return bad("unknown prompt set");
    if (!j["cells"].isArray()) return bad("cells missing");
    for (const auto& x : j["cells"].asArray()) {
        Cell c;
        c.arm = x["arm"].asString();
        c.promptId = x["prompt"].asString();
        c.seed = static_cast<std::uint64_t>(x["seed"].asInt());
        c.status = x["status"].asString();
        c.error = x["error"].asString();
        if (c.arm.empty() || c.promptId.empty() || (c.status != "ok" && c.status != "failed")) return bad("cell needs arm, prompt and status");
        for (const auto& [k, v] : x["outcomes"].asObject()) c.outcomes[k] = v.isNull() ? std::nullopt : std::optional<double>(v.asDouble());
        c.midiSha256 = x["midi_sha256"].asString();
        c.evaluations = static_cast<int>(x["evaluations"].asInt());
        c.proposals = static_cast<int>(x["proposals"].asInt());
        c.accepted = static_cast<int>(x["accepted"].asInt());
        c.fitnessStart = x["fitness_start"].asDouble();
        c.fitnessEnd = x["fitness_end"].asDouble();
        c.note = x["note"].asString();
        r.cells.push_back(c);
    }
    computeComparisons(r);
    return r;
}

}  // namespace mg::bench
