#pragma once
// Stop rules and anytime-quality curve (MG-761, R6-092). Contract:
// specs/761-mg-761-stop-rules-and-anytime-quality-curve/contracts/stop-rules.md.
// A pure stop policy for the MG-758 loop: the rules are checked before every repair iteration in the fixed order
// satisfied, budget_requests, budget_seconds, budget_cost, budget_evaluations, patience, max_iterations, cancelled and
// (MG-1958, only when set) repeat_fail; the
// first rule that holds names the stop. Budgets read the session usage the loop passes in LoopProgress (the session's
// injected clock; no clock read here). Patience uses the lexicographic LoopObjective (more satisfied hard checks, then
// fewer guard violations, then a Chebyshev worst-shortfall score lower by at least the margin; a tie is no
// improvement). The loop's anytime records and final state check are declared in autonomy_loop.h; checkLoopState can
// be repeated after a run. Offline, deterministic, part of mg_core: no Qt, no network.
#include <atomic>
#include <optional>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

struct StopRules {
    int patience = 2;        // >= 1
    double margin = 0.01;    // finite, >= 0
    int maxIterations = kDefaultLoopIterations;  // 1..64
    std::optional<int> evaluationBudget;         // >= 1 when set
    bool sessionBudget = true;                   // the session's request, time and cost limits
    const std::atomic<bool>* cancel = nullptr;   // read between iterations only
    // MG-1958: stop after this many iterations in a row failed on the same located fault (2..64; nullopt: off). Off
    // unless a run sets it; turning it on in a paid lane is a PM or owner run decision.
    std::optional<int> repeatFail;
    // MG-2715 (all off by default; the MG-761 rules are unchanged without them): fixed_point stops when a repair gave a
    // song already evaluated in the run; revisionCap (1..64, <= maxIterations) stops the repair phase after that many
    // rounds; freshSamples (needs evaluationBudget) spends the evaluations left after a fixed_point, revision_cap or
    // patience stop on offline songs at new seeds and keeps the best song of the run.
    bool fixedPoint = false;
    std::optional<int> revisionCap;
    bool freshSamples = false;
};
std::optional<std::string> validateStopRules(const StopRules& r);  // reason, or nullopt

// The rule names in check order.
// MG-2715: fixed_point and revision_cap (opt-in) in their check order, after budget_evaluations and before patience.
inline constexpr const char* kStopRuleNames[] = {"satisfied",          "budget_requests", "budget_seconds", "budget_cost",
                                                 "budget_evaluations", "fixed_point",     "revision_cap",   "patience",
                                                 "max_iterations",     "cancelled",       "repeat_fail"};
// MG-2715: the opt-in rules, checked after budget_evaluations and before patience (fixed_point, then revision_cap).
inline constexpr const char* kFixedPointRule = "fixed_point";
inline constexpr const char* kRevisionCapRule = "revision_cap";

class RuleStopPolicy : public StopPolicy {
public:
    explicit RuleStopPolicy(StopRules rules) : rules_(rules) {}
    std::string name() const override { return "rules"; }
    std::optional<std::string> stop(const LoopProgress& p) override;
    std::optional<std::string> invalid() const override { return validateStopRules(rules_); }
    std::optional<int> repeatFailOption() const override { return rules_.repeatFail; }
    std::optional<int> freshSampleBudget() const override {  // MG-2715
        return rules_.freshSamples ? rules_.evaluationBudget : std::nullopt;
    }
    bool marksPhases() const override { return rules_.fixedPoint || rules_.revisionCap || rules_.freshSamples; }
    std::optional<std::string> freshEnd(const LoopProgress& p) override;  // MG-2715
    int lastImprovement() const { return lastImprovement_; }

private:
    StopRules rules_;
    std::optional<LoopObjective> best_;
    int lastImprovement_ = 0;
};

// Re-reads the draft head of `branch`, re-evaluates it with the run's criteria and compares it with the run's selected
// revision and satisfied count. not_applicable when the run staged nothing. Errors: ws.* reading the head.
Result<StateCheck> checkLoopState(ws::WorkspaceService& song, std::string_view branch, const LoopRun& run);

}  // namespace mg::orch
