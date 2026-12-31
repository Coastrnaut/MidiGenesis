// MG-281 critic-guided evolution: critique schema, conversion to localized MG-277 operators, offline critic from
// MG-272 localization, guided vs random proposal loops and the equal-budget ablation. Pure C++20 (no Qt, no
// network); deterministic per seed.
#include "midigenesis/evolution/critic_guided.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <set>

#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/random.h"

namespace mg::evo {

namespace {
constexpr double kAcceptEps = 1e-12;
constexpr double kTieEps = 1e-9;
constexpr int kMaxStartBar = 100000;
constexpr int kMaxBars = 10000;

bool pitchedRole(TrackRole r) { return r != TrackRole::Drums && r != TrackRole::Percussion; }

Result<Critique> invalid(const std::string& why) { return Result<Critique>::fail("critique.invalid", "critique rejected: " + why); }

bool onlyKeys(const Json& j, const std::set<std::string>& allowed, std::string& bad) {
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (!allowed.count(k)) { bad = k; return false; }
    }
    return true;
}

Result<CritiqueSource> sourceFromName(const std::string& s) {
    if (s == "offline") return CritiqueSource::Offline;
    if (s == "mock") return CritiqueSource::Mock;
    if (s == "model") return CritiqueSource::Model;
    return Result<CritiqueSource>::fail("critique.invalid", "unknown source '" + s + "'");
}

CritiqueArea areaForCategory(analysis::MetricCategory c) {
    switch (c) {
        case analysis::MetricCategory::Harmony: return CritiqueArea::Harmony;
        case analysis::MetricCategory::Melody: return CritiqueArea::Melody;
        case analysis::MetricCategory::Rhythm: return CritiqueArea::Rhythm;
        case analysis::MetricCategory::Expression: return CritiqueArea::Expression;
        case analysis::MetricCategory::Arrangement:
        case analysis::MetricCategory::LongForm: return CritiqueArea::Arrangement;
    }
    return CritiqueArea::Melody;
}

using DrawFn = std::function<bool(RandomStream&, std::string& label, std::string& op, MutationTarget& target)>;

Status checkRun(int budget, const ScoreFn& fitness) {
    if (budget < 1 || budget > kMaxCriticBudget) return Status::fail("critic.bad_config", "budget must be 1.." + std::to_string(kMaxCriticBudget));
    if (!fitness) return Status::fail("critic.bad_config", "a fitness function is required");
    return okStatus();
}

// Shared proposal loop: identical acceptance and accounting for both arms.
SearchRun runLoop(const std::string& arm, const Composition& start, int budget, std::uint64_t seed, const ScoreFn& fitness, const DrawFn& draw,
                  const std::atomic<bool>* cancel) {
    SearchRun run;
    run.arm = arm;
    run.seed = seed;
    run.best = start;
    run.initial = run.final = fitness(start);
    run.stopReason = "budget";
    RandomStream rng(seed);
    for (int p = 0; p < budget; ++p) {
        if (cancel && cancel->load()) { run.stopReason = "cancelled"; break; }
        std::string label, op;
        MutationTarget target;
        ++run.proposals;
        if (!draw(rng, label, op, target)) { ++run.refused; continue; }
        Composition work = run.best;
        auto m = applyMutation(work, op, target, rng);
        if (!m) { ++run.refused; continue; }
        ++run.evaluations;
        const double s = fitness(work);
        if (s > run.final + kAcceptEps) {
            run.final = s;
            run.best = std::move(work);
            ++run.accepted;
            run.acceptedOps.push_back(label + ":" + op);
        }
    }
    run.improvement = run.final - run.initial;
    return run;
}

Json runToJson(const SearchRun& r) {
    Json j = Json::object();
    j["arm"] = r.arm;
    j["initial"] = r.initial;
    j["final"] = r.final;
    j["improvement"] = r.improvement;
    j["proposals"] = r.proposals;
    j["evaluations"] = r.evaluations;
    j["accepted"] = r.accepted;
    j["refused"] = r.refused;
    j["stopReason"] = r.stopReason;
    Json ops = Json::array();
    for (const auto& o : r.acceptedOps) ops.push(o);
    j["acceptedOps"] = ops;
    return j;
}
}  // namespace

