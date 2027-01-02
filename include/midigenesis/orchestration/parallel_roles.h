#pragma once
// Parallel role execution (MG-373, owner amendment 2026-12-01). Contract:
// specs/373-mg-373-parallel-role-execution/contracts/parallel-roles.md; rules: data-model.md of the same feature.
// Independent plan tasks (pairwise MG-358 TaskGraph::independent) run concurrently on a bounded pool of std::thread
// workers. Every task reads its own copy of one immutable base snapshot; workers only compute (provider work through
// the caller's job function, MG-362 ingestion). After all workers joined, ONE writer - the calling thread - records the
// results in batch (plan) order, never completion order: analysis results contribute findings only; accepted
// generation results are stored as MG-363 candidates; a result whose footprint overlaps an earlier merged result is
// stored as its own candidate and reported as a conflict with the overlapping cells (never merged, MG-365); the
// disjoint results are combined into one merged draft version on a draft branch (MG-329 saveCandidate), never main.
// All workers draw on one SharedBudget of calls, tokens and wall time; SharedBudgetProvider charges each provider send -
// so each turn of an MG-174 tool loop - as one call with its worst-case tokens reserved before the send. Part of
// mg_core: no Qt, no network (the job functions decide which provider to call).
// MG-1237 (contract specs/1237-.../contracts/parallel-context.md): after the overlap rule, a generation result that
// shares a bar with an earlier merged result is held back as a `context_stale` conflict (own candidate, never merged)
// when either side changes harmonic context (harmony/form role or RoleJob::harmonicContext) and the dependent side
// does not touch only percussion-channel tracks. ParallelOptions::contextCheck = false restores the footprint-only rule.
// MG-3523 (contract specs/3523-mg-3523-unused-role-budget/contracts/role-shares.md): ParallelOptions::roleShares gives
// each job a share of the limited calls and tokens; a job that ends hands its rest to the jobs not yet ended
// (kRoleSharesRule); the total stays a hard cap and BatchReport::roleShares records the shares. Off by default.
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/analysis/line_clashes.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr int kDefaultParallelWorkers = 4;
inline constexpr int kMaxParallelWorkers = 16;
inline constexpr const char* kSharedBudgetExhausted = "budget.shared_exhausted";
// MG-3523 (contract specs/3523-mg-3523-unused-role-budget/contracts/role-shares.md): a request over its job's share.
inline constexpr const char* kRoleShareRefused = "budget.role_share";
inline constexpr const char* kRoleSharesRule =
    "first share = limit / jobs rounded down, the remainder one each to the first jobs in plan order; when a job ends, its "
    "rest (share - used - open) is split evenly among the jobs not yet ended, the remainder one each in plan order; ended "
    "jobs receive nothing; a rest with no job left to receive it is stranded (never used)";

// MG-1370: a full song ends when the AI service declines a request. The declined job fails with the first code; a job
// that then starts or continues no request ends with the second, which counts as cancelled.
inline constexpr const char* kSongRefusedCode = "orch.fullsong.refused";
inline constexpr const char* kSongStoppedCode = "orch.fullsong.stopped";

struct SharedBudgetLimits {
    std::int64_t maxCalls = 0;   // 0 = unlimited (every dimension)
    std::int64_t maxTokens = 0;  // input + output, reserved worst case until settled
    std::int64_t maxWallMs = 0;  // from construction
};
struct SharedBudgetUsage {
    std::int64_t calls = 0;           // reservations granted (each is one provider call)
    std::int64_t tokens = 0;          // settled tokens
    std::int64_t reservedTokens = 0;  // open reservations
    std::int64_t refused = 0;
    std::int64_t peakTokens = 0;      // highest tokens + reservedTokens ever observed
    std::int64_t elapsedMs = 0;
};

// Thread-safe shared budget (one mutex). Nothing here sends anything.
// MG-3523: opt-in per-job shares of the limited dimensions (calls, tokens). With shares on, every reservation is first
// checked against the share of the job named by the calling thread's ShareHolderScope (no holder or an ended holder is
// refused with kRoleShareRefused), then against the total; finishShare moves an ended job's rest by kRoleSharesRule.
class SharedBudget {
public:
    using Clock = std::function<std::int64_t()>;  // milliseconds; default: steady clock
    explicit SharedBudget(SharedBudgetLimits limits = {}, Clock clock = {});
    struct Ticket {
        std::uint64_t id = 0;
        std::int64_t tokens = 0;
        int holder = -1;  // MG-3523: index of the job whose share the reservation charges; -1 without shares
    };
    // MG-3523: names the job whose share this thread's reservations use, until the scope ends (restores the previous).
    class ShareHolderScope {
    public:
        ShareHolderScope(const SharedBudget& budget, std::string key);
        ~ShareHolderScope();
        ShareHolderScope(const ShareHolderScope&) = delete;
        ShareHolderScope& operator=(const ShareHolderScope&) = delete;

