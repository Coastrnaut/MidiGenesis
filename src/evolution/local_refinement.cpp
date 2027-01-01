// MG-280 local refinement: hill climbing, bounded beam, simulated annealing and Pareto acceptance over the
// MG-277 mutation catalog, restricted to one region.
#include "midigenesis/evolution/local_refinement.h"

#include "midigenesis/core/portable_math.h"  // MG-3786

#include <algorithm>
#include <chrono>
#include <cmath>
#include <set>

namespace mg::evo {

namespace {

// notes that do not belong to [a, b) on every track and all tracks' identity data, for the preservation audit
struct Outside {
    std::vector<std::vector<Note>> notes;
};
Outside outsideOf(const Composition& c, Tick a, Tick b, int earlyNotes) {
    Outside o;
    const OwnedBars bars = ownedBars(c, a, b, earlyNotes);  // MG-5404
    for (const auto& t : c.tracks) {
        std::vector<Note> v;
        for (const auto& n : t.notes) if (!bars.contains(n)) v.push_back(n);
        o.notes.push_back(std::move(v));
    }
    return o;
}
bool sameOutside(const Outside& x, const Outside& y) { return x.notes == y.notes; }

}  // namespace

std::string refinementMethodName(RefinementMethod m) {
    switch (m) {
        case RefinementMethod::HillClimb: return "hill_climb";
        case RefinementMethod::Beam: return "beam";
        case RefinementMethod::Annealing: return "annealing";
        default: return "pareto";
    }
}

Result<RefinementMethod> refinementMethodFromName(const std::string& name) {
    for (auto m : {RefinementMethod::HillClimb, RefinementMethod::Beam, RefinementMethod::Annealing, RefinementMethod::Pareto})
        if (refinementMethodName(m) == name) return m;
    return Result<RefinementMethod>::fail("refine.bad_config", "unknown refinement method '" + name + "'");
}

bool dominates(const std::vector<double>& a, const std::vector<double>& b) {
    if (a.size() != b.size() || a.empty()) return false;
    bool strict = false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i] < b[i]) return false;
        if (a[i] > b[i]) strict = true;
    }
    return strict;
}

