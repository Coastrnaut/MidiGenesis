# Contract: variant jobs (MG-457)

Header `include/midigenesis/orchestration/variant_jobs.h`, namespace `mg::orch`. mg_core: no Qt, no network.

```cpp
inline constexpr int kMaxVariants = 8;
inline constexpr std::size_t kMaxVariantTracks = 8;
inline constexpr std::uint64_t kMaxVariantSeed = (1ull << 53) - 1;

struct VariantLimits { std::int64_t maxRequests = 0, maxTokens = 0, maxSeconds = 0; };
struct VariantJobSpec {
    ws::TaskId task; int count = 3; std::uint64_t baseSeed = 1; std::vector<std::string> tracks;
    std::string engine = "native"; std::string providerProfile = "offline"; std::string model = "native";
    bool mock = false; std::int64_t tokensPerVariant = 0; VariantLimits limits;
};
Status validateVariantSpec(const VariantJobSpec&);   // orch.variant.count|seed|tracks|engine|limits|profile

enum class VariantOutcome { Stored, Refused, Failed, NotRun };          // stored | refused | failed | not_run
enum class VariantRowState { NotRunYet, Interrupted, Stored, Refused, Failed, NotRun };
enum class VariantJobState { Requested, Interrupted, Complete, Stopped }; // requested | interrupted | complete | stopped

struct VariantResult { int index; std::uint64_t seed; VariantOutcome outcome; std::string candidate; bool created;
                       std::optional<int> sameAs; std::string code; std::int64_t requests; std::optional<std::int64_t> tokens;
                       std::int64_t countedTokens; std::int64_t elapsedMs; };
struct VariantRow { int index; std::uint64_t seed; VariantRowState state; std::optional<VariantResult> result; };
struct VariantUsage { std::int64_t requests, countedTokens, elapsedMs; int unknownTokenVariants; };
struct VariantJobView { ws::EventId id; VariantJobSpec spec; std::string actor; ws::UtcTime at; std::vector<VariantRow> rows;
                        VariantUsage usage; VariantJobState state; std::string stopCode; bool providerBacked() const; };
std::string variantLimitsText(const VariantJobView&);  // every limit and its use; "unknown" for unknown tokens
std::string variantLimitsText(const VariantJobSpec&);  // before a job exists

struct VariantWork { ws::EventId job; int index; std::uint64_t seed; bool rerun; ws::Snapshot base; IngestScope scope;
                     std::vector<std::string> tracks; std::int64_t remainingRequests, remainingTokens; };
struct VariantProduct { Json roleResult; std::int64_t requests = 0; std::optional<std::int64_t> tokens; };
using VariantGenerator = std::function<Result<VariantProduct>(const VariantWork&)>;  // pure: no store access
VariantGenerator nativeVariantGenerator();

struct VariantRunOptions { bool acknowledgeCharged = false; std::function<bool()> cancelled; };

class VariantJobService {
public:
    VariantJobService(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    Status checkAllowed(const ws::TaskId& task);       // orch.variant.read_only|task_final|session_closed|session_paused
    Result<VariantJobView> request(const VariantJobSpec& spec, const TaskActor& actor);  // stores variant.job only
    Result<std::optional<VariantWork>> next(const ws::EventId& job, const TaskActor& actor, const VariantRunOptions& o = {});
    Result<VariantResult> finish(const VariantWork& work, const Result<VariantProduct>& product, std::int64_t elapsedMs);
    Result<VariantJobView> run(const ws::EventId& job, const VariantGenerator& g, const TaskActor& actor, const VariantRunOptions& o = {});
    Status cancelRemaining(const ws::EventId& job, const TaskActor& actor);  // not_run(cancelled) for rows without result
    Result<VariantJobView> load(const ws::EventId& job);           // events only; never runs
    Result<std::vector<VariantJobView>> list(const ws::TaskId& task);  // oldest first
};
```

Errors: `orch.variant.not_permitted` (actor not the person), `orch.variant.*` validation, `orch.variant.unknown_job`,
`orch.variant.record` (malformed stored record), `orch.variant.interrupted` (provider-backed interrupted variant without
acknowledgement: `next` skips it and reports via the view), `orch.session.*`, `cand.*`, `ws.*`.

Rules:
- `next` returns nullopt when no row without a result is left. Before returning work it applies limits in order
  cancelled, time, requests (provider-backed only), tokens; a stop writes `not_run` results for every remaining row
  and returns nullopt.
- An interrupted row (start, no result) is returned again with `rerun = true` for native jobs, and for provider-backed
  jobs only when `acknowledgeCharged` is true; otherwise it is skipped (stays interrupted).
- `finish` with an error product records `failed` with the error code; with a quarantined ingestion `refused` with
  the first issue code; with a summarized result (no musical change) `refused` with `ingest.no_change`; with accepted
  ingestion, stores the candidate (provenance role = task role, profile, model, mock) and records `stored`. A storage
  failure records nothing (the row stays interrupted) and returns the error.
- Nothing in this header changes any branch head other than candidate branches, any task state or the session.
