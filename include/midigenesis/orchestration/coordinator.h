#pragma once
// Agent coordination (MG-218). Contract: specs/218-mg-218-agent-coordination/contracts/coordinator-api.md.
// A deterministic coordinator runs composer roles over the shared MG-202 composition state in a fixed stage order:
// plan (lead composer, only with a brief), analysis (harmonic analyst, rhythmic analyst, mix/texture reviewer),
// proposal (music theorist, transition specialist), critique (independent critic), revision (revision specialist) and
// review (the reviewer's merge). Every proposal carries its role as author and a footprint (tracks x bars, chord bars,
// plan pointers, or the whole score) computed from a private dry run. The reviewer merges deterministically: invalid
// proposals are rejected, a proposal overlapping an earlier kept one is deferred as a conflict (first wins), the rest
// are staged in the state. The coordinator never approves: the score changes only by user approval. After an approval
// `refresh()` re-stages stale session proposals the approved change did not touch and withdraws the others.
// Budgets bound role steps, provider calls (per role and per session), output tokens, proposals and findings; the run
// log is bounded, redacted and deterministic offline. Cancellation is honoured before every role step. Optional
// bounded parallel analysis runs the analysis roles offline on the same snapshot and joins them in order.
// Part of mg_core (ADR 0003): no Qt, no transport, no filesystem.
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/footprint.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCoordinatorRole = "coordinator";
inline constexpr const char* kReviewerRole = "reviewer";
inline constexpr const char* kHarmonicAnalystRole = "harmonic_analyst";
inline constexpr const char* kRhythmicAnalystRole = "rhythmic_analyst";
inline constexpr const char* kMixTextureReviewerRole = "mix_texture_reviewer";
inline constexpr std::size_t kMaxRunLogEntries = 512;
inline constexpr std::size_t kMaxRunLogMessageBytes = 300;
inline constexpr int kMaxSessionSteps = 32;
inline constexpr int kMaxCoordinatorWorkers = 4;  // MG-466: renamed from kMaxParallelWorkers (clashed with MG-373 parallel_roles.h)

enum class SessionStage { Plan, Analysis, Proposal, Critique, Revision, Review };
std::string sessionStageName(SessionStage s);  // plan | analysis | proposal | critique | revision | review
// Stage of a role the coordinator can run; nullopt for any other id.
std::optional<SessionStage> coordinatorStage(std::string_view roleId);
std::vector<std::string> coordinatorRoles();     // runnable role ids in stage order
std::vector<std::string> defaultSessionRoles();  // the default session (without lead_composer)

struct SessionBudget {
    int maxSteps = 16;                         // 1..32 role steps (the review step is always run and not counted)
    int providerCallsPerRole = 1;              // 0..4
    int providerCallsPerSession = 4;           // 0..32
    std::int64_t outputTokensPerSession = 8192;  // 0..65536
    int proposalsPerRole = 4;                  // 1..8
    int proposalsPerSession = 16;              // 1..32
    int findingsPerSession = 256;              // 1..1024
};

// MG-1313: what the person saved for one role, as a run applies it. It never raises a limit of the run or of the connection.
struct RoleRunLimit {
    bool offline = false;  // the role sends nothing
    std::string reason;    // kRoleOffline...; empty when not offline
    int maxRequests = -1;  // requests of the role in this run; -1 = nothing saved
    int maxOutputTokens = 0;  // of one answer; 0 = the role's own first value
    std::string savedModel = {}, runModel = {};  // only with kRoleOfflineOtherModel
    bool operator==(const RoleRunLimit&) const = default;
};
inline constexpr const char* kRoleOfflineSet = "set_offline";      // saved as offline
inline constexpr const char* kRoleOfflineNoRequests = "no_requests";  // saved with 0 requests
inline constexpr const char* kRoleOfflineOtherAi = "other_ai";     // saved with another AI than the one of the run
inline constexpr const char* kRoleOfflineOtherModel = "other_model";  // the same, and both models have a name
inline constexpr const char* kRoleOfflineHandedOver = "handed_offline";  // its tasks were handed to offline
using RoleRunLimits = std::map<std::string, RoleRunLimit, std::less<>>;  // role id -> limit; a role that isn't here follows the run

struct SessionProposal;
struct Snapshot;
// MG-4103: called on the run's thread after a role without tools has added proposals and before the next role runs, with
// the role, the snapshot the run works on and the proposals of that answer. A returned reason ends the run as failed
// (orch.coord.keep) before any further request; nullopt = kept, the run continues.
using KeepAnswerHook =
    std::function<std::optional<std::string>(const std::string& role, const Snapshot& base, const std::vector<SessionProposal>& answer)>;

