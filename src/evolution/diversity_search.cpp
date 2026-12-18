// MG-279 diversity search: novelty archive, quality-diversity grid, deterministic crowding and the
// Composition wrapper (MG-277 mutation catalog for variation, baseline metrics as descriptors).
#include "midigenesis/evolution/diversity_search.h"

#include <set>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/diversity.h"

namespace mg::evo {

double descriptorDistance(const Descriptor& a, const Descriptor& b) {
    if (a.size() != b.size()) return std::numeric_limits<double>::infinity();
    double s = 0.0;
    std::size_t known = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::isnan(a[i]) || std::isnan(b[i])) continue;  // MG-3527 v2: an unknown axis
        s += (a[i] - b[i]) * (a[i] - b[i]);
        ++known;
    }
    if (known == a.size()) return std::sqrt(s);
    return known == 0 ? 0.0 : std::sqrt(s * double(a.size()) / double(known));
}

// ---------------- novelty ----------------
double NoveltyArchive::novelty(const Descriptor& d, const std::vector<Descriptor>& others, std::size_t skip) const {
    std::vector<double> dist;
    dist.reserve(entries_.size() + others.size());
    for (const auto& e : entries_) dist.push_back(descriptorDistance(d, e));
    for (std::size_t i = 0; i < others.size(); ++i) if (i != skip) dist.push_back(descriptorDistance(d, others[i]));
    if (dist.empty()) return std::numeric_limits<double>::infinity();
    std::size_t k = std::min<std::size_t>(dist.size(), static_cast<std::size_t>(std::max(1, cfg_.k)));
    std::partial_sort(dist.begin(), dist.begin() + static_cast<std::ptrdiff_t>(k), dist.end());
    double s = 0.0;
    for (std::size_t i = 0; i < k; ++i) s += dist[i];
    return s / double(k);
}

bool NoveltyArchive::consider(const Descriptor& d, double novelty) {
    if (entries_.size() >= cfg_.capacity || !(novelty >= cfg_.addThreshold)) return false;
    entries_.push_back(d);
    return true;
}

// ---------------- grid ----------------
Result<QdGrid> QdGrid::make(std::vector<double> lo, std::vector<double> hi, std::vector<int> bins, bool unknownBin) {
    using R = Result<QdGrid>;
    if (bins.empty() || lo.size() != bins.size() || hi.size() != bins.size()) return R::fail("diversity.bad_grid", "grid bounds and bins must be non-empty and of equal size");
    std::size_t cells = 1;
    for (std::size_t i = 0; i < bins.size(); ++i) {
        if (!std::isfinite(lo[i]) || !std::isfinite(hi[i]) || !(lo[i] < hi[i])) return R::fail("diversity.bad_grid", "dimension " + std::to_string(i) + " needs finite lo < hi");
        if (bins[i] < 1) return R::fail("diversity.bad_grid", "dimension " + std::to_string(i) + " needs at least one bin");
        cells *= static_cast<std::size_t>(bins[i]) + (unknownBin ? 1u : 0u);
        if (cells > kMaxGridCells) return R::fail("diversity.bad_grid", "grid exceeds " + std::to_string(kMaxGridCells) + " cells");
    }
    QdGrid g;
    g.lo_ = std::move(lo); g.hi_ = std::move(hi); g.bins_ = std::move(bins); g.unknownBin_ = unknownBin; g.cells_ = cells;
    return g;
}

Result<std::size_t> QdGrid::cellOf(const Descriptor& d) const {
    using R = Result<std::size_t>;
    if (d.size() != bins_.size()) return R::fail("diversity.bad_descriptor", "descriptor has " + std::to_string(d.size()) + " values, grid has " + std::to_string(bins_.size()) + " dimensions");
    std::size_t idx = 0;
    for (std::size_t i = 0; i < d.size(); ++i) {
        if (unknownBin_ && std::isnan(d[i])) { idx = idx * radix(i) + static_cast<std::size_t>(bins_[i]); continue; }  // MG-3527 v2
        if (!std::isfinite(d[i])) return R::fail("diversity.bad_descriptor", "non-finite descriptor value");
        double f = (d[i] - lo_[i]) / (hi_[i] - lo_[i]) * bins_[i];
        int b = f <= 0.0 ? 0 : f >= double(bins_[i]) ? bins_[i] - 1 : static_cast<int>(std::floor(f));
        idx = idx * radix(i) + static_cast<std::size_t>(b);
    }
    return idx;
}

