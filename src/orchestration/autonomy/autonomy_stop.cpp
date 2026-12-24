// Stop rules and anytime-quality curve (MG-761, R6-092). See include/midigenesis/orchestration/autonomy_stop.h.
#include "midigenesis/orchestration/autonomy_stop.h"

#include <cmath>
#include <vector>

#include "midigenesis/analysis/ranking.h"

namespace mg::orch {

namespace {
double round6(double v) { return std::round(v * 1e6) / 1e6; }
}  // namespace

LoopObjective loopObjective(const LoopEvaluation& e) {
    LoopObjective o;
    o.satisfied = e.satisfiedHard;
    o.guardViolations = e.guardFlagged ? 1 : 0;
    std::vector<std::optional<double>> values;
    for (const auto& c : e.checks)
        if (!isHeldOutGuardMetric(c.id)) values.emplace_back(c.satisfied ? 1.0 : 1.0 / (1.0 + c.distance));  // never seams (M3)
    const std::vector<double> weights(values.size(), 1.0);
    const auto s = values.empty() ? std::nullopt : analysis::chebyshevScore(values, weights);
    o.chebyshev = s ? round6(*s) : 0.0;
    return o;
}

bool improves(const LoopObjective& candidate, const LoopObjective& best, double margin) {
    if (candidate.satisfied != best.satisfied) return candidate.satisfied > best.satisfied;
    if (candidate.guardViolations != best.guardViolations) return candidate.guardViolations < best.guardViolations;
    return candidate.chebyshev <= best.chebyshev - margin && candidate.chebyshev < best.chebyshev;
}

std::optional<std::string> validateStopRules(const StopRules& r) {
    if (r.patience < 1) return "patience must be at least 1";
    if (!std::isfinite(r.margin) || r.margin < 0.0) return "the margin must be finite and not negative";
    if (r.maxIterations < 1 || r.maxIterations > kMaxLoopIterations) return "iterations must be 1..64";
    if (r.evaluationBudget && *r.evaluationBudget < 1) return "the evaluation budget must be at least 1";
    if (r.repeatFail && (*r.repeatFail < 2 || *r.repeatFail > kMaxLoopIterations)) return "repeat_fail must be 2..64";
    if (r.revisionCap && (*r.revisionCap < 1 || *r.revisionCap > kMaxLoopIterations || *r.revisionCap > r.maxIterations))  // MG-2715
        return "revision_cap must be 1..64 and not above max_iterations";
    if (r.freshSamples && !r.evaluationBudget) return "fresh_samples needs an evaluation budget";
    return std::nullopt;
}

std::optional<std::string> RuleStopPolicy::stop(const LoopProgress& p) {
    // patience state: the best after iteration p.iteration - 1
    if (p.best) {
        const LoopObjective now = loopObjective(*p.best);
        if (!best_) {
            best_ = now;
            lastImprovement_ = p.iteration - 1;
        } else if (improves(now, *best_, rules_.margin)) {
            best_ = now;
            lastImprovement_ = p.iteration - 1;
        }
    }
    if (p.best && p.best->satisfiedHard == p.best->hardTotal) return std::string("satisfied");
    if (rules_.sessionBudget && p.usage) {
        const AutonomyUsage& u = *p.usage;
        if (p.providerRepairs && u.requests + p.providerRequests >= p.limits.maxRequests) return std::string("budget_requests");
        if (u.elapsedSeconds >= p.limits.maxSeconds) return std::string("budget_seconds");
        if (u.countedMicros > p.limits.maxCostMicros) return std::string("budget_cost");
    }
    if (rules_.evaluationBudget && p.evaluations >= *rules_.evaluationBudget) return std::string("budget_evaluations");
    if (rules_.fixedPoint && p.repeatedRevision) return std::string(kFixedPointRule);                         // MG-2715
    if (rules_.revisionCap && p.iteration - 1 >= *rules_.revisionCap) return std::string(kRevisionCapRule);  // MG-2715
    if (best_ && (p.iteration - 1) - lastImprovement_ >= rules_.patience) return std::string("patience");
    if (p.iteration > rules_.maxIterations) return std::string("max_iterations");
    if (rules_.cancel && rules_.cancel->load()) return std::string("cancelled");
    if (rules_.repeatFail && p.repeatFailures >= *rules_.repeatFail) return std::string("repeat_fail");  // MG-1958: last
    return std::nullopt;
}

std::optional<std::string> RuleStopPolicy::freshEnd(const LoopProgress& p) {
    if (rules_.sessionBudget && p.usage && p.usage->elapsedSeconds >= p.limits.maxSeconds) return std::string("budget_seconds");
    if (rules_.cancel && rules_.cancel->load()) return std::string("cancelled");
    return std::nullopt;
}

Result<StateCheck> checkLoopState(ws::WorkspaceService& song, std::string_view branch, const LoopRun& run) {
    StateCheck sc;
    sc.selected = run.finalRevision;
    sc.recordedSatisfied = run.final.satisfiedHard;
    if (run.staged.empty()) {
        sc.status = "not_applicable";
        return sc;
    }
    auto head = song.snapshot(std::string(branch));
    if (!head.ok()) return head.error();
    if (!head.value().envelope.plan) {
        sc.status = "mismatch";
        return sc;
    }
    const mgl::Project stored{*head.value().envelope.plan, head.value().envelope.score};
    sc.stored = mgl::revisionOf(stored);
    auto e = evaluateLoopSong(stored, run.criteria.brief, run.criteria.located, run.criteria.recurrenceCeiling);
    if (!e.ok()) return e.error();
    sc.recheckedSatisfied = e.value().satisfiedHard;
    sc.status = sc.stored == sc.selected && sc.recheckedSatisfied == sc.recordedSatisfied ? "ok" : "mismatch";
    return sc;
}

}  // namespace mg::orch
