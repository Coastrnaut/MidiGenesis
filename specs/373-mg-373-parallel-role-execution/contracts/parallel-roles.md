# Contract: parallel role execution (`midigenesis/orchestration/parallel_roles.h`, namespace `mg::orch`)

```cpp
inline constexpr int kDefaultParallelWorkers = 4, kMaxParallelWorkers = 16;
struct SharedBudgetLimits { std::int64_t maxCalls = 0, maxTokens = 0, maxWallMs = 0; };  // 0 = unlimited
struct SharedBudgetUsage { std::int64_t calls = 0, tokens = 0, reservedTokens = 0, refused = 0; std::int64_t elapsedMs = 0; };
class SharedBudget {
public:
    using Clock = std::function<std::int64_t()>;  // milliseconds; default steady clock
    explicit SharedBudget(SharedBudgetLimits limits, Clock clock = {});
    struct Ticket { std::uint64_t id = 0; std::int64_t tokens = 0; };
    // Errors: orch.parallel.budget_calls, orch.parallel.budget_tokens, orch.parallel.budget_time, orch.parallel.cancelled.
    Result<Ticket> reserve(std::int64_t worstCaseTokens);
    void settle(const Ticket& t, std::optional<std::int64_t> actualTokens);  // nullopt: the reservation stays charged
    void cancel();
    bool cancelled() const;
    SharedBudgetUsage usage() const;
    const SharedBudgetLimits& limits() const;
};
// One per worker. send(): reserve(inputEstimate + req.maxTokens) -> inner.send -> settle(reported input+output).
// Refusal: failedResponse(LimitExceeded, "budget.shared_exhausted"), inner not called.
class SharedBudgetProvider : public mg::ai::ModelProvider { ... };

enum class JobKind { Analysis, Generation };
enum class JobOutcome { Merged, Conflict, Analysis, Quarantined, Failed, BudgetExhausted, Cancelled };
std::string_view jobOutcomeName(JobOutcome);  // merged | conflict | analysis | quarantined | failed | budget_exhausted | cancelled
struct RoleJob {
    std::string key;           // plan key (MG-358)
    ws::TaskId task;           // durable task row of the candidate
    std::string role;
    JobKind kind = JobKind::Generation;
    IngestScope scope;
    std::function<Result<Json>(const ws::Snapshot& base, SharedBudget& budget)> work;
};
struct JobReport {
    std::string key, role;
    JobOutcome outcome = JobOutcome::Failed;
    std::string resultHash;                 // accepted generation results
    std::vector<std::string> overlapCells;  // conflict: Footprint::describe() cells shared with `conflictWith`
    std::string conflictWith;               // earlier merged key
    std::optional<std::string> candidateRecordHash;  // stored candidate (merged or conflict)
    std::size_t findings = 0;
    std::string errorCode;                  // failed / quarantined / budget / cancelled
};
struct BatchReport {
    std::vector<JobReport> jobs;  // plan order (= batch order)
    std::string baseToken;
    std::optional<std::string> mergedBranch, mergedRevision, mergedHash;
    bool baseMoved = false;
    SharedBudgetUsage budget;
    std::string digest() const;   // deterministic content only
};
struct ParallelOptions { int workers = kDefaultParallelWorkers; };
// Errors before any work: orch.parallel.workers, orch.parallel.duplicate, orch.parallel.unknown_key,
// orch.parallel.dependent; storage errors of the single writer (ws.*, cand.*) after the workers joined.
Result<BatchReport> runParallelBatch(ws::WorkspaceService& service, ws::IdGenerator& ids, const TaskGraph& plan,
                                     const ws::Snapshot& base, const std::vector<RoleJob>& jobs, SharedBudget& budget,
                                     const ParallelOptions& options = {});
```

Invariants: no store write before all workers joined; writes in batch order; main never written; overlapping results
never merged; total calls <= maxCalls for any worker count.