struct SessionConfig {
    std::vector<std::string> roles;           // empty = defaultSessionRoles() (lead_composer first with a brief)
    // MG-4649: a clock in milliseconds for the roles' budgets (ProviderBudget::nowMs); empty in the product (the steady clock).
    // A test seam, so a role loop's time budget can be tested without waiting.
    std::function<std::int64_t()> roleClockMs;
    std::optional<CompositionBrief> brief;    // requires lead_composer
    SessionBudget budget;
    int parallelWorkers = 1;                  // 1..4; > 1 runs the analysis stage in parallel, offline
    std::uint64_t seed = 1;
    ai::ModelProvider* provider = nullptr;    // null = offline
    std::string model;
    ai::PrivateMarksSource privateMarks;      // MG-4338: of the song the run works on; without it no request passes the shared chain
    double criticThreshold = 0.15;            // MG-216 flag threshold, (0, 1]
    // MG-611: tool use of provider roles (null = none). A role it allows, with a provider whose capabilities report
    // tool use, consults the provider through a bounded tool loop (up to the policy's turns, within the session call
    // and output token budgets); proposals made with the propose tool join the role's proposals in the review merge.
    std::shared_ptr<const RoleToolPolicy> tools;
    // MG-1593: one run-log note naming the run's tool arm (empty = no note), so tool-use and tools-off runs are labelled
    // apart and never pooled.
    std::string armNote;
    // MG-4044: the open song beside the session (none = none to follow, or null for now). Asked on the run's thread before
    // each role and before the review; the session's score then takes over its locks. Never asks a model.
    std::function<std::shared_ptr<const Composition>()> openSong;
    RoleRunLimits roleLimits;   // MG-1313 (empty = every role follows the run)
    KeepAnswerHook keepAnswer;  // MG-4103 (empty = proposals are kept only by the caller at the end of the run)
    // MG-4749: asked on the run's thread before each role and each new tool turn; it may wait while the run is paused.
    // False: the run ends as cancelled and nothing more starts. Empty = no question.
    std::function<bool()> mayGoOn;
    std::function<bool()> mayStartRole;  // MG-4707: asked before each role in place of mayGoOn (empty = mayGoOn)
    // MG-4749: records each single request and its answer (sendRecorded); empty = the runner of `tools`, if it has one.
    ToolLoopRunner recorder;
    // MG-4765 (ruling 348): a resumed run. When the model gives no answer (ai::noAnswerFromModel), nothing more is sent, the role is not
    // made offline in its place, and the run ends as cancelled. `mustStop` (optional) names another reason, asked after each role.
    bool resumed = false;
    std::function<bool()> mustStop;
    // MG-4765 (ruling 412): how a role was asked in an earlier part of the run. Used when less of the run's limit is left than then, so that its
    // stored answer still fits; the limit stops new requests only.
    std::function<std::optional<StoredRequest>(const std::string& role, int maxTokens, int review)> storedRequest;
    bool looksOnly = false;  // rolesAskedAgain: nothing is sent, so the run's limit stops nothing
};
// Empty when valid, else the reason (error code orch.coord.bad_config).
std::optional<std::string> validateSessionConfig(const SessionConfig& config);
// Roles in run order (stage order, then configuration order; lead_composer prepended for a brief by default;
// reviewer appended when missing). Assumes a valid configuration.
std::vector<std::string> sessionRoleOrder(const SessionConfig& config);

struct SessionFinding {
    std::string id;  // f1, f2, ...
    std::string role, code, severity;  // severity: info | warning | error
    int bar = 1, bars = 1;             // 1-based
    std::vector<std::string> tracks;
    std::string text;
};

// Footprint of a request on `base` from a private dry run; on an invalid request (MGL error, lock violation, no
// effect) the footprint is empty and `failure` (when given) holds the reason.
Footprint footprintOf(const Snapshot& base, const ChangeRequest& request, std::string* failure = nullptr);

enum class MergeDecision { Pending, Kept, Conflict, Invalid, OverBudget };
std::string mergeDecisionName(MergeDecision d);  // pending | kept | conflict | invalid | over_budget
enum class ProposalStatus { NotStaged, Staged, Restaged, Withdrawn, Applied, Rejected };
std::string proposalStatusName(ProposalStatus s);  // not_staged | staged | restaged | withdrawn | applied | rejected

