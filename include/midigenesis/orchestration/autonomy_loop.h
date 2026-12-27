#pragma once
// Autonomous production loop controller (MG-758, R6-091). Contract:
// specs/758-mg-758-autonomous-production-loop-controller/contracts/autonomy-loop.md.
// A bounded check-driven loop for one started autonomous session (MG-369) on its draft branch: plan (a frozen MGL plan
// text, or the deterministic mock provider's reply after AutonomousMode::admit) -> realise (MGL compile at the run
// seed) -> check (the brief constraint set: R6-007 brief fields, chord fit per track, located constraints; R6-012
// recurrence ceiling as a guard; R6-014 seam values recorded) -> stage iteration 0 -> per iteration: stop policy ->
// locate -> repair (R6-037 located repair; resample arm; or the mock provider's revised plan) -> check -> full re-check
// of every previously satisfied hard check (R6-017 gate for the brief fields) -> recurrence guard -> select -> stage
// on the draft with a stage checkpoint. The check is external and deterministic, never the song's own median
// (C06-R4). The loop never writes main and never promotes; main changes only by the person's promotion. Locator,
// selector and stop policy are replaceable interfaces. Offline (mock provider only, 0 USD), deterministic (no time or
// id in the step record), part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/critique_iteration.h"  // kRecheckBrokenCode
#include "midigenesis/orchestration/revision_arms.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

class DecisionLog;  // MG-762, autonomy_log.h

inline constexpr const char* kAutoLoopSchema = "mg.auto.loop/1";
inline constexpr const char* kAutoMockScriptSchema = "mg.auto.mock_script/1";
inline constexpr int kDefaultLoopIterations = 8;
inline constexpr int kMaxLoopIterations = 64;
inline constexpr const char* kLoopRecurrenceCode = "orch.auto.loop.recurrence";

// Red-team M3 on MG-756 (2026-12-06, reversible lead decision): the seam metrics (MG-756, R6-014; ids `seam.*`) are
// E29 held-out guards ("held-out guards not in the objective", experiments-r6.md E29 secondaries), beside the R6-012
// recurrence ceiling. The loop records them (LoopEvaluation::seams) but never optimises them: no check, objective,
// selection or stop rule reads them, and a located constraint naming one is refused (orch.auto.loop.options).
inline constexpr const char* kObjectiveGuardOverlapCode = "orch.auto.objective_guard_overlap";
bool isHeldOutGuardMetric(std::string_view id);  // a seam metric id (`seam.*`) or its bare name
// The metric ids the loop's objective reads (check id patterns; a trailing `*` matches any suffix).
std::vector<std::string> loopObjectiveMetricIds();
// The E29 held-out guard set: the six seam metric ids (from the seam metric API) and the recurrence ceiling.
std::vector<std::string> e29HeldOutGuardIds();
// The seam.* ids that are in both sets (patterns expanded against the seam metric ids), sorted.
std::vector<std::string> objectiveGuardOverlap(const std::vector<std::string>& objective, const std::vector<std::string>& guards);
// Fails with orch.auto.objective_guard_overlap naming the overlapping ids.
Status checkObjectiveGuardDisjoint(const std::vector<std::string>& objective, const std::vector<std::string>& guards);

enum class LoopArm { LocatedRepair, Resample };
std::string loopArmName(LoopArm a);  // located_repair | resample
std::optional<LoopArm> loopArmFromName(std::string_view n);

// One hard check of a song. Ids: brief.<field> (tempo, metre, key, length, sections), chord_fit.<track>,
// located.<nn> (two-digit index in brief order).
struct LoopCheck {
    std::string id;
    std::string family;  // brief | chord_fit | located
    bool satisfied = false;
    double distance = 0;  // >= 0; 0 when satisfied
    bool repairable = false;
    std::string track;
    int fromBar = 0, toBar = 0;  // the repair window of repairable checks (MGL bars)
    std::string detail;
    Json toJson() const;
};

