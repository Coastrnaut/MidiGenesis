#pragma once
// Variant jobs (MG-457). Contract: specs/457-mg-457-candidate-generation-ui/contracts/variant-jobs.md.
// The person asks for N alternatives (1..8) of one session task with a base seed (variant i uses seed base + i), the
// tracks to vary inside the task scope, an engine and limits (provider requests, tokens, elapsed seconds). The job
// record is stored on the task before anything runs (autocreator.md section 5: commit intent before work). Each variant
// gets a start record before it runs and exactly one result record: stored (an MG-363 candidate of the task, after the
// MG-362 scope and lock checks; never main), refused (check code), failed (error code) or not run (the limit or cancel
// that stopped the job). Limits are cumulative over every run of the job (stored usage is summed; a restart never resets
// them); unknown token usage counts at the variant's worst-case estimate. Loading rebuilds jobs from the records only
// and never runs anything; a start without a result is interrupted and runs again only by the person's explicit
// continue (for a provider-backed job only with the acknowledgement that the earlier request may have been charged).
// Work is split (next / generator / finish) so a host can run the generator off its UI thread while store access stays
// on the thread that owns the store. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/steering.h"
#include "midigenesis/orchestration/variant_binding.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::edit {
struct RegenReport;
}

namespace mg::orch {

inline constexpr const char* kVariantJobEvent = "variant.job";
inline constexpr const char* kVariantStartEvent = "variant.start";
inline constexpr const char* kVariantResultEvent = "variant.result";
inline constexpr const char* kVariantJobSchema = "mg.variant.job/1";
inline constexpr const char* kVariantStartSchema = "mg.variant.start/1";
inline constexpr const char* kVariantResultSchema = "mg.variant.result/1";
inline constexpr const char* kNativeVariantEngine = "native";
inline constexpr int kMaxVariants = 8;
inline constexpr std::size_t kMaxVariantTracks = 8;         // choices: a track, or all chosen tracks of one group
inline constexpr std::size_t kMaxGroupedVariantTracks = 32;  // MG-3538: tracks behind those choices
inline constexpr std::uint64_t kMaxVariantSeed = (1ull << 53) - 1;
inline constexpr std::int64_t kMaxVariantRequests = 10000;
inline constexpr std::int64_t kMaxVariantTokens = 1'000'000'000'000;
inline constexpr std::int64_t kMaxVariantSeconds = 604800;
inline constexpr std::int64_t kMaxTokensPerVariant = 1'000'000'000;

struct VariantLimits {
    std::int64_t maxRequests = 0;  // 0..10,000; provider-backed engines only (0 = no provider request)
    std::int64_t maxTokens = 0;    // 0..10^12, 0 = no limit
    std::int64_t maxSeconds = 0;   // 0..604,800, 0 = no limit
    bool operator==(const VariantLimits&) const = default;
};

struct VariantJobSpec {
    ws::TaskId task;
    int count = 3;                    // 1..8
    std::uint64_t baseSeed = 1;       // 0..2^53-1
    std::vector<std::string> tracks;  // 1..32 track names that make 1..8 choices (variantChoices)
    std::string engine = kNativeVariantEngine;  // "native" or a provider engine label (1..32, [a-z0-9_.:-])
    std::string providerProfile = "offline";    // "offline" for native, else an MG-483 profile id
    std::string model = "native";               // label <= 128 bytes
    bool mock = false;
    std::int64_t tokensPerVariant = 0;  // worst-case tokens of one provider variant (0..10^9)
    VariantLimits limits;
    edit::Steering steering;  // MG-2582: native engine only; stored (JSON "steering") only when a choice is made
    bool providerBacked() const { return engine != kNativeVariantEngine; }
    bool operator==(const VariantJobSpec&) const = default;
};
// Field rules without the store. Errors: orch.variant.count, orch.variant.seed, orch.variant.tracks, orch.variant.engine,
// orch.variant.profile, orch.variant.limits.
Status validateVariantSpec(const VariantJobSpec& spec);
// MG-3538: how many choices these tracks are. Tracks with the same group label (the track manager's group) are one choice.
std::size_t variantChoices(const Composition& song, const std::vector<std::string>& tracks);

enum class VariantOutcome { Stored, Refused, Failed, NotRun };
std::string_view variantOutcomeName(VariantOutcome o);  // stored | refused | failed | not_run
enum class VariantRowState { NotRunYet, Interrupted, Stored, Refused, Failed, NotRun };
std::string_view variantRowStateName(VariantRowState s);  // not_run_yet | interrupted | stored | refused | failed | not_run
enum class VariantJobState { Requested, Interrupted, Complete, Stopped };
std::string_view variantJobStateName(VariantJobState s);  // requested | interrupted | complete | stopped

struct VariantResult {
    int index = 0;
    std::uint64_t seed = 0;
    VariantOutcome outcome = VariantOutcome::Failed;
    std::string candidate;  // MG-363 record hash (stored only)
    bool created = false;   // stored: false when an identical candidate already existed
    std::optional<int> sameAs;  // stored: an earlier index of this job with the same candidate
    std::string message;        // why an offline variant failed or (MG-4131) any variant was refused, in words; JSON "message", absent in other and older records
    std::string code;           // refused / failed code, or not-run reason (limit.requests | limit.tokens | limit.time | cancelled)
    std::int64_t requests = 0;
    std::optional<std::int64_t> tokens;  // reported; nullopt = unknown
    std::int64_t countedTokens = 0;      // counted against the limit
    std::int64_t elapsedMs = 0;
    // MG-1072: canonical-event distinctness key of the stored candidate (work scope, stable track ids; JSON "distinct")
    // and the earliest earlier stored index of the job with the same key (JSON "distinctAs"). Written only for new
    // stored results; absent members keep older records byte-identical. Unset key = unknown, never distinct.
    std::optional<std::string> distinctKey;
    std::optional<int> distinctAs;
    bool operator==(const VariantResult&) const = default;
};

struct VariantRow {
    int index = 0;
    std::uint64_t seed = 0;
    VariantRowState state = VariantRowState::NotRunYet;
    std::optional<VariantResult> result;
};

struct VariantUsage {
    std::int64_t requests = 0;
    std::int64_t countedTokens = 0;
    std::int64_t elapsedMs = 0;
    int unknownTokenVariants = 0;
};

// MG-1072: stored results sharing one distinctness key; members ascending, the first is the representative.
struct DistinctGroup {
    std::string key;
    std::vector<int> members;
};

struct VariantJobView {
    ws::EventId id;
    VariantJobSpec spec;
    std::string actor;
    ws::UtcTime at;
    std::vector<VariantRow> rows;  // index order, size = spec.count
    VariantUsage usage;
    VariantJobState state = VariantJobState::Requested;
    std::string stopCode;  // the not-run reason when stopped
    int stored() const;
    int remaining() const;  // rows without a result (not run yet or interrupted)
    // MG-1072: groups of stored rows by key (first appearance order); rows without a key are not grouped.
    std::vector<DistinctGroup> distinctGroups() const;
    int distinctCount() const;  // distinctGroups().size()
    int unknownKeys() const;    // stored rows without a key
};

// MG-1072 reject-all result. Skip reasons: approved | revise | rejected (a reject patch decision) | already_rejected.
struct RejectAllSkip {
    std::string candidate;  // MG-363 record hash
    std::string reason;
};
struct RejectAllResult {
    std::vector<std::string> rejected;  // record hashes, storage order
    std::vector<RejectAllSkip> skipped;
    bool nothingToReject() const { return rejected.empty(); }
};

// MG-1072 (input of MG-1073): the factual difference of one stored variant against its base, from stored data only:
// counts from the record's evaluation and the first and last 1-based bar touched by the stored patch (added and
// modified notes at their position in the candidate version, removed notes at their position in the base version).
struct VariantDifference {
    std::size_t added = 0, removed = 0, modified = 0;
    int fromBar = 0, toBar = 0;  // 0/0 when the patch is empty
};

// Every limit with its value and the actual use; unknown token usage is named, never shown as zero.
std::string variantLimitsText(const VariantJobSpec& spec);
std::string variantLimitsText(const VariantJobView& job);

struct VariantWork {
    ws::EventId job;
    int index = 0;
    std::uint64_t seed = 0;
    bool rerun = false;  // the variant had been started before (interrupted)
    ws::Snapshot base;   // the task's assigned base revision, hash-verified
    IngestScope scope;   // the task's ingestion scope
    std::vector<std::string> tracks;
    std::string role;
    edit::Steering steering;  // MG-2582: the job's
    std::int64_t remainingRequests = 0;  // provider-backed only
    std::int64_t remainingTokens = -1;   // -1 = no token limit
    std::optional<ws::Actor> person{};   // MG-4378: as VariantRunOptions::person
};

struct VariantProduct {
    Json roleResult;  // mg.role.result/1
    std::int64_t requests = 0;
    std::optional<std::int64_t> tokens;  // nullopt = unknown
    // MG-466 follow-up: the provider audit row of the request that produced this result (PersistentAuditProvider::
    // lastSeq), if any. A stored candidate gets that row linked and its MG-455 rationale recorded (traceStoredResult).
    std::optional<std::int64_t> auditSeq;
    std::map<std::string, std::string> engineRecords;  // MG-2232: metadata entries of the regenerated tracks (core/engine_record.h)
    std::string servedModel;  // MG-3798: the model name of the answer; empty = not reported or offline
};
// Pure computation over `work` (no store access); may run on any thread.
using VariantGenerator = std::function<Result<VariantProduct>(const VariantWork& work)>;
// Offline engine: MG-113 selective regeneration of the work's tracks over the task bars with the variant seed on a copy
// of the base score; the exact difference as a role result. 0 requests, 0 tokens (known).
VariantGenerator nativeVariantGenerator();
// MG-1062: the same engine with the context arm (MG-1061) and its motif and hard register options (MG-1062). Default
// options give the basic arm, identical to nativeVariantGenerator().
struct NativeVariantOptions {
    bool contextAware = false;
    bool motif = false;
    std::optional<int> registerLow, registerHigh;
    bool listen = false;     // MG-3560: RegenSpec::listen
    bool songMotif = false;  // MG-3560: RegenSpec::songMotif
    std::optional<bool> guardPadBass;  // MG-1544: RegenSpec::guardPadBass (unset = the song's setting)
    std::optional<int> contextSection;  // MG-3852: RegenSpec::contextSection (needs contextAware; unset = unchanged)
    edit::RegenReport* report = nullptr;  // MG-1062 FR-007: takes the report of the last variant; must outlive the generator; nothing stored changes
};
VariantGenerator nativeVariantGenerator(const NativeVariantOptions& options);

struct VariantRunOptions {
    bool acknowledgeCharged = false;  // provider-backed: rerun interrupted variants although they may have been charged
    std::function<bool()> cancelled;  // checked before each variant
    // MG-4378: set by the studio's windows for a job that the person started: its variants are proposals of this job and may
    // change notes that an AI wrote. Left out by a program.
    std::optional<ws::Actor> person{};
};

class VariantJobService {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The services must share one store and outlive this object.
    VariantJobService(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Errors: ws.service.read_only, orch.variant.task_final, orch.session.closed, orch.session.paused, orch.session.*.
    Status checkAllowed(const ws::TaskId& task);
    // The person's request: checks, then one variant.job event; nothing runs. Errors: orch.variant.not_permitted,
    // validateVariantSpec errors, orch.variant.tracks (unknown, locked or outside the task scope), checkAllowed errors.
    Result<VariantJobView> request(const VariantJobSpec& spec, const TaskActor& actor);
    // The next variant to run (a start record is written first) or nullopt when nothing is left or a limit/cancel
    // stopped the job (not_run results are written for every remaining row). Errors: orch.variant.not_permitted,
    // orch.variant.unknown_job, orch.variant.record, checkAllowed errors, ws.*.
    Result<std::optional<VariantWork>> next(const ws::EventId& job, const TaskActor& actor, const VariantRunOptions& options = {});
    // Checks and stores the outcome of one variant. A storage failure records nothing (the row stays interrupted).
    // MG-4378: a variant that the song refuses is a result (Refused, with the code and the words); a model's answer is then
    // also kept as a refused answer (refused_answer.h), so it is neither lost nor asked for again.
    Result<VariantResult> finish(const VariantWork& work, const Result<VariantProduct>& product, std::int64_t elapsedMs);
    // next / generator / finish on the calling thread until nothing is left.
    Result<VariantJobView> run(const ws::EventId& job, const VariantGenerator& generator, const TaskActor& actor,
                               const VariantRunOptions& options = {});
    // The person's cancel: not_run(cancelled) for every row without a result. Errors: orch.variant.not_permitted, ...
    Status cancelRemaining(const ws::EventId& job, const TaskActor& actor);
    // From records only; never runs anything. Errors: orch.variant.unknown_job, orch.variant.record, ws.store.*.
    Result<VariantJobView> load(const ws::EventId& job, Status* whole = nullptr);  // MG-5313: `whole`: was everything read to its end?
    Result<std::vector<VariantJobView>> list(const ws::TaskId& task);  // oldest first
    // MG-1072: the person's reject-all of the undecided candidates (no current rejection, no patch decision; a stale
    // candidate counts as undecided) of `job` when given, else of the task, in one transaction. Never writes a version,
    // branch, name, lock or head. Errors: orch.variant.unknown_job, rejectCandidatesAtomically errors, cand.*, ws.*.
    Result<RejectAllResult> rejectAll(const ws::TaskId& task, const std::optional<ws::EventId>& job, const std::string& rationale,
                                      const ws::Actor& caller);
    // MG-1072: see VariantDifference. Errors: orch.variant.not_stored, cand.*, ws.*.
    Result<VariantDifference> difference(const VariantResult& stored);
    // MG-1458: the near-identical pairs of the job's stored variants and what bound them (variant_binding.h), over the
    // job's tracks and the task's bars, with the base song, plan and constraints of the variants' base version. Variants
    // on another base are not compared. Stores nothing. Errors: orch.variant.unknown_job, cand.*, ws.*.
    Result<std::vector<NearPair>> binding(const ws::EventId& job);

private:
    ws::UtcTime now() const;
    Result<ws::TaskId> taskOfJob(const ws::EventId& job);
    Status append(const ws::TaskId& task, const char* kind, const Json& payload);
    Status writeNotRun(const VariantJobView& job, const std::string& code);
    Status keepRefusedVariant(const VariantWork& work, const VariantJobSpec& spec, const VariantProduct& product, const Error& why);
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