// MG-834 (R6-258, RP-178 F5-08): who made a session proposal's content. Provider only when the content came from the
// provider's answer (the lead composer's plan when its suggestion was used, proposals the model staged through the
// role tool loop's propose tool); every proposal an offline engine computed is the offline engine's, also when the
// provider was consulted for commentary, its budget was spent or its answer fell back; a caller's submission is the
// person's. A scripted mock keeps its mock flag (never presented as a real model).
enum class ProposalAuthorKind { OfflineEngine, Provider, Person };
std::string proposalAuthorKindName(ProposalAuthorKind k);  // offline_engine | provider | person
struct ProposalAuthor {
    ProposalAuthorKind kind = ProposalAuthorKind::OfflineEngine;
    std::string provider;  // provider name (provider kind only)
    std::string model;     // model label reported by the role step ("" = not reported)
    bool mock = false;     // a scripted mock provider (protocol test, not a real model)
    std::string providerProfile;  // MG-4765: the kind of provider of an answer from an earlier part of the run ("" = the session's)
    // MG-4207: the song record row of the exchange this proposal's content came from (provider kind only; nullopt when
    // not known). Not in the JSON record.
    std::optional<std::int64_t> exchange;
    std::string label() const;  // "offline engine" | "person" | "<provider> <model or unreported>"
    Json toJson() const;
    static ProposalAuthor person();
    // Provider when the provenance used the provider (source model or mock and no fallback reason), else offline engine.
    static ProposalAuthor fromProvenance(const Provenance& p);
    bool operator==(const ProposalAuthor&) const = default;
};
inline constexpr const char* kOfflineEngineProfile = "offline";
inline constexpr const char* kOfflineEngineModel = "offline-engine";
// The provider labels recorded with an approval of a proposal by `author`: offline engine -> {offline, offline-engine};
// person -> none; provider -> {sessionProfile, author model or else sessionModel} (sanitized labels, never credentials).
std::optional<ws::ProviderRef> approvalProviderRef(const ProposalAuthor& author, std::string_view sessionProfile, std::string_view sessionModel);

struct SessionProposal {
    std::string id;  // s1, s2, ... in submission order
    std::string role;
    SessionStage stage = SessionStage::Proposal;
    std::size_t order = 0;  // submission order within the session
    ChangeRequest request;
    std::string summary;
    Footprint footprint;
    MergeDecision decision = MergeDecision::Pending;
    std::string reason;
    std::string pendingId;  // MG-202 pending id when staged
    ProposalStatus status = ProposalStatus::NotStaged;
    ProposalAuthor author;  // MG-834
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: of the staged notes, set with pendingId; beside `summary`, not in it
    std::string limitText;  // MG-4735: an offline engine made it because this limit stopped the role's request ("" = no)
};
// Deterministic merge (FR-004): stable order by (stage, order); invalid -> Invalid; overlapping an earlier Kept
// footprint -> Conflict ("conflicts with <id> on <cells>; first wins"); else Kept. Proposals already decided
// (OverBudget) keep their decision. Returns the proposals in merge order with footprints filled in.
std::vector<SessionProposal> mergeProposals(const Snapshot& base, std::vector<SessionProposal> proposals);

struct RunLogEntry {
    std::size_t seq = 0;
    std::string role, stage, event, message;
};
class RunLog {
public:
    // Message cut to kMaxRunLogMessageBytes; path-like or secret-like text replaced with "[redacted]". The last slot
    // is a "truncated" marker once kMaxRunLogEntries is reached.
    void add(std::string role, std::string stage, std::string event, std::string message);
    const std::vector<RunLogEntry>& entries() const { return entries_; }
    std::size_t dropped() const { return dropped_; }
    Json toJson() const;
    static std::string sanitize(const std::string& message);

private:
    std::vector<RunLogEntry> entries_;
    std::size_t dropped_ = 0;
};

// MG-1141: the final provenance of one role step (one per provenance, in run order). A fallback is an offline outcome
// that consulted a provider or carries a fallback reason; its code is the provenance code, else "invalid_answer" (the
// role rejected an accepted answer).
struct RoleOutcome {
    std::string role, stage;
    std::string source;  // model | mock | offline
    int calls = 0;
    bool toolLoop = false;
    int truncatedResponses = 0;
    std::string stopReasonRaw;
    bool fallback = false;
    std::string fallbackReasonCode;
    std::string fallbackReason;
    std::string limitText;       // MG-4735: set when a spending limit stopped the role's request (not in the JSON)
    bool toolsWithheld = false;  // MG-4554: a tool-loop request went without tools (JSON "tools_withheld" only when true)
    std::string step;            // MG-1375: the role whose turn it was, as the person set it; `role` names its review (not in the JSON)
    ai::UnusedAnswer unusedAnswer;  // MG-5293: a fallback only: the words of the answer that the role could not use (not in the JSON)
};
RoleOutcome roleOutcomeOf(const Provenance& p, const std::string& stage);
Json roleOutcomeToJson(const RoleOutcome& o);