struct LoopEvaluation {
    std::string revision;  // mgl::revisionOf(plan, score)
    std::vector<LoopCheck> checks;  // sorted by id
    int satisfiedHard = 0, hardTotal = 0;
    double failedDistance = 0;  // sum of the failed checks' distances, rounded to 6 decimals
    bool recurrenceKnown = false;
    double recurrence = 0;
    bool guardFlagged = false;  // recurrence over the declared ceiling
    Json seams;                 // song-level seam values (MG-756), recorded only
    const LoopCheck* check(std::string_view id) const;
    Json toJson() const;
};

struct LocatedFault {
    std::string checkId, track;
    int fromBar = 1, toBar = 1;
    std::string target = "engine";
    // MG-763: the taxonomy code and location of the fault (empty for locators without a taxonomy) and the number of
    // faults located in the evaluation (0 when not counted); written to the locate step only when set.
    std::string code;
    Json where;
    int located = 0;
    Json toJson() const;
};

struct LoopCandidate {
    mgl::Project project;
    LoopEvaluation evaluation;
    std::string source;  // offline | mock
    std::uint64_t seed = 0;
    // MG-4262: what the compiler said about this song, see LoopRun.
    std::vector<std::string> warnings = {};
    std::vector<gen::EngineSwap> engineSwaps = {};
};

struct LoopProgress {
    int iteration = 0;          // the iteration about to run (1-based)
    int evaluations = 0;        // songs evaluated so far (iteration 0 included)
    int providerRequests = 0;
    const LoopEvaluation* best = nullptr;  // the current draft song
    bool providerRepairs = false;          // MG-761: the run still asks the provider for repairs
    std::optional<AutonomyUsage> usage;    // MG-761: the session usage read for this iteration's anytime record
    AutonomyLimits limits;                 // MG-761: the session's limits
    // MG-1958: the most recent iterations in a row that located the same fault (check id, track, bars) and kept no
    // candidate (refused or not better); a kept candidate or another fault restarts the count. Read by repeat_fail.
    int repeatFailures = 0;
    // MG-2715: the previous iteration's repair gave a song whose revision was already evaluated in this run.
    bool repeatedRevision = false;
};

// MG-761 (R6-092): the lexicographic objective of a song for patience: more satisfied hard checks, then fewer guard
// violations, then a lower Chebyshev worst-shortfall score (R6-010 chebyshevScore over per-check values: satisfied 1,
// else 1/(1+distance), equal weights; no check -> 0).
struct LoopObjective {
    int satisfied = 0;
    int guardViolations = 0;
    double chebyshev = 0;
    Json toJson() const;
    bool operator==(const LoopObjective&) const = default;
};
LoopObjective loopObjective(const LoopEvaluation& e);
// candidate improves on best: more satisfied, or equal and fewer guard violations, or both equal and a Chebyshev score
// lower by at least `margin` (and strictly lower); a tie is no improvement.
bool improves(const LoopObjective& candidate, const LoopObjective& best, double margin);

// MG-761: one point of the anytime-quality curve, appended after every iteration (0 included).
struct AnytimeRecord {
    int iteration = 0;
    int evaluations = 0;
    int providerCalls = 0;
    std::int64_t inputTokens = 0, outputTokens = 0;  // as the provider reports them (mock: as scripted)
    std::int64_t costMicros = 0;                     // 0 for offline and mock
    std::string costLabel;                           // offline | mock
    std::int64_t elapsedSeconds = 0;                 // the session clock (AutonomousMode usage)
    int bestSatisfied = 0, hardTotal = 0;
    std::map<std::string, std::pair<int, int>> families;  // brief | chord_fit | located -> satisfied, total
    std::string bestRevision;
    LoopObjective objective;
    // MG-1257: candidates of this iteration refused by the MG-758 re-check (code orch.recheck.broken) for breaking a
    // previously satisfied constraint; one per refused candidate, 0 for iteration 0. JSON regressions_refused.
    int regressionsRefused = 0;
    // MG-2715, written only when the run turned on fixed_point, revision_cap or fresh_samples: "repair" | "fresh", and
    // the seed of a fresh sample (the record's objective is then that sample's own).
    std::string phase;
    std::optional<std::uint64_t> seed;
    Json toJson() const;
};