std::vector<int> QdGrid::coordsOf(std::size_t cell) const {
    std::vector<int> c(bins_.size(), 0);
    for (std::size_t i = bins_.size(); i-- > 0;) { c[i] = static_cast<int>(cell % radix(i)); cell /= radix(i); }
    return c;
}

Result<bool> QdGrid::insert(const Descriptor& d, double fitness, const std::string& id) {
    auto c = cellOf(d);
    if (!c) return Result<bool>::fail(c.error().code, c.error().message);
    if (!std::isfinite(fitness)) return Result<bool>::fail("diversity.bad_fitness", "fitness must be finite");
    auto it = elites_.find(c.value());
    if (it != elites_.end() && !(fitness > it->second.fitness)) return false;
    elites_[c.value()] = QdElite{c.value(), coordsOf(c.value()), fitness, d, id};
    return true;
}

double QdGrid::qdScore() const {
    double s = 0.0;
    for (const auto& [cell, e] : elites_) s += e.fitness;
    return s;
}

// ---------------- crowding ----------------
CrowdingDecision deterministicCrowding(const Descriptor& p1, const Descriptor& p2, const Descriptor& c1, const Descriptor& c2,
                                       double fp1, double fp2, double fc1, double fc2) {
    CrowdingDecision d;
    bool straight = descriptorDistance(p1, c1) + descriptorDistance(p2, c2) <= descriptorDistance(p1, c2) + descriptorDistance(p2, c1);
    d.childFor[0] = straight ? 0 : 1;
    d.childFor[1] = straight ? 1 : 0;
    double fc[2] = {fc1, fc2};
    d.replace[0] = fc[d.childFor[0]] > fp1;
    d.replace[1] = fc[d.childFor[1]] > fp2;
    return d;
}

// ---------------- driver helpers ----------------
std::string diversityMethodName(DiversityMethod m) {
    switch (m) {
        case DiversityMethod::Novelty: return "novelty";
        case DiversityMethod::QualityDiversity: return "quality_diversity";
        default: return "crowding";
    }
}

Result<DiversityMethod> diversityMethodFromName(const std::string& name) {
    for (auto m : {DiversityMethod::Novelty, DiversityMethod::QualityDiversity, DiversityMethod::Crowding})
        if (diversityMethodName(m) == name) return m;
    return Result<DiversityMethod>::fail("diversity.bad_config", "unknown diversity method '" + name + "'");
}

Status validateDiversityConfig(const DiversityConfig& cfg) {
    if (cfg.evaluations < 1) return Status::fail("diversity.bad_config", "evaluations must be >= 1");
    if (cfg.evaluations > 1000000) return Status::fail("diversity.bad_config", "evaluations must be <= 1000000");
    if (cfg.method != DiversityMethod::QualityDiversity && (cfg.populationSize < 2 || cfg.populationSize > 10000))
        return Status::fail("diversity.bad_config", "population size must be 2..10000");
    if (cfg.novelty.k < 1) return Status::fail("diversity.bad_config", "novelty k must be >= 1");
    if (!(cfg.timeBudgetSeconds >= 0)) return Status::fail("diversity.bad_config", "time budget must be >= 0");
    if (cfg.descriptorRule != "v1" && cfg.descriptorRule != "v2") return Status::fail("diversity.bad_config", "descriptor rule must be v1 or v2");
    bool grid = !cfg.gridBins.empty() || !cfg.gridLow.empty() || !cfg.gridHigh.empty();
    if (cfg.method == DiversityMethod::QualityDiversity && !grid) return Status::fail("diversity.bad_config", "quality diversity needs a grid");
    if (grid) {
        auto g = QdGrid::make(cfg.gridLow, cfg.gridHigh, cfg.gridBins, cfg.descriptorRule == "v2");
        if (!g) return Status::fail(g.error().code, g.error().message);
    }
    return okStatus();
}