std::string critiqueAreaName(CritiqueArea a) {
    switch (a) {
        case CritiqueArea::Melody: return "melody";
        case CritiqueArea::Rhythm: return "rhythm";
        case CritiqueArea::Harmony: return "harmony";
        case CritiqueArea::Arrangement: return "arrangement";
        case CritiqueArea::Expression: return "expression";
    }
    return "melody";
}

Result<CritiqueArea> critiqueAreaFromName(const std::string& s) {
    for (CritiqueArea a : {CritiqueArea::Melody, CritiqueArea::Rhythm, CritiqueArea::Harmony, CritiqueArea::Arrangement, CritiqueArea::Expression})
        if (critiqueAreaName(a) == s) return a;
    return Result<CritiqueArea>::fail("critique.invalid", "unknown area '" + s + "'");
}

MutationFamily familyForArea(CritiqueArea a) {
    switch (a) {
        case CritiqueArea::Melody: return MutationFamily::Motif;
        case CritiqueArea::Rhythm: return MutationFamily::Rhythm;
        case CritiqueArea::Harmony: return MutationFamily::Harmony;
        case CritiqueArea::Arrangement: return MutationFamily::Arrangement;
        case CritiqueArea::Expression: return MutationFamily::Expression;
    }
    return MutationFamily::Motif;
}

std::string critiqueSourceName(CritiqueSource s) {
    switch (s) {
        case CritiqueSource::Offline: return "offline";
        case CritiqueSource::Mock: return "mock";
        case CritiqueSource::Model: return "model";
    }
    return "offline";
}

// ---------------- schema ----------------
Result<Critique> critiqueFromJson(const Json& j) {
    if (!j.isObject()) return invalid("not a JSON object");
    std::string bad;
    if (!onlyKeys(j, {"schema", "version", "source", "provider", "model", "findings"}, bad)) return invalid("unknown key '" + bad + "'");
    if (!j["schema"].isString() || j["schema"].asString() != kCritiqueSchema) return invalid("schema must be '" + std::string(kCritiqueSchema) + "'");
    if (!j["version"].isInt() || j["version"].asInt() != kCritiqueVersion) return invalid("version must be 1");
    if (!j["source"].isString()) return invalid("source must be a string");
    auto src = sourceFromName(j["source"].asString());
    if (!src) return invalid(src.error().message);
    for (const char* k : {"provider", "model"})
        if (j.contains(k) && (!j[k].isString() || j[k].asString().size() > 200)) return invalid(std::string(k) + " must be a string of at most 200 characters");
    if (!j["findings"].isArray()) return invalid("findings must be an array");
    if (j["findings"].size() > kMaxCritiqueFindings) return invalid("more than 64 findings");
    Critique c;
    c.source = src.value();
    c.provider = j["provider"].asString();
    c.model = j["model"].asString();
    std::set<std::string> ids;
    std::size_t index = 0;
    for (const auto& f : j["findings"].asArray()) {
        const std::string at = "finding " + std::to_string(index++);
        if (!f.isObject()) return invalid(at + " is not an object");
        if (!onlyKeys(f, {"id", "area", "track", "startBar", "bars", "severity", "metric", "text"}, bad)) return invalid(at + " has unknown key '" + bad + "'");
        CritiqueFinding x;
        if (!f["id"].isString() || f["id"].asString().empty() || f["id"].asString().size() > kMaxFindingId) return invalid(at + " id must be 1..64 characters");
        x.id = f["id"].asString();
        if (!ids.insert(x.id).second) return invalid(at + " duplicate id '" + x.id + "'");
        if (!f["area"].isString()) return invalid(at + " area must be a string");
        auto area = critiqueAreaFromName(f["area"].asString());
        if (!area) return invalid(at + " " + area.error().message);
        x.area = area.value();
        if (!f["track"].isInt() || f["track"].asInt() < -1 || f["track"].asInt() > 255) return invalid(at + " track must be an integer -1..255");
        x.track = static_cast<int>(f["track"].asInt());
        if (!f["startBar"].isInt() || f["startBar"].asInt() < 0 || f["startBar"].asInt() > kMaxStartBar) return invalid(at + " startBar must be an integer 0..100000");
        x.startBar = static_cast<int>(f["startBar"].asInt());
        if (!f["bars"].isInt() || f["bars"].asInt() < 1 || f["bars"].asInt() > kMaxBars) return invalid(at + " bars must be an integer 1..10000");
        x.bars = static_cast<int>(f["bars"].asInt());
        if (!f["severity"].isNumber()) return invalid(at + " severity must be a number");
        x.severity = f["severity"].asDouble();
        if (!(x.severity >= 0.0 && x.severity <= 1.0)) return invalid(at + " severity must be in [0, 1]");
        if (f.contains("metric")) {
            if (!f["metric"].isString()) return invalid(at + " metric must be a string");
            x.metric = f["metric"].asString();
            if (!x.metric.empty() && !analysis::findMetricSpec(x.metric)) return invalid(at + " metric '" + x.metric + "' is not registered");
        }
        if (!f["text"].isString() || f["text"].asString().size() > kMaxFindingText) return invalid(at + " text must be a string of at most 500 characters");
        x.text = f["text"].asString();
        c.findings.push_back(std::move(x));
    }
    return c;
}