    private:
        const SharedBudget* prevBudget_;
        std::string prevKey_;
    };
    // MG-3523: turn shares on for these jobs (plan order). Errors orch.parallel.shares: empty, duplicate key, a
    // reservation was already granted, shares already on.
    Status enableRoleShares(const std::vector<std::string>& keys);
    bool roleSharesOn() const;
    // MG-3523: the job ended (any outcome); its rest moves to the jobs not yet ended. Unknown or ended keys: no effect.
    void finishShare(const std::string& key);
    // MG-3523: the mg.role_shares/1 block (roles: key -> role name for the report); null when shares are off.
    Json roleSharesJson(const std::map<std::string, std::string>& roles = {}) const;
    // MG-1631: the wall-time limit is set and used up (no reservation is made; reserve refuses then too).
    bool timeUp() const;
    // Errors: orch.parallel.cancelled, orch.parallel.budget_time, orch.parallel.budget_calls, orch.parallel.budget_tokens.
    Result<Ticket> reserve(std::int64_t worstCaseTokens);
    // Converts the reservation into usage: reported tokens, or the whole reservation when unknown (nullopt).
    void settle(const Ticket& ticket, std::optional<std::int64_t> actualTokens);
    void cancel();
    bool cancelled() const;
    SharedBudgetUsage usage() const;
    const SharedBudgetLimits& limits() const { return limits_; }

private:
    SharedBudgetLimits limits_;
    Clock clock_;
    std::int64_t start_ = 0;
    mutable std::mutex mutex_;
    SharedBudgetUsage usage_;
    std::uint64_t next_ = 1;
    bool cancelled_ = false;
    // MG-3523
    struct Share {
        std::int64_t first = 0, used = 0, open = 0, in = 0, out = 0, fin = 0, stranded = 0;
    };
    struct Holder {
        std::string key;
        bool ended = false;
        Share calls, tokens;
    };
    bool sharesOn_ = false;
    std::vector<Holder> holders_;     // plan order
    std::vector<std::string> ended_;  // end order
};

// One per worker: every send reserves one call and inputEstimate + req.maxTokens tokens before the inner provider is
// called; a refusal returns a LimitExceeded failure with code budget.shared_exhausted and the inner provider is not
// called. Reported usage (input + cache + output) settles the reservation; otherwise the reservation stays charged.
// MG-4314: a request that the privacy step would refuse (a text that is too long) is refused before the reservation.
class SharedBudgetProvider final : public mg::ai::ModelProvider {
public:
    SharedBudgetProvider(mg::ai::ModelProvider& inner, SharedBudget& budget, std::int64_t inputEstimate = 0);
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    std::optional<mg::ai::ProviderFailure> refusalBeforeSend(const mg::ai::StructuredRequest& req) const override {  // MG-4314
        return inner_.refusalBeforeSend(req);
    }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    int sent() const { return sent_; }

private:
    mg::ai::ModelProvider& inner_;
    SharedBudget& budget_;
    std::int64_t inputEstimate_ = 0;
    int sent_ = 0;
};

enum class JobKind { Analysis, Generation };
enum class JobOutcome { Merged, Conflict, Analysis, Quarantined, Failed, BudgetExhausted, Cancelled };
// merged | conflict | analysis | quarantined | failed | budget_exhausted | cancelled
std::string_view jobOutcomeName(JobOutcome o);

struct RoleJob {
    std::string key;  // plan key (MG-358)
    ws::TaskId task;  // the task the candidate belongs to
    std::string role;
    JobKind kind = JobKind::Generation;
    IngestScope scope;
    std::string providerProfile = "offline";
    std::string model = "native";
    bool mock = false;
    // MG-1237: whether this job's result changes harmonic context; unset = derived from the role
    // (harmony_specialist, form_specialist).
    std::optional<bool> harmonicContext;
    // Runs on a worker thread. Returns an mg.role.result/1 document. Error code budget.shared_exhausted or
    // orch.parallel.budget_* -> budget_exhausted; orch.parallel.cancelled -> cancelled; anything else -> failed.
    std::function<Result<Json>(const ws::Snapshot& base, SharedBudget& budget)> work;
};