enum class SessionStatus { Idle, AwaitingApproval, Completed, BudgetExhausted, Cancelled, Failed };
std::string sessionStatusName(SessionStatus s);  // idle | awaiting_approval | completed | budget_exhausted | cancelled | failed

struct SessionUsage {
    int steps = 0;
    int providerCalls = 0;
    bool tokensReported = false;
    std::int64_t inputTokens = 0, outputTokens = 0;
    std::size_t findings = 0, proposals = 0, findingsDropped = 0, proposalsDropped = 0;
    std::vector<std::string> skippedRoles;  // not run because of the step budget
    std::vector<std::string> startedRoles;  // MG-3517: each role whose turn came, also one that proposed nothing
    std::string stoppedRole;                // MG-3013: the role at which a cancelled run ended before a model's answer came
    std::size_t peakToolsOffered = 0, toolProposals = 0;
    int toolInvocations = 0, replayedTurns = 0;
    Json roleActivity() const;
};

// MG-3013: whether each role of the run order finished, and why not. reason: "" (finished), "step_budget" (skipped by
// the step budget), "not_started" (its turn never came in a cancelled or failed session), "stopped" (the run was cancelled or
// stopped at it before an answer came), "answer_cut_off" (the last answer of a reviewer that its step asked was truncated).
// A role that proposed nothing or fell back offline finished.
struct RoleCompletion {
    std::string role;
    bool finished = true;
    std::string reason;
};
std::vector<RoleCompletion> roleCompletions(const std::vector<std::string>& roleOrder, const SessionUsage& usage,
                                            const std::vector<RoleOutcome>& outcomes, SessionStatus status);
// "All roles finished." or "Not finished: <role> (<reason in words>), ...."; "" for an empty list.
std::string roleCompletionText(const std::vector<RoleCompletion>& roles);
// The reason code in words ("skipped: the step budget ran out", "not started", "stopped before it finished", "answer cut off").
std::string roleCompletionReasonText(const std::string& reason);
// A staged change's role cell: the role id, "person" for a milestone without a role, else "role not recorded".
std::string roleCellText(const std::string& role, bool milestone);

inline constexpr const char* kRoleDispatchSchema = "mg.role.dispatch/1";
// MG-2172: the reasons a built-in role profile never ran in a session, in precedence order.
inline constexpr const char* kRoleNeverRunReasons[] = {"dispatcher", "not_runnable", "not_in_session", "step_budget",
                                                       "cancelled", "awaiting_approval", "failed", "not_started"};
// MG-2172: completeness check of a role_dispatch section: one message per missing role, role named twice, unknown role,
// unknown reason or malformed section (naming the role); empty = every built-in role profile exactly once.
std::vector<std::string> roleDispatchProblems(const Json& roleDispatch);

class Coordinator {
public:
    Coordinator(CompositionState& state, SessionConfig config);
    ~Coordinator();
    Coordinator(const Coordinator&) = delete;
    Coordinator& operator=(const Coordinator&) = delete;

    // Runs the next part of the session; returns the status. With a brief the first call stages only the lead plan
    // and returns AwaitingApproval; later calls return AwaitingApproval while it is pending and otherwise continue.
    SessionStatus run();
    // Re-stages stale session proposals not touched by changes since their base; withdraws the others. Returns the
    // number re-staged. Never approves.
    std::size_t refresh();
    // MG-5022: withdraws every change that still waits, because a change from outside this run was approved.
    void withdrawWaiting(const std::string& reason);
    // Adds a caller proposal (registered proposing role) that joins the next merge at the role's stage. MG-834: its
    // author is the person unless the caller names another.
    std::string submit(const std::string& role, ChangeRequest request, std::string summary = {},
                       std::optional<ProposalAuthor> author = std::nullopt);
    void cancel() { cancelRequested_.store(true); }  // thread-safe
    bool cancelRequested() const { return cancelRequested_.load(); }
    // MG-4765: why the model of a resumed run gave no answer; read it when the run has ended.
    std::optional<ai::ProviderFailure> noAnswer() const;
    const std::string& stoppedAt() const { return stoppedAt_; }  // the role at which it ended for that reason