Json critiqueToJson(const Critique& c) {
    Json j = Json::object();
    j["schema"] = kCritiqueSchema;
    j["version"] = kCritiqueVersion;
    j["source"] = critiqueSourceName(c.source);
    j["provider"] = c.provider;
    j["model"] = c.model;
    Json arr = Json::array();
    for (const auto& f : c.findings) {
        Json x = Json::object();
        x["id"] = f.id;
        x["area"] = critiqueAreaName(f.area);
        x["track"] = f.track;
        x["startBar"] = f.startBar;
        x["bars"] = f.bars;
        x["severity"] = f.severity;
        if (!f.metric.empty()) x["metric"] = f.metric;
        x["text"] = f.text;
        arr.push(x);
    }
    j["findings"] = arr;
    return j;
}

Json critiqueJsonSchema() {
    auto prop = [](const char* type) { Json p = Json::object(); p["type"] = type; return p; };
    auto intRange = [&](int lo, int hi) { Json p = prop("integer"); p["minimum"] = lo; p["maximum"] = hi; return p; };
    Json item = Json::object();
    item["type"] = "object";
    item["additionalProperties"] = false;
    Json req = Json::array();
    for (const char* k : {"id", "area", "track", "startBar", "bars", "severity", "text"}) req.push(k);
    item["required"] = req;
    Json ip = Json::object();
    { Json p = prop("string"); p["minLength"] = 1; p["maxLength"] = static_cast<int>(kMaxFindingId); ip["id"] = p; }
    { Json p = prop("string"); Json e = Json::array(); for (const char* a : {"melody", "rhythm", "harmony", "arrangement", "expression"}) e.push(a); p["enum"] = e; ip["area"] = p; }
    { Json p = intRange(-1, 255); p["description"] = "track index, -1 = any unlocked track"; ip["track"] = p; }
    { Json p = intRange(0, kMaxStartBar); p["description"] = "0-based first bar"; ip["startBar"] = p; }
    ip["bars"] = intRange(1, kMaxBars);
    { Json p = prop("number"); p["minimum"] = 0.0; p["maximum"] = 1.0; ip["severity"] = p; }
    { Json p = prop("string"); p["description"] = "optional registered metric id"; ip["metric"] = p; }
    { Json p = prop("string"); p["maxLength"] = static_cast<int>(kMaxFindingText); ip["text"] = p; }
    item["properties"] = ip;

    Json s = Json::object();
    s["$schema"] = "https://json-schema.org/draft/2020-12/schema";
    s["title"] = "MidiGenesis structured critique v1";
    s["type"] = "object";
    s["additionalProperties"] = false;
    Json top = Json::array();
    for (const char* k : {"schema", "version", "source", "findings"}) top.push(k);
    s["required"] = top;
    Json p = Json::object();
    { Json x = prop("string"); x["const"] = kCritiqueSchema; p["schema"] = x; }
    { Json x = prop("integer"); x["const"] = kCritiqueVersion; p["version"] = x; }
    { Json x = prop("string"); Json e = Json::array(); for (const char* a : {"offline", "mock", "model"}) e.push(a); x["enum"] = e; p["source"] = x; }
    { Json x = prop("string"); x["maxLength"] = 200; p["provider"] = x; }
    { Json x = prop("string"); x["maxLength"] = 200; p["model"] = x; }
    { Json x = prop("array"); x["maxItems"] = static_cast<int>(kMaxCritiqueFindings); x["items"] = item; p["findings"] = x; }
    s["properties"] = p;
    return s;
}