struct JobReport {
    std::string key, role;
    JobOutcome outcome = JobOutcome::Failed;
    std::string resultHash;
    std::vector<std::string> overlapCells;  // conflict only
    std::string conflictWith;               // conflict only: the earlier merged key (or "merged-draft")
    std::string conflictKind;               // conflict only: overlap | context_stale | merged_draft (MG-1237)
    std::vector<int> contextBars;           // context_stale only: shared 1-based bars, ascending
    std::optional<std::string> candidateRecordHash;
    std::size_t findings = 0;
    std::string errorCode;
};

// MG-2181 AC-4 (contract specs/2181-mg-2181-song-workspace-system-guard-part-1-of-2/contracts/guards.md): a clash (MG-1471
// line clash: minor second or major seventh between two pitched tracks sounding together) in the merged draft between
// tracks written (note footprint) by two different merged jobs, which the base song did not have. Report only.
struct CrossRoleClash {
    std::string jobA, jobB;          // job keys in plan order of the tracks' writers (partA's writer first)
    analysis::LineFinding finding;   // parts, pitches, interval, bar, beat, section
};

struct BatchReport {
    std::vector<JobReport> jobs;  // batch (plan) order
    // MG-2181: filled when two or more jobs merged and the merged draft was stored; not part of digest().
    std::vector<CrossRoleClash> crossRoleClashes;
    std::string baseToken;
    std::optional<std::string> mergedBranch, mergedRevision, mergedHash;
    bool baseMoved = false;
    SharedBudgetUsage budget;
    // MG-3523: the mg.role_shares/1 block when ParallelOptions::roleShares was on; not part of digest().
    std::optional<Json> roleShares;
    // SHA-256 over the deterministic content (keys, outcomes, result hashes, cells, findings counts, error codes,
    // merged content hash, baseMoved); ids and times are excluded.
    std::string digest() const;
};

struct ParallelOptions {
    int workers = kDefaultParallelWorkers;
    // Store every merged result as its own MG-363 candidate (default). A caller whose durable result is the merged draft
    // itself (MG-375 full-song stages) may turn this off; conflicting results are always stored (never lost), and so is
    // every finished result when no merged draft was stored (MG-5362).
    bool storeJobCandidates = true;
    // MG-1237 harmonic-context rule; false = the MG-373 footprint-only rule.
    bool contextCheck = true;
    // MG-3523: per-job shares of the shared budget (off by default; see SharedBudget). Last, so aggregate
    // initialisers of the fields above are unchanged.
    bool roleShares = false;
    // MG-4768: true only in tests of the merge's conflict rule. No option of a program, window or tool sets it.
    bool allowDeclaredOverlap = false;
};

// MG-1237: the job's explicit declaration, else true for roles harmony_specialist and form_specialist.
bool changesHarmonicContext(const RoleJob& job);

// Errors before any work: orch.parallel.workers, orch.parallel.duplicate, orch.parallel.unknown_key,
// orch.parallel.dependent, orch.parallel.job (no work function), and MG-4768 orch.schedule.scope and orch.schedule.overlap (two writing
// jobs whose declared parts and bars intersect; role_schedule.h). Storage errors of the single writer afterwards.
// MG-5362 (contract specs/5362-mg-5362-keep-merged-results/contracts/kept-parts.md): a batch that ends without a stored merged
// draft first stores every finished result that has no candidate yet. An error then says how many were kept.
Result<BatchReport> runParallelBatch(ws::WorkspaceService& service, ws::IdGenerator& ids, const TaskGraph& plan, const ws::Snapshot& base,
                                     const std::vector<RoleJob>& jobs, SharedBudget& budget, const ParallelOptions& options = {});

// The merge's overlap rule: a whole-song footprint overlaps everything ("*"); otherwise the MG-206 overlapCells (same
// track and bar, same track property, same chord bar, same plan path). `cells` receives the overlapping cells.
bool footprintsOverlap(const Footprint& a, const Footprint& b, std::vector<std::string>* cells);

// The mg.role.result/1 document for a summary, findings and patch (helper for job functions and tests).
Json roleResultDocument(const std::string& summary, const std::vector<Finding>& findings, const NotePatch& patch);

}  // namespace mg::orch