    SessionStatus status() const { return status_; }
    bool planWaits() const;  // MG-4749: the person has not decided the plan yet, and it can still be applied
    const std::string& error() const { return error_; }
    const std::vector<SessionFinding>& findings() const { return findings_; }
    const std::vector<SessionProposal>& proposals() const { return proposals_; }
    const RunLog& log() const { return log_; }
    const SessionUsage& usage() const { return usage_; }
    const std::vector<RoleOutcome>& roleOutcomes() const { return outcomes_; }  // MG-1141
    const SessionConfig& config() const { return config_; }
    const std::vector<std::string>& roleOrder() const { return order_; }
    std::optional<CriticReport> lastCritique() const { return critique_; }
    // MG-614: proposals staged (or re-staged) for approval per role; every role of the order except the reviewer.
    std::map<std::string, int> stagedByRole() const;
    Json toJson() const;
    // MG-2172: {"schema":"mg.role.dispatch/1","dispatched":[role...],"never_run":[{"role","reason"}...]}: every one of the
    // 20 built-in role profiles once. dispatched = roles whose turn came, in run order (the reviewer when the review step
    // ran); never_run in profile order with the first reason that applies: dispatcher (the coordinator profile itself),
    // not_runnable, not_in_session, then the session state at the role's turn: step_budget, cancelled,
    // awaiting_approval, failed, not_started. Written as "role_dispatch" by toJson().
    Json roleDispatchJson() const;

private:
    struct StepOutput;
    std::string stoppedAt_;
    std::optional<ai::ProviderFailure> stopReason_;
    bool cancelled(const std::string& role, SessionStage stage);
    RoleContext contextFor(const std::string& role, bool allowProvider);
    // Fair share of the session's remaining provider calls for the role at next_: the remaining calls divided by the
    // roles from next_ on that may still use the provider (rounded up), so the first roles cannot spend the whole budget.
    void logProviderSpent(const std::string& role, SessionStage stage);  // once per session
    int fairCallShare() const;
    const RoleRunLimit* roleLimit(std::string_view role) const;  // MG-1313: null = nothing saved
    // MG-1313: what a resumed run holds of an offline role's review; null = no answer.
    std::optional<StoredRequest> answeredBefore(const std::string& role, int review) const;
    void recordSingles(const std::string& role, RoleContext& ctx) const;
    void attachTools(const std::string& role, SessionStage stage, const SnapshotPtr& snap, RoleContext& ctx);  // MG-611
    void account(const std::string& role, SessionStage stage, const std::vector<Provenance>& provs);
    void collect(const std::string& role, SessionStage stage, StepOutput&& out);
    std::string queue(const std::string& role, SessionStage stage, ChangeRequest req, std::string summary, ProposalAuthor author);
    StepOutput runRole(const std::string& role, const SnapshotPtr& snap, const RoleContext& ctx) const;
    RoleContext secondReview(const std::string& role, const RoleContext& ctx, const Provenance& first) const;
    void sayWhyOffline(const RoleContext& ctx, const RoleContext& second, const Provenance& first, Provenance& p) const;
    // MG-4044: takes over the locks of the open song and names in the log what is locked when that changed. Proposals that wait
    // for the review move to the new version, where the lock rule judges them. Returns the version to work on.
    SnapshotPtr followLocks(SessionStage stage);
    void review(const SnapshotPtr& snap);
    void stageKept(SessionProposal& p);
    SessionStatus finish(SessionStatus s);
    SessionStatus finishCancelled();  // MG-4399: lists what arrived first
    bool keepAnswer(const std::string& role, SessionStage stage, std::size_t queuedBefore, const Snapshot& base);  // MG-4103

    CompositionState& state_;
    SessionConfig config_;
    std::vector<std::string> order_;
    std::size_t next_ = 0;  // next role index in order_
    bool budgetHit_ = false;
    bool providerSpentLogged_ = false;
    std::shared_ptr<ai::ModelProvider> storedOnly_;  // MG-1313
    std::string planPending_;
    std::atomic<bool> cancelRequested_{false};
    SessionStatus status_ = SessionStatus::Idle;
    std::string error_;
    std::vector<SessionFinding> findings_;
    std::vector<SessionProposal> proposals_;
    std::vector<SessionProposal> queued_;  // collected, awaiting the review step
    std::optional<CriticReport> critique_;
    RunLog log_;
    SessionUsage usage_;
    std::vector<RoleOutcome> outcomes_;  // MG-1141
    std::size_t submitted_ = 0;
    std::string lockedText_;  // MG-4044: what the log said last about locks
};

}  // namespace mg::orch