// ---------------- conversion ----------------
OperatorPlan critiqueToOperators(const Critique& critique, const Composition& c, int earlyNotes) {
    OperatorPlan plan;
    for (const auto& f : critique.findings) {
        auto reject = [&](const char* reason, std::string detail) { plan.rejections.push_back({f.id, reason, std::move(detail)}); };
        if (!(f.severity > 0.0)) { reject("zero_severity", "severity 0 gives the finding no weight"); continue; }
        if (f.track >= static_cast<int>(c.tracks.size())) { reject("bad_region", "track " + std::to_string(f.track) + " does not exist"); continue; }
        MutationTarget t{f.track, f.startBar, f.bars, earlyNotes};
        if (auto r = resolveMutationRegion(c, t); !r) { reject("bad_region", r.error().message); continue; }
        if (f.track >= 0 && c.tracks[static_cast<std::size_t>(f.track)].locked) { reject("locked", "track '" + c.tracks[static_cast<std::size_t>(f.track)].name + "' is locked"); continue; }
        LocalizedOperator op;
        op.findingId = f.id;
        op.target = t;
        op.weight = f.severity;
        const MutationFamily fam = familyForArea(f.area);
        const bool pitched = f.track < 0 || pitchedRole(c.tracks[static_cast<std::size_t>(f.track)].role);
        for (const auto& info : mutationCatalog())
            if (info.family == fam && (pitched || !info.pitched)) op.ops.push_back(info.id);
        if (op.ops.empty()) { reject("no_operator", "no " + mutationFamilyName(fam) + " operator fits the target track"); continue; }
        plan.operators.push_back(std::move(op));
    }
    return plan;
}

// ---------------- offline critic ----------------
std::vector<std::string> defaultOfflineCriticMetrics() {
    return {"melody.stepwise_ratio", "melody.leap_recovery", "interval.gap_fill", "harmony.dissonance_rate", "harmony.chord_tone_ratio", "rhythm.accent_alignment"};
}

Critique offlineCritique(const Composition& c, const OfflineCriticConfig& cfg) {
    struct Cand { CritiqueFinding f; std::size_t metricOrder; std::size_t sliceOrder; };
    std::vector<Cand> cands;
    const auto metrics = cfg.metrics.empty() ? defaultOfflineCriticMetrics() : cfg.metrics;
    const int pieceBars = std::max(1, c.totalBars());
    for (std::size_t mi = 0; mi < metrics.size(); ++mi) {
        const auto* spec = analysis::findMetricSpec(metrics[mi]);
        if (!spec) continue;
        analysis::LocalizationOptions lo;
        lo.kinds = {analysis::SliceKind::Bar, analysis::SliceKind::Track};
        lo.flagThreshold = cfg.flagThreshold;
        auto loc = analysis::localizeMetric(c, metrics[mi], lo);
        if (!loc) continue;
        for (std::size_t k = 0; k < loc->flagged.size(); ++k) {
            const auto& fl = loc->flagged[k];
            const auto& s = loc->slices[fl.slice];
            CritiqueFinding f;
            f.area = areaForCategory(spec->category);
            f.metric = metrics[mi];
            f.track = s.kind == analysis::SliceKind::Track ? s.track : -1;
            f.startBar = std::clamp(s.startBar, 0, pieceBars - 1);
            f.bars = std::clamp(s.endBar, f.startBar + 1, pieceBars) - f.startBar;
            f.severity = std::clamp(fl.confidence, 0.0, 1.0);
            f.id = metrics[mi] + "@" + analysis::sliceKindName(s.kind) + std::to_string(s.index);
            if (f.id.size() > kMaxFindingId) f.id = f.id.substr(0, kMaxFindingId);
            std::string text = metrics[mi] + " on " + s.label + ": " + fl.suggestion;
            f.text = text.size() > kMaxFindingText ? text.substr(0, kMaxFindingText) : text;
            cands.push_back({std::move(f), mi, k});
        }
    }
    std::stable_sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) {
        if (a.f.severity != b.f.severity) return a.f.severity > b.f.severity;
        if (a.metricOrder != b.metricOrder) return a.metricOrder < b.metricOrder;
        return a.sliceOrder < b.sliceOrder;
    });
    Critique out;
    out.source = CritiqueSource::Offline;
    std::set<std::string> ids;
    for (auto& cd : cands) {
        if (out.findings.size() >= kMaxCritiqueFindings) break;
        if (!ids.insert(cd.f.id).second) continue;
        out.findings.push_back(std::move(cd.f));
    }
    return out;
}

