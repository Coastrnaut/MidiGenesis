#pragma once
// MG-279 diversity search: three independently implemented research candidates over a behaviour descriptor
// space, each a simple re-implementation of a published idea (no third-party code):
//   - novelty archive and novelty search (after Lehman & Stanley 2011): novelty = mean distance to the k nearest
//     neighbours among archive and current population; selection by novelty alone;
//   - quality-diversity grid (after Mouret & Clune 2015, "MAP-Elites"): a fixed grid over the descriptor space,
//     one elite (best fitness) per cell;
//   - deterministic crowding (after Mahfoud 1995): children compete with the more similar parent.
// They are research candidates: nothing in the default composition or evolution path uses them. Generic over the genome; a Composition wrapper uses the
// MG-277 mutation catalog for variation and baseline metrics (public analysis API) as descriptors.
// Deterministic per seed; bounded by an evaluation budget, optional time budget and cancellation. Pure C++20.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <numeric>
#include <string>
#include <vector>

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/random.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/evolution/mutation_catalog.h"

namespace mg::evo {

using Descriptor = std::vector<double>;

// Euclidean distance; +infinity when the sizes differ. MG-3527 (descriptor rule v2): a NaN value marks an unknown axis;
// such an axis is left out on both sides and the sum over the k known axes is scaled by n / k (0 when no axis is known).
// Without NaN values the result is the plain Euclidean distance, bit for bit.
double descriptorDistance(const Descriptor& a, const Descriptor& b);

// ---------------- novelty archive ----------------
struct NoveltyConfig {
    int k = 5;                    // nearest neighbours (>= 1)
    double addThreshold = 0.15;   // a descriptor joins the archive when its novelty >= threshold
    std::size_t capacity = 2000;  // archive never grows beyond this
};
class NoveltyArchive {
public:
    explicit NoveltyArchive(NoveltyConfig cfg = {}) : cfg_(cfg) {}
    // Mean distance to the k nearest descriptors among the archive and `others` (others[skip] excluded);
    // fewer than k candidates: mean over those available; none: +infinity.
    double novelty(const Descriptor& d, const std::vector<Descriptor>& others = {}, std::size_t skip = static_cast<std::size_t>(-1)) const;
    // Adds d when novelty >= threshold and the archive is below capacity; returns whether it was added.
    bool consider(const Descriptor& d, double novelty);
    const std::vector<Descriptor>& entries() const { return entries_; }
    const NoveltyConfig& config() const { return cfg_; }

private:
    NoveltyConfig cfg_;
    std::vector<Descriptor> entries_;
};

// ---------------- quality-diversity grid ----------------
struct QdElite {
    std::size_t cell = 0;
    std::vector<int> coords;
    double fitness = 0.0;
    Descriptor descriptor;
    std::string id;
};
inline constexpr std::size_t kMaxGridCells = 1000000;
class QdGrid {
public:
    // Errors (diversity.bad_grid): empty or mismatched sizes, lo >= hi, non-finite bounds, bins < 1, > kMaxGridCells cells.
    // MG-3527: unknownBin adds one bin per dimension (index bins) that holds a NaN (unknown) value (descriptor rule v2).
    static Result<QdGrid> make(std::vector<double> lo, std::vector<double> hi, std::vector<int> bins, bool unknownBin = false);
    // Per dimension: bin = floor((x - lo) / (hi - lo) * bins) clamped to [0, bins - 1]; cell = row-major index
    // (dimension 0 most significant). Errors: diversity.bad_descriptor (size mismatch or non-finite value).
    Result<std::size_t> cellOf(const Descriptor& d) const;
    std::vector<int> coordsOf(std::size_t cell) const;
    // true when the cell was empty or the new fitness is strictly greater (ties keep the incumbent).
    Result<bool> insert(const Descriptor& d, double fitness, const std::string& id);
    std::size_t cells() const { return cells_; }
    std::size_t filled() const { return elites_.size(); }
    double coverage() const { return cells_ ? double(elites_.size()) / double(cells_) : 0.0; }
    double qdScore() const;  // sum of elite fitness over filled cells
    const std::map<std::size_t, QdElite>& elites() const { return elites_; }
    std::size_t dims() const { return bins_.size(); }

private:
    std::vector<double> lo_, hi_;
    std::vector<int> bins_;
    bool unknownBin_ = false;
    std::size_t cells_ = 0;
    std::size_t radix(std::size_t i) const { return static_cast<std::size_t>(bins_[i]) + (unknownBin_ ? 1u : 0u); }
    std::map<std::size_t, QdElite> elites_;
};

// ---------------- deterministic crowding ----------------
struct CrowdingDecision {
    int childFor[2] = {0, 1};   // which child (0 / 1) competes with parent 0 / 1
    bool replace[2] = {false, false};
};
// Pairs children with the more similar parents: (p1,c1),(p2,c2) when d(p1,c1) + d(p2,c2) <= d(p1,c2) + d(p2,c1),
// else crossed; a child replaces its parent when its fitness is strictly greater.
CrowdingDecision deterministicCrowding(const Descriptor& p1, const Descriptor& p2, const Descriptor& c1, const Descriptor& c2,
                                       double fp1, double fp2, double fc1, double fc2);

// ---------------- search driver ----------------
enum class DiversityMethod { Novelty, QualityDiversity, Crowding };
std::string diversityMethodName(DiversityMethod m);
Result<DiversityMethod> diversityMethodFromName(const std::string& name);

struct DiversityConfig {
    DiversityMethod method = DiversityMethod::QualityDiversity;
    int evaluations = 200;      // total genome evaluations including the seed (>= 1); rejected variations count too
    int populationSize = 16;    // novelty and crowding (>= 2)
    NoveltyConfig novelty;
    std::vector<double> gridLow, gridHigh;  // required for QualityDiversity; optional otherwise (coverage report)
    std::vector<int> gridBins;
    std::uint64_t seed = 1;
    double timeBudgetSeconds = 0;  // 0 = unlimited (results then depend only on the seed)
    // MG-3527: "v1" (default; unchanged) or "v2". Under v2 an absent or unknown descriptor value is NaN: it is left out
    // of distances, falls in a dedicated unknown grid bin, and the report records descriptor_rule and unknown_axes.
    std::string descriptorRule = "v1";
};

template <class G>
struct SearchProblem {
    std::function<Result<G>(const G&, RandomStream&)> vary;  // variation; an error is a rejected proposal
    std::function<double(const G&)> fitness;
    std::function<Descriptor(const G&)> descriptor;
};

template <class G>
struct SearchIndividual {
    G genome;
    double fitness = 0.0;
    Descriptor descriptor;
    std::string id;        // "s0" seed, "e<n>" n-th evaluation
    std::string parent;    // parent id ("" for the seed)
    double novelty = 0.0;  // novelty search only
};

struct DiversityReport {
    std::string method;
    int evaluations = 0, rejected = 0, generations = 0;
    std::string stopReason;          // "evaluations", "budget", "cancelled"
    std::size_t finalSetSize = 0;
    std::size_t archiveSize = 0;     // novelty
    bool gridConfigured = false;
    std::size_t gridCells = 0, gridFilled = 0;  // cells visited by any evaluated genome
    double gridCoverage = 0.0, qdScore = 0.0;   // over the grid of all evaluated genomes (elite per cell)
    double bestFitness = 0.0;
    std::string bestId;
    double meanNearestDistance = 0.0;  // final set, descriptor space; 0 when < 2 members
    std::size_t distinctDescriptors = 0;  // final set, exact descriptor values
    // Optional composition-level figures (MG-270 public API); known flags false otherwise.
    bool fingerprintKnown = false;
    double fingerprintDuplicateRate = 0.0, fingerprintMeanNearest = 0.0;
    // MG-1245: the screen of the final set against approved references; written as reference_screen only when the
    // search was given references (without references the report is unchanged).
    Json referenceScreen;
    // MG-3527: written only under descriptor rule v2 (absent means v1, so v1 reports are unchanged): the rule, and per
    // final-set member its unknown descriptor axes [{"id", "axes": [metric ids]}].
    std::string descriptorRule;
    Json unknownAxes;
    Json toJson() const;
};

template <class G>
struct DiversityResult {
    std::vector<SearchIndividual<G>> finalSet;  // QD: elites in cell order; novelty: archive members; crowding: final population
    DiversityReport report;
};

Status validateDiversityConfig(const DiversityConfig& cfg);  // diversity.bad_config / diversity.bad_grid

namespace detail {
double meanNearest(const std::vector<Descriptor>& ds);
std::size_t distinctCount(const std::vector<Descriptor>& ds);
}  // namespace detail

template <class G>
Result<DiversityResult<G>> runDiversitySearch(const G& seed, const SearchProblem<G>& p, const DiversityConfig& cfg, const std::atomic<bool>* cancel = nullptr) {
    using R = Result<DiversityResult<G>>;
    if (auto st = validateDiversityConfig(cfg); !st) return R::fail(st.error().code, st.error().message);
    if (!p.vary || !p.fitness || !p.descriptor) return R::fail("diversity.bad_config", "vary, fitness and descriptor functions are required");
    const auto t0 = std::chrono::steady_clock::now();
    RandomStream rng(cfg.seed);
    DiversityResult<G> out;
    DiversityReport& rep = out.report;
    rep.method = diversityMethodName(cfg.method);
    rep.stopReason = "evaluations";
    bool hasGrid = !cfg.gridBins.empty();
    QdGrid grid = hasGrid ? QdGrid::make(cfg.gridLow, cfg.gridHigh, cfg.gridBins, cfg.descriptorRule == "v2").take() : QdGrid{};
    std::map<std::size_t, SearchIndividual<G>> eliteGenomes;
    int evals = 0;
    bool haveBest = false;
    auto evaluate = [&](const G& g, const std::string& parent) {
        SearchIndividual<G> ind;
        ind.genome = g;
        ind.fitness = p.fitness(g);
        ind.descriptor = p.descriptor(g);
        ind.id = evals == 0 ? "s0" : "e" + std::to_string(evals);
        ind.parent = parent;
        ++evals;
        if (!haveBest || ind.fitness > rep.bestFitness) { rep.bestFitness = ind.fitness; rep.bestId = ind.id; haveBest = true; }
        if (hasGrid) {
            auto ins = grid.insert(ind.descriptor, ind.fitness, ind.id);
            if (ins && ins.value()) eliteGenomes[grid.cellOf(ind.descriptor).value()] = ind;
        }
        return ind;
    };
    auto stop = [&]() {
        if (evals >= cfg.evaluations) { rep.stopReason = "evaluations"; return true; }
        if (cancel && cancel->load()) { rep.stopReason = "cancelled"; return true; }
        if (cfg.timeBudgetSeconds > 0 && std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() > cfg.timeBudgetSeconds) {
            rep.stopReason = "budget";
            return true;
        }
        return false;
    };
    // one variation attempt; nullopt-like flag when rejected (still consumes one evaluation slot)
    auto attempt = [&](const SearchIndividual<G>& parent, SearchIndividual<G>& child) {
        auto v = p.vary(parent.genome, rng);
        if (!v) { ++evals; ++rep.rejected; return false; }
        child = evaluate(v.value(), parent.id);
        return true;
    };

    if (cancel && cancel->load()) { rep.stopReason = "cancelled"; rep.evaluations = 0; return out; }
    SearchIndividual<G> s0 = evaluate(seed, "");
    std::vector<SearchIndividual<G>> finalSet;

    if (cfg.method == DiversityMethod::QualityDiversity) {
        while (!stop()) {
            std::vector<std::size_t> cells;
            for (const auto& [cell, e] : eliteGenomes) cells.push_back(cell);
            const auto& parent = eliteGenomes.at(cells[static_cast<std::size_t>(rng.below(cells.size()))]);
            SearchIndividual<G> child;
            attempt(parent, child);
            ++rep.generations;
        }
        for (const auto& [cell, e] : eliteGenomes) finalSet.push_back(e);
    } else {
        // initial population: the seed plus variants of random members
        std::vector<SearchIndividual<G>> pop{s0};
        while (static_cast<int>(pop.size()) < cfg.populationSize && !stop()) {
            SearchIndividual<G> child;
            if (attempt(pop[static_cast<std::size_t>(rng.below(pop.size()))], child)) pop.push_back(child);
        }
        if (cfg.method == DiversityMethod::Novelty) {
            NoveltyArchive archive(cfg.novelty);
            std::vector<SearchIndividual<G>> archived;
            auto noveltyRound = [&](std::vector<SearchIndividual<G>>& members) {
                std::vector<Descriptor> ds;
                for (const auto& m : members) ds.push_back(m.descriptor);
                for (std::size_t i = 0; i < members.size(); ++i) members[i].novelty = archive.novelty(members[i].descriptor, ds, i);
            };
            noveltyRound(pop);
            for (const auto& m : pop) if (archive.consider(m.descriptor, m.novelty)) archived.push_back(m);
            while (!stop()) {
                std::vector<SearchIndividual<G>> children;
                for (int i = 0; i < cfg.populationSize && !stop(); ++i) {
                    SearchIndividual<G> child;
                    if (attempt(pop[static_cast<std::size_t>(rng.below(pop.size()))], child)) children.push_back(child);
                }
                std::vector<SearchIndividual<G>> all = pop;
                all.insert(all.end(), children.begin(), children.end());
                noveltyRound(all);
                for (std::size_t i = pop.size(); i < all.size(); ++i) if (archive.consider(all[i].descriptor, all[i].novelty)) archived.push_back(all[i]);
                std::vector<std::size_t> order(all.size());
                std::iota(order.begin(), order.end(), 0);
                std::stable_sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) { return all[x].novelty > all[y].novelty; });
                pop.clear();
                for (std::size_t i = 0; i < order.size() && static_cast<int>(pop.size()) < cfg.populationSize; ++i) pop.push_back(all[order[i]]);
                ++rep.generations;
            }
            rep.archiveSize = archive.entries().size();
            finalSet = archived.empty() ? pop : archived;
        } else {  // deterministic crowding
            while (!stop() && pop.size() >= 2) {
                std::vector<std::size_t> order(pop.size());
                std::iota(order.begin(), order.end(), 0);
                rng.shuffle(order);
                for (std::size_t k = 0; k + 1 < order.size() && !stop(); k += 2) {
                    auto& p1 = pop[order[k]];
                    auto& p2 = pop[order[k + 1]];
                    SearchIndividual<G> c1, c2;
                    bool ok1 = attempt(p1, c1);
                    if (stop() || !ok1) continue;
                    bool ok2 = attempt(p2, c2);
                    if (!ok2) continue;
                    auto dec = deterministicCrowding(p1.descriptor, p2.descriptor, c1.descriptor, c2.descriptor, p1.fitness, p2.fitness, c1.fitness, c2.fitness);
                    SearchIndividual<G>* cs[2] = {&c1, &c2};
                    SearchIndividual<G> n1 = dec.replace[0] ? *cs[dec.childFor[0]] : p1;
                    SearchIndividual<G> n2 = dec.replace[1] ? *cs[dec.childFor[1]] : p2;
                    p1 = n1;
                    p2 = n2;
                }
                ++rep.generations;
            }
            finalSet = pop;
        }
    }
    rep.evaluations = evals;
    rep.finalSetSize = finalSet.size();
    if (hasGrid) {
        rep.gridConfigured = true;
        rep.gridCells = grid.cells();
        rep.gridFilled = grid.filled();
        rep.gridCoverage = grid.coverage();
        rep.qdScore = grid.qdScore();
    }
    std::vector<Descriptor> ds;
    for (const auto& m : finalSet) ds.push_back(m.descriptor);
    rep.meanNearestDistance = detail::meanNearest(ds);
    rep.distinctDescriptors = detail::distinctCount(ds);
    out.finalSet = std::move(finalSet);
    return out;
}