// MG-761: the completed run checked against state (the draft head re-read and re-checked).
struct StateCheck {
    std::string status;  // ok | mismatch | not_applicable
    std::string selected, stored;
    int recordedSatisfied = 0, recheckedSatisfied = 0;
    Json toJson() const;
};

// The criteria a run checked against (kept for the state check; not serialised).
struct LoopCriteria {
    analysis::AdherenceTargets brief;
    std::vector<LocatedConstraint> located;
    std::optional<double> recurrenceCeiling;
};

class FaultLocator {
public:
    virtual ~FaultLocator() = default;
    virtual std::string name() const = 0;
    virtual std::optional<LocatedFault> locate(const LoopEvaluation& e) = 0;
    // MG-763: the loop calls this with the current song and the run's criteria; the default ignores them.
    virtual std::optional<LocatedFault> locateIn(const LoopEvaluation& e, const mgl::Project& project, const LoopCriteria* criteria) {
        (void)project;
        (void)criteria;
        return locate(e);
    }
};
class CandidateSelector {
public:
    virtual ~CandidateSelector() = default;
    virtual std::string name() const = 0;
    // Index into `pool` to stage, or -1 to keep `current`; `reason` names the decision.
    virtual int select(const LoopCandidate& current, const std::vector<LoopCandidate>& pool, std::string& reason) = 0;
    // MG-764: a reason when the selector's settings are invalid; the loop then refuses with orch.auto.loop.options.
    virtual std::optional<std::string> invalid() const { return std::nullopt; }
    // MG-4124: called once when a run ends with a staged song, with the song the run kept; the default ignores it.
    virtual void finished(const LoopCandidate& kept) { (void)kept; }
};
class StopPolicy {
public:
    virtual ~StopPolicy() = default;
    virtual std::string name() const = 0;
    // A rule name ends the run with that outcome; nullopt lets the iteration run.
    virtual std::optional<std::string> stop(const LoopProgress& p) = 0;
    // MG-761: a reason when the policy's settings are invalid; the loop then refuses with orch.auto.loop.options.
    virtual std::optional<std::string> invalid() const { return std::nullopt; }
    // MG-1958: the repeat-fail option of the policy (nullopt: off), recorded in the run's counts.
    virtual std::optional<int> repeatFailOption() const { return std::nullopt; }
    // MG-2715: the evaluation budget the fresh-samples phase may fill (nullopt: no fresh phase), and whether the anytime
    // records carry their phase.
    virtual std::optional<int> freshSampleBudget() const { return std::nullopt; }
    virtual bool marksPhases() const { return false; }
    // MG-2715: checked before each fresh sample: budget_seconds or cancelled end the fresh phase (nullopt: go on).
    virtual std::optional<std::string> freshEnd(const LoopProgress& p) { (void)p; return std::nullopt; }
};

// a strictly better than b: more satisfied hard checks, then a smaller failed distance.
bool betterLexicographic(const LoopEvaluation& a, const LoopEvaluation& b);

class FirstFailedLocator : public FaultLocator {  // first failed repairable check by id
public:
    std::string name() const override { return "first_failed"; }
    std::optional<LocatedFault> locate(const LoopEvaluation& e) override;
};
class GreedySelector : public CandidateSelector {  // the lexicographically best candidate if better than current
public:
    std::string name() const override { return "greedy"; }
    int select(const LoopCandidate& current, const std::vector<LoopCandidate>& pool, std::string& reason) override;
};
class FixedIterationsStop : public StopPolicy {  // stops before iteration maxIterations + 1
public:
    explicit FixedIterationsStop(int maxIterations = kDefaultLoopIterations) : max_(maxIterations) {}
    std::string name() const override { return "fixed_iterations"; }
    std::optional<std::string> stop(const LoopProgress& p) override;

private:
    int max_;
};