// ---------------- search ----------------
Result<SearchRun> critiqueGuidedSearch(const Composition& start, const OperatorPlan& plan, int budget, std::uint64_t seed, const ScoreFn& fitness,
                                       const std::atomic<bool>* cancel) {
    if (auto st = checkRun(budget, fitness); !st) return st.error();
    std::vector<double> weights;
    for (const auto& o : plan.operators) weights.push_back(o.ops.empty() ? 0.0 : o.weight);
    if (plan.operators.empty() || std::none_of(weights.begin(), weights.end(), [](double w) { return w > 0.0; }))
        return Result<SearchRun>::fail("critic.no_operators", "the critique produced no usable localized operator");
    DrawFn draw = [&](RandomStream& rng, std::string& label, std::string& op, MutationTarget& target) {
        const auto& lo = plan.operators[static_cast<std::size_t>(rng.weighted(weights))];
        label = lo.findingId;
        op = lo.ops[static_cast<std::size_t>(rng.below(lo.ops.size()))];
        target = lo.target;
        return true;
    };
    return runLoop("guided", start, budget, seed, fitness, draw, cancel);
}

Result<SearchRun> randomMutationSearch(const Composition& start, int budget, std::uint64_t seed, const ScoreFn& fitness, const std::atomic<bool>* cancel) {
    if (auto st = checkRun(budget, fitness); !st) return st.error();
    const auto& cat = mutationCatalog();
    DrawFn draw = [&](RandomStream& rng, std::string& label, std::string& op, MutationTarget& target) {
        label = "*";
        op = cat[static_cast<std::size_t>(rng.below(cat.size()))].id;
        target = MutationTarget{};  // the whole song
        return true;
    };
    return runLoop("random", start, budget, seed, fitness, draw, cancel);
}