namespace detail {
double meanNearest(const std::vector<Descriptor>& ds) {
    if (ds.size() < 2) return 0.0;
    double s = 0.0;
    for (std::size_t i = 0; i < ds.size(); ++i) {
        double best = std::numeric_limits<double>::infinity();
        for (std::size_t j = 0; j < ds.size(); ++j) if (i != j) best = std::min(best, descriptorDistance(ds[i], ds[j]));
        s += best;
    }
    return s / double(ds.size());
}
std::size_t distinctCount(const std::vector<Descriptor>& ds) {
    std::set<Descriptor> seen;
    for (auto d : ds) {  // MG-3527 v2: NaN (unknown) compares as one value; without NaN this is the plain set
        for (auto& v : d) if (std::isnan(v)) v = std::numeric_limits<double>::infinity();
        seen.insert(std::move(d));
    }
    return seen.size();
}
}  // namespace detail

Json DiversityReport::toJson() const {
    Json j = Json::object();
    j["method"] = method;
    j["evaluations"] = evaluations;
    j["rejected"] = rejected;
    j["generations"] = generations;
    j["stop_reason"] = stopReason;
    j["final_set_size"] = static_cast<double>(finalSetSize);
    j["archive_size"] = static_cast<double>(archiveSize);
    j["grid_configured"] = gridConfigured;
    j["grid_cells"] = static_cast<double>(gridCells);
    j["grid_filled"] = static_cast<double>(gridFilled);
    j["grid_coverage"] = gridCoverage;
    j["qd_score"] = qdScore;
    j["best_fitness"] = bestFitness;
    j["best_id"] = bestId;
    j["mean_nearest_distance"] = meanNearestDistance;
    j["distinct_descriptors"] = static_cast<double>(distinctDescriptors);
    j["fingerprint_known"] = fingerprintKnown;
    j["fingerprint_duplicate_rate"] = fingerprintDuplicateRate;
    j["fingerprint_mean_nearest"] = fingerprintMeanNearest;
    j["note"] = "research candidate; descriptor statistics, not a quality judgement";
    if (referenceScreen.isObject()) j["reference_screen"] = referenceScreen;  // MG-1245
    if (!descriptorRule.empty()) {  // MG-3527: v2 only
        j["descriptor_rule"] = descriptorRule;
        j["unknown_axes"] = unknownAxes;
    }
    return j;
}

const char* referencePolicyName(ReferencePolicy p) { return p == ReferencePolicy::Exclude ? "exclude" : "flag"; }

// ---------------- Composition wrapper ----------------
Result<DescriptorFn> baselineMetricDescriptor(const std::vector<std::string>& metricIds, const std::string& rule) {
    using R = Result<DescriptorFn>;
    if (metricIds.empty()) return R::fail("diversity.bad_config", "at least one descriptor metric is required");
    if (rule != "v1" && rule != "v2") return R::fail("diversity.bad_config", "descriptor rule must be v1 or v2, not '" + rule + "'");
    for (const auto& id : metricIds) {
        bool known = false;
        for (const auto& m : analysis::metricCatalog()) if (m.id == id) known = true;
        if (!known) return R::fail("diversity.unknown_metric", "'" + id + "' is not a baseline metric id");
    }
    const bool v2 = rule == "v2";
    DescriptorFn fn = [metricIds, v2](const Composition& c) {
        auto all = analysis::computeMetrics(c);
        Descriptor d;
        for (const auto& id : metricIds) {
            auto m = analysis::findMetric(all, id);
            if (v2) d.push_back(m && !m->unknown && std::isfinite(m->value) ? m->value : std::numeric_limits<double>::quiet_NaN());
            else d.push_back(m && std::isfinite(m->value) ? m->value : 0.5);
        }
        return d;
    };
    return fn;
}