struct LoopOptions {
    std::string planText;                             // frozen MGL plan; empty when the provider plans
    std::optional<analysis::AdherenceTargets> brief;  // empty: the plan's own declarations
    std::vector<LocatedConstraint> located;           // MG-682 kinds
    std::uint64_t seed = 1;
    LoopArm arm = LoopArm::LocatedRepair;
    int maxIterations = kDefaultLoopIterations;  // 1..64
    bool guardPadBass = false;  // MG-1544: make the song with the pad and bass guard; every repair keeps the song's setting
    std::optional<double> recurrenceCeiling;     // 0..1
    std::vector<std::string> excludedTracks;
    ai::ModelProvider* provider = nullptr;  // mock only (isMock()); no other provider is ever called
    bool providerRepairs = false;           // repairs are the provider's revised plans
    FaultLocator* locator = nullptr;        // null: TaxonomyLocator (MG-763; MG-758 used FirstFailedLocator)
    CandidateSelector* selector = nullptr;  // null: GreedySelector
    StopPolicy* stop = nullptr;             // null: FixedIterationsStop(maxIterations)
    // Tests only: may alter a repair candidate (and, with `iteration`, plant a pause) before its checks.
    std::function<void(mgl::Project&, int iteration)> candidateHook;
    // MG-762: when set, every step is appended to the session's decision log (mg.auto.decision/1) as the run goes.
    DecisionLog* log = nullptr;
    // MG-1958: the caller's label of the brief this run is for (studio auto run: the SHA-256 of the brief, plan or
    // mock-script file); recorded in the run's counts and used to sum counts per brief. "" when none.
    std::string briefId;
    // MG-4237: the key rule of the re-check step (default estimate_v1, the MG-758 behaviour; new callers name scale_share_v2).
    KeyRecheckRule keyRecheck = KeyRecheckRule::EstimateV1;
};
std::optional<std::string> validateLoopOptions(const LoopOptions& o);  // reason, or nullopt

// MG-4262: why a song text gives no song: the first error of the reader, the plan rules or the compiler.
struct PlanTextError {
    int line = 0;  // 0 when not known
    std::string code, message;
};
// Turns `text` into notes exactly as iteration 0 of a run does and forgets them. Nothing is written.
std::optional<PlanTextError> checkPlanText(const std::string& text, std::uint64_t seed, bool guardPadBass);

struct LoopStep {
    int index = 0;
    int iteration = 0;
    std::string kind;  // plan | realise | check | stage | locate | repair | recheck | select | stop | fresh (MG-2715)
    std::string revisionIn, revisionOut;
    Json evaluation;  // check steps
    Json fault;       // locate steps
    std::string action;
    std::uint64_t seed = 0;
    std::string reason;
    std::string code;  // refusal code ("" when none)
    // MG-4237, recheck steps only: the warning of a flipped key estimate that was kept, and the key detail
    // (RecheckResult::keyCheck); written as "warning" and "key_check" only when set.
    std::string warning;
    Json keyCheck;
    // MG-4237, never serialised: RecheckResult::hint when the step was refused only for brief.key under estimate_v1.
    std::string hint;
    Json toJson() const;
};

// MG-1958 (contract specs/1958-mg-1958-mgl-plan-and-diagnostics-system-create-part-1-of-2/contracts/loop-counts.md): the
// refused and limit-stop counts of one run, derived from its steps when it finishes. Records only: no claim that a
// stop or a compact plan improves songs.
struct LoopCounts {
    std::string briefId;
    int refused = 0;          // iterations whose repair step or re-check step carries a refusal code (not "not_better")
    int limitStop = 0;        // 1 when the outcome is max_iterations or a budget rule (budget_requests|seconds|cost|evaluations)
    int repeatFailStop = 0;   // 1 when the outcome is repeat_fail
    std::optional<int> repeatFail;  // the run's repeat-fail option (nullopt: off)
    Json toJson() const;      // {brief, refused, limit_stop, repeat_fail_stop, repeat_fail (null when off)}
};
bool isLimitStopOutcome(const std::string& outcome);