Result<RefinementResult> refine(const Composition& start, const RefinementConfig& cfg, const ScoreFn& score, const ObjectivesFn& objectives,
                                const ConstraintFn& constraint, const std::atomic<bool>* cancel) {
    using R = Result<RefinementResult>;
    const bool pareto = cfg.method == RefinementMethod::Pareto;
    if (cfg.iterations < 1 || cfg.iterations > 1000000) return R::fail("refine.bad_config", "iterations must be 1..1000000");
    if (cfg.method == RefinementMethod::Beam && (cfg.beamWidth < 1 || cfg.beamWidth > 256 || cfg.beamExpansions < 1 || cfg.beamExpansions > 256))
        return R::fail("refine.bad_config", "beam width and expansions must be 1..256");
    if (cfg.method == RefinementMethod::Annealing && (!(cfg.initialTemperature >= 0) || !(cfg.cooling > 0 && cfg.cooling <= 1)))
        return R::fail("refine.bad_config", "annealing needs T0 >= 0 and 0 < cooling <= 1");
    if (!(cfg.timeBudgetSeconds >= 0)) return R::fail("refine.bad_config", "time budget must be >= 0");
    if (pareto && !objectives) return R::fail("refine.bad_config", "Pareto acceptance needs an objectives function");
    if (!pareto && !score) return R::fail("refine.bad_config", "a score function is required");
    std::vector<std::string> ops = cfg.ops;
    if (ops.empty()) for (const auto& o : mutationCatalog()) ops.push_back(o.id);
    for (const auto& id : ops) if (!findMutationOp(id)) return R::fail("mutation.unknown_op", "unknown mutation operator '" + id + "'");
    auto region = resolveMutationRegion(start, cfg.region);
    if (!region) return R::fail(region.error().code, region.error().message);
    if (cfg.region.track < -1 || cfg.region.track >= static_cast<int>(start.tracks.size())) return R::fail("mutation.bad_target", "region track out of range");
    if (constraint && !constraint(start)) return R::fail("refine.constraint_violated", "the start state violates the constraint");

    const auto t0 = std::chrono::steady_clock::now();
    const Tick a = region.value().first, b = region.value().second;
    const Outside outsideStart = outsideOf(start, a, b, cfg.region.earlyNotes);
    RandomStream rng(cfg.seed);
    RefinementResult res;
    res.method = refinementMethodName(cfg.method);
    res.stopReason = "iterations";
    auto stop = [&]() {
        if (res.proposals >= cfg.iterations) { res.stopReason = "iterations"; return true; }
        if (cancel && cancel->load()) { res.stopReason = "cancelled"; return true; }
        if (cfg.timeBudgetSeconds > 0 && std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() > cfg.timeBudgetSeconds) {
            res.stopReason = "budget";
            return true;
        }
        return false;
    };
    struct Proposal { bool ok = false; Composition c; RefinementStep step; };
    // one proposal from `from`: operator, constraint, audit
    auto propose = [&](const Composition& from) -> Result<Proposal> {
        Proposal p;
        p.step.proposal = res.proposals++;
        p.step.op = ops[static_cast<std::size_t>(rng.below(ops.size()))];
        p.c = from;
        auto m = applyMutation(p.c, p.step.op, cfg.region, rng);
        if (!m) { ++res.rejectedByOperator; p.step.note = m.error().code; return p; }
        p.step.applied = true;
        p.step.note = m.value().description;
        if (!sameOutside(outsideOf(p.c, a, b, cfg.region.earlyNotes), outsideStart)) return Result<Proposal>::fail("refine.invalid_result", "internal: material outside the region changed");
        if (constraint && !constraint(p.c)) { ++res.rejectedByConstraint; p.step.note = "constraint rejected: " + p.step.note; return p; }
        p.ok = true;
        return p;
    };
    auto logStep = [&](RefinementStep s) { if (res.log.size() < static_cast<std::size_t>(cfg.iterations)) res.log.push_back(std::move(s)); };

    if (cfg.method == RefinementMethod::Beam) {
        struct State { Composition c; double s; std::string key; };
        std::vector<State> beam{{start, score(start), toJson(start).dump()}};
        res.initialScore = res.bestScore = beam[0].s;
        res.maxBeamSize = 1;
        while (!stop()) {
            std::vector<State> pool = beam;
            std::set<std::string> keys;
            for (const auto& s : beam) keys.insert(s.key);
            for (std::size_t i = 0; i < beam.size() && !stop(); ++i)
                for (int e = 0; e < cfg.beamExpansions && !stop(); ++e) {
                    auto pr = propose(beam[i].c);
                    if (!pr) return R::fail(pr.error().code, pr.error().message);
                    auto& p = pr.value();
                    if (p.ok) {
                        p.step.score = score(p.c);
                        std::string key = toJson(p.c).dump();
                        if (keys.insert(key).second) { pool.push_back({p.c, p.step.score, key}); p.step.accepted = true; ++res.accepted; }
                        else p.step.note = "duplicate state: " + p.step.note;
                    }
                    logStep(p.step);
                    double bestNow = res.bestScore;
                    for (const auto& s : pool) bestNow = std::max(bestNow, s.s);
                    res.bestTrajectory.push_back(bestNow);
                }
            std::stable_sort(pool.begin(), pool.end(), [](const State& x, const State& y) { return x.s > y.s; });
            if (pool.size() > static_cast<std::size_t>(cfg.beamWidth)) pool.resize(static_cast<std::size_t>(cfg.beamWidth));
            beam = std::move(pool);
            res.maxBeamSize = std::max(res.maxBeamSize, beam.size());
            res.bestScore = beam[0].s;
        }
        res.best = beam[0].c;
        res.bestScore = beam[0].s;
        return res;
    }

    if (pareto) {
        std::vector<Composition> front{start};
        std::vector<std::vector<double>> fobj{objectives(start)};
        res.initialObjectives = fobj[0];
        Composition cur = start;
        while (!stop()) {
            auto pr = propose(cur);
            if (!pr) return R::fail(pr.error().code, pr.error().message);
            auto& p = pr.value();
            if (p.ok) {
                p.step.objectives = objectives(p.c);
                bool dominated = false, duplicate = false;
                for (const auto& o : fobj) { if (dominates(o, p.step.objectives)) dominated = true; if (o == p.step.objectives) duplicate = true; }
                if (!dominated && !duplicate) {
                    std::vector<Composition> nf;
                    std::vector<std::vector<double>> no;
                    for (std::size_t i = 0; i < front.size(); ++i)
                        if (!dominates(p.step.objectives, fobj[i])) { nf.push_back(front[i]); no.push_back(fobj[i]); }
                    nf.push_back(p.c);
                    no.push_back(p.step.objectives);
                    if (nf.size() > kMaxParetoArchive) { nf.erase(nf.begin()); no.erase(no.begin()); }
                    front = std::move(nf);
                    fobj = std::move(no);
                    cur = p.c;
                    p.step.accepted = true;
                    ++res.accepted;
                } else {
                    p.step.note = (dominated ? "dominated: " : "duplicate objectives: ") + p.step.note;
                }
            }
            logStep(p.step);
            double b0 = fobj[0].empty() ? 0.0 : fobj[0][0];
            for (const auto& o : fobj) if (!o.empty()) b0 = std::max(b0, o[0]);
            res.bestTrajectory.push_back(b0);
        }
        std::size_t bi = 0;
        for (std::size_t i = 1; i < fobj.size(); ++i) if (!fobj[i].empty() && fobj[i][0] > fobj[bi][0]) bi = i;
        res.best = front[bi];
        res.bestObjectives = fobj[bi];
        res.front = std::move(front);
        res.frontObjectives = std::move(fobj);
        return res;
    }

    // hill climbing and annealing
    Composition cur = start;
    double s = score(start);
    res.initialScore = res.bestScore = s;
    res.best = start;
    const bool anneal = cfg.method == RefinementMethod::Annealing;
    int k = 0;
    while (!stop()) {
        auto pr = propose(cur);
        if (!pr) return R::fail(pr.error().code, pr.error().message);
        auto& p = pr.value();
        if (p.ok) {
            p.step.score = score(p.c);
            double delta = p.step.score - s;
            bool acc = delta > 1e-12;
            if (!acc && anneal) {
                double temp = cfg.initialTemperature * pmath::pow(cfg.cooling, k);
                if (temp > 0) acc = rng.uniform() < pmath::exp(delta / temp);
            }
            if (acc) {
                cur = p.c;
                s = p.step.score;
                p.step.accepted = true;
                ++res.accepted;
                if (s > res.bestScore + 1e-12) { res.bestScore = s; res.best = cur; }
            }
        }
        ++k;
        logStep(p.step);
        res.bestTrajectory.push_back(res.bestScore);
    }
    return res;
}

}  // namespace mg::evo