// ---------------- ablation ----------------
Result<AblationReport> runCriticAblation(const Composition& start, const Critique& critique, const CriticSearchConfig& cfg, const ScoreFn& fitness,
                                         const std::atomic<bool>* cancel) {
    using R = Result<AblationReport>;
    if (auto st = checkRun(cfg.budget, fitness); !st) return st.error();
    if (cfg.seeds.empty() || cfg.seeds.size() > kMaxCriticSeeds) return R::fail("critic.bad_config", "1..64 seeds are required");
    const OperatorPlan plan = critiqueToOperators(critique, start);
    if (plan.operators.empty()) return R::fail("critic.no_operators", "no finding of the critique could be converted (" + std::to_string(plan.rejections.size()) + " rejected)");

    AblationReport rep;
    rep.fitnessLabel = cfg.fitnessLabel;
    rep.critiqueSource = critiqueSourceName(critique.source);
    switch (critique.source) {
        case CritiqueSource::Offline: rep.sourceLabel = "offline metric critic (no model)"; break;
        case CritiqueSource::Mock: rep.sourceLabel = "mock provider '" + critique.provider + "' (protocol test, not a real model)"; break;
        case CritiqueSource::Model: rep.sourceLabel = "model '" + critique.model + "' via provider '" + critique.provider + "'"; break;
    }
    rep.provider = critique.provider;
    rep.model = critique.model;
    rep.budget = cfg.budget;
    rep.operators = static_cast<int>(plan.operators.size());
    rep.rejections = plan.rejections;
    for (std::uint64_t seed : cfg.seeds) {
        auto g = critiqueGuidedSearch(start, plan, cfg.budget, seed, fitness, cancel);
        if (!g) return g.error();
        if (g->stopReason == "cancelled") return R::fail("critic.cancelled", "ablation cancelled");
        auto r = randomMutationSearch(start, cfg.budget, seed, fitness, cancel);
        if (!r) return r.error();
        if (r->stopReason == "cancelled") return R::fail("critic.cancelled", "ablation cancelled");
        AblationRow row;
        row.seed = seed;
        row.guided = std::move(g).take();
        row.random = std::move(r).take();
        if (row.guided.proposals != row.random.proposals) rep.equalBudgets = false;
        const double d = row.guided.improvement - row.random.improvement;
        if (std::abs(d) <= kTieEps) ++rep.ties; else if (d > 0) ++rep.wins; else ++rep.losses;
        rep.meanGuided += row.guided.improvement;
        rep.meanRandom += row.random.improvement;
        rep.rows.push_back(std::move(row));
    }
    rep.meanGuided /= static_cast<double>(rep.rows.size());
    rep.meanRandom /= static_cast<double>(rep.rows.size());
    const bool model = critique.source == CritiqueSource::Model;
    rep.section = model ? "real_provider" : "offline";
    rep.realProviderStatus = model ? "run: " + rep.sourceLabel
                                   : "not run: a real-model critique requires owner consent, provider credentials and a budget (MG-167..181); none was supplied";
    rep.disclaimer = "Fitness '" + cfg.fitnessLabel + "' is a metric or critic score; improvements are not a measure of musical quality. "
                     "No significance test is claimed; the preregistered statistics (MG-145) apply only to owner-run studies.";
    return rep;
}

Json ablationToJson(const AblationReport& r) {
    Json j = Json::object();
    j["schema"] = "midigenesis.critic-ablation";
    j["version"] = 1;
    j["fitness"] = r.fitnessLabel;
    j["budget"] = r.budget;
    j["budgetUnit"] = "proposals";
    j["critiqueSource"] = r.critiqueSource;
    j["sourceLabel"] = r.sourceLabel;
    j["operators"] = r.operators;
    Json rej = Json::array();
    for (const auto& x : r.rejections) { Json o = Json::object(); o["finding"] = x.findingId; o["reason"] = x.reason; o["detail"] = x.detail; rej.push(o); }
    j["rejections"] = rej;
    j["equalBudgets"] = r.equalBudgets;
    j["disclaimer"] = r.disclaimer;

    Json body = Json::object();
    Json rows = Json::array();
    for (const auto& row : r.rows) {
        Json o = Json::object();
        o["seed"] = static_cast<std::uint64_t>(row.seed);
        o["guided"] = runToJson(row.guided);
        o["random"] = runToJson(row.random);
        rows.push(o);
    }
    body["rows"] = rows;
    body["meanImprovementGuided"] = r.meanGuided;
    body["meanImprovementRandom"] = r.meanRandom;
    body["wins"] = r.wins;
    body["ties"] = r.ties;
    body["losses"] = r.losses;
    body["status"] = "run";
    body["sourceLabel"] = r.sourceLabel;

    Json other = Json::object();
    if (r.section == "real_provider") {
        body["status"] = r.realProviderStatus;
        body["provider"] = r.provider;
        body["model"] = r.model;
        other["status"] = "not run: this ablation used a real-model critique; offline and mock results are produced separately";
        j["offline"] = other;
        j["real_provider"] = body;
    } else {
        other["status"] = r.realProviderStatus;
        j["offline"] = body;
        j["real_provider"] = other;
    }
    return j;
}

}  // namespace mg::evo