Result<DiversityResult<Composition>> diversitySearchCompositions(const Composition& seed, const DiversityConfig& cfg, const ScoreFn& fitness,
                                                                 const CompositionSearchOptions& opt, const std::atomic<bool>* cancel) {
    using R = Result<DiversityResult<Composition>>;
    if (!fitness) return R::fail("diversity.bad_config", "fitness function required");
    if (!opt.references.empty()) {  // MG-1245: a refused reference set stops the search before any evaluation
        auto probe = analysis::originalityScreenJson(seed, opt.references);
        if (!probe) return R::fail(probe.error().code, probe.error().message);
    }
    auto desc = baselineMetricDescriptor(opt.descriptorMetrics, cfg.descriptorRule);
    if (!desc) return R::fail(desc.error().code, desc.error().message);
    std::vector<std::string> ops = opt.mutationOps;
    if (ops.empty()) for (const auto& o : mutationCatalog()) ops.push_back(o.id);
    for (const auto& id : ops) if (!findMutationOp(id)) return R::fail("mutation.unknown_op", "unknown mutation operator '" + id + "'");
    SearchProblem<Composition> p;
    MutationTarget target = opt.target;
    p.vary = [ops, target](const Composition& c, RandomStream& rng) -> Result<Composition> {
        Composition child = c;
        const std::string& op = ops[static_cast<std::size_t>(rng.below(ops.size()))];
        auto r = applyMutation(child, op, target, rng);
        if (!r) return Result<Composition>::fail(r.error().code, r.error().message);
        return child;
    };
    p.fitness = [fitness](const Composition& c) { return fitness(c); };
    p.descriptor = desc.value();
    auto res = runDiversitySearch(seed, p, cfg, cancel);
    if (!res) return res;
    auto out = std::move(res).take();
    if (cfg.descriptorRule == "v2") {  // MG-3527: record the rule and each final-set member's unknown axes
        out.report.descriptorRule = "v2";
        Json axes = Json::array();
        for (const auto& m : out.finalSet) {
            Json ids = Json::array();
            for (std::size_t i = 0; i < m.descriptor.size() && i < opt.descriptorMetrics.size(); ++i)
                if (std::isnan(m.descriptor[i])) ids.push(opt.descriptorMetrics[i]);
            if (ids.size() == 0) continue;
            Json row = Json::object();
            row["id"] = m.id;
            row["axes"] = std::move(ids);
            axes.push(std::move(row));
        }
        out.report.unknownAxes = std::move(axes);
    }
    if (!opt.references.empty()) {  // MG-1245: screen the final set against the approved references
        Json screen = Json::object();
        screen["policy"] = referencePolicyName(opt.referencePolicy);
        screen["threshold"] = analysis::kScreenDefaultThreshold;
        screen["run_rule_version"] = analysis::kScreenRunVersion;
        Json labels = Json::array();
        for (const auto& r : opt.references) labels.push(r.label);
        screen["references"] = std::move(labels);
        Json items = Json::array(), flagged = Json::array();
        std::vector<SearchIndividual<Composition>> kept;
        for (const auto& m : out.finalSet) {
            auto rep = analysis::originalityScreenJson(m.genome, opt.references);
            if (!rep) return R::fail(rep.error().code, rep.error().message);
            const Json& r = rep.value();
            Json item = Json::object();
            item["id"] = m.id;
            item["outcome"] = r["outcome"];
            item["max_overlap"] = r["max_overlap"];
            bool runHit = false;
            std::set<std::string> matched;
            for (const auto& x : r["matches"].asArray()) {
                if (x["run_hit"].asBool()) runHit = true;
                if (x["hit"].asBool() || x["run_hit"].asBool()) matched.insert(x["source"].asString());
            }
            item["run_hit"] = runHit;
            Json ml = Json::array();
            for (const auto& l : matched) ml.push(l);
            item["matched"] = std::move(ml);
            items.push(std::move(item));
            const bool hit = r["outcome"].asString() == "hit";
            if (hit) flagged.push(m.id);
            if (!(hit && opt.referencePolicy == ReferencePolicy::Exclude)) kept.push_back(m);
        }
        const std::size_t excluded = out.finalSet.size() - kept.size();
        if (excluded > 0) {  // the final-set figures describe the kept candidates
            out.finalSet = std::move(kept);
            out.report.finalSetSize = out.finalSet.size();
            std::vector<Descriptor> ds;
            for (const auto& m : out.finalSet) ds.push_back(m.descriptor);
            out.report.meanNearestDistance = detail::meanNearest(ds);
            out.report.distinctDescriptors = detail::distinctCount(ds);
        }
        screen["items"] = std::move(items);
        screen["flagged"] = std::move(flagged);
        screen["excluded"] = static_cast<std::int64_t>(excluded);
        out.report.referenceScreen = std::move(screen);
    }
    std::vector<analysis::NamedComposition> batch;
    for (const auto& m : out.finalSet) batch.push_back({m.id, m.genome});
    if (auto bd = analysis::analyzeBatchDiversity(batch, {}); bd) {
        out.report.fingerprintKnown = bd.value().duplicateRateKnown && bd.value().nearestKnown;
        out.report.fingerprintDuplicateRate = bd.value().duplicateRate;
        out.report.fingerprintMeanNearest = bd.value().meanNearestDistance;
    }
    return out;
}

}  // namespace mg::evo