// ---------------- Composition wrapper ----------------
using DescriptorFn = std::function<Descriptor(const Composition&)>;
// Normalized values of round-1 baseline metrics (public analysis API). Rule "v1" (default): an absent or non-finite
// value becomes 0.5 and an unknown metric gives its stored value. Rule "v2" (MG-3527): absent, unknown or non-finite
// gives NaN (an unknown axis). Error diversity.unknown_metric for ids outside the baseline catalog; diversity.bad_config
// when empty or for another rule name.
Result<DescriptorFn> baselineMetricDescriptor(const std::vector<std::string>& metricIds, const std::string& rule = "v1");

// MG-1245: what the search does with a final-set candidate the reference screen flags.
enum class ReferencePolicy { Flag, Exclude };
const char* referencePolicyName(ReferencePolicy p);  // flag | exclude

struct CompositionSearchOptions {
    std::vector<std::string> mutationOps;  // empty = every MG-277 catalog operator
    MutationTarget target;                 // region / track the variations act on (locks always honoured)
    std::vector<std::string> descriptorMetrics = {"melody.range_usage", "rhythm.diversity"};
    // MG-1245: approved references (MG-669 screen sources, 0..64, provenance original or approved:...). Empty = no
    // screen and an unchanged result. Otherwise every final-set candidate is screened (default threshold and the
    // MG-1243 run rule); a hit is flagged, or removed from the final set under ReferencePolicy::Exclude.
    std::vector<analysis::ScreenSource> references;
    ReferencePolicy referencePolicy = ReferencePolicy::Flag;
};
// Errors: diversity.bad_config, diversity.bad_grid, diversity.unknown_metric, mutation.unknown_op; with references,
// the screen's screen.* codes before any evaluation.
// The report adds MG-270 fingerprint duplicate rate and mean nearest distance of the final set.
Result<DiversityResult<Composition>> diversitySearchCompositions(const Composition& seed, const DiversityConfig& cfg, const ScoreFn& fitness,
                                                                 const CompositionSearchOptions& opt = {}, const std::atomic<bool>* cancel = nullptr);

}  // namespace mg::evo