struct LoopRun {
    std::string outcome;       // MG-2715: "<repair rule>+<fresh end>" when the fresh-samples phase ran
    std::string freshOutcome;  // MG-2715: budget_evaluations | satisfied | budget_seconds | cancelled; empty when none ran
    int iterations = 0;  // repair iterations run
    int evaluations = 0;
    int providerRequests = 0;
    std::vector<LoopStep> steps;
    std::vector<std::string> staged;  // song revisions staged on the draft, in order
    std::string finalRevision;
    std::string mainBefore, mainAfter;  // main head tokens
    std::string providerLabel;          // offline | mock
    std::string locator, selector, stopPolicy;
    LoopEvaluation final;
    std::vector<AnytimeRecord> anytime;    // MG-761: one per iteration (0 included); none when nothing was realised
    std::optional<StateCheck> stateCheck;  // MG-761: set when the run completes
    LoopCriteria criteria;
    int logRun = 0;  // MG-762: the run number in the session's decision log (0 without a log)
    LoopCounts counts;  // MG-1958: set when the run finishes
    // MG-4262, both about the final song and not in toJson: the compiler's warnings as "code: message", without the ones
    // about engines, and the parts that another engine wrote or that are silent (after a repair: as they are now).
    std::vector<std::string> warnings;
    std::vector<gen::EngineSwap> engineSwaps;
    std::vector<std::string> songWarnings() const;  // both as sentences, empty when there is nothing to say
    std::vector<std::string> sequence() const;  // step kinds in order
    Json toJson() const;                        // schema mg.auto.loop/1, no times or ids
};

// MG-1958: the counts of many runs summed per brief id, sorted by brief id. Pure.
struct BriefLoopCounts {
    std::string briefId;
    int runs = 0, refused = 0, limitStops = 0, repeatFailStops = 0;
    Json toJson() const;  // {brief, runs, refused, limit_stops, repeat_fail_stops}
};
std::vector<BriefLoopCounts> sumLoopCountsByBrief(const std::vector<LoopRun>& runs);

// Errors: orch.auto.loop.brief (located constraint refused), adherence.* from the instrument.
Result<LoopEvaluation> evaluateLoopSong(const mgl::Project& project, const analysis::AdherenceTargets& brief,
                                        const std::vector<LocatedConstraint>& located, std::optional<double> ceiling);

class AutonomyLoop {
public:
    // The services must share one store and outlive the loop.
    AutonomyLoop(ws::WorkspaceService& song, SessionService& sessions, AutonomousMode& autonomy);
    // Errors (nothing written): orch.auto.mode, orch.auto.not_started, orch.auto.limit, orch.session.closed|paused,
    // orch.auto.loop.not_draft, orch.auto.loop.options, orch.auto.loop.brief; ws.* while staging.
    Result<LoopRun> run(const ws::SessionId& session, const LoopOptions& options);
    // MG-762 promotion guard: the loop's only promotion entry point. It never promotes: it always fails with
    // orch.auto.promotion_refused, after appending a `promote` record with that code to `log` (when given, run `run`).
    // Promotion stays the person's AutonomousMode::promote with an explicit rationale (R6-025).
    Status requestPromotion(const ws::SessionId& session, DecisionLog* log, int run, const std::string& rationale);

private:
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    AutonomousMode* autonomy_;
};

// ---------------- authored mock scripts (tests and the studio mock arm) ----------------
struct MockScript {
    std::string id, description;
    std::vector<ai::StructuredResponse> responses;
    bool providerRepairs = false;
    std::string planText;  // optional frozen plan (then responses are repairs only)
    std::optional<analysis::AdherenceTargets> brief;
    std::vector<LocatedConstraint> located;
    AutonomyLimits limits{10, 3600, 0};
    std::uint64_t seed = 1;
    int maxIterations = kDefaultLoopIterations;
    std::optional<double> recurrenceCeiling;
    std::string expectOutcome;
    std::vector<std::string> expectSteps;
    // MG-763 additions (optional): tracks the person excluded from repair, and stop rules for a RuleStopPolicy
    // ({patience, margin, max_iterations, evaluation_budget}; null: the loop's default policy).
    std::vector<std::string> excludedTracks;
    Json stopRules;
    std::unique_ptr<ai::ScriptedModelProvider> provider() const;  // a fresh mock (label "mock")
    LoopOptions options(ai::ModelProvider* provider) const;
};
// Errors: orch.auto.script (schema, field or value).
Result<MockScript> mockScriptFromJson(const Json& j);

}  // namespace mg::orch
