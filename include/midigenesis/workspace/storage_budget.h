#pragma once
// History storage budget (MG-389). Contract: specs/389-mg-389-history-storage-budget/contracts/storage-budget.md.
// autocreator.md section 5: preserve rejected candidates by default, explicit deletion/retention and storage quota; no
// silent deletion of unique history; no history rewriting. Payloads are stored once per content hash (MG-321), so
// deduplication is measured here, not performed: referenced bytes (every version's component hashes, counted per
// reference) against the bytes stored for them, and growth per version (bytes first stored with each version). A storage
// budget (append-only `storage.budget` events, newest wins; default 2 GiB, warning from 80%) only classifies the total as
// ok / approaching / over: nothing is ever removed automatically. Explicit cleanup offers only assistant candidates that
// nothing else references; WorkspaceService::cleanupCandidates removes exactly a previewed plan (confirmation code) in one
// transaction and records it. Stored content is not compressed (a format change; reported as a follow-up). Part of
// mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr std::uint64_t kDefaultBudgetBytes = 2ull * 1024 * 1024 * 1024;
inline constexpr int kDefaultBudgetWarnPercent = 80;
inline constexpr std::uint64_t kMinBudgetBytes = 1ull * 1024 * 1024;
inline constexpr std::uint64_t kMaxBudgetBytes = 1ull * 1024 * 1024 * 1024 * 1024;
inline constexpr const char* kStorageBudgetEvent = "storage.budget";
inline constexpr const char* kHistoryCleanupEvent = "history.cleanup";
// MG-509 reject-and-retain records (subject = the candidate version); their fold is the current rejection. They never
// change eligibility; cleanupCandidates marks currently rejected candidates as `rejected`.
inline constexpr const char* kCandidateRejectedEvent = "candidate.rejected";
inline constexpr const char* kCandidateReinstatedEvent = "candidate.reinstated";
// MG-4888: the record of `studio proposals reject` (MG-688). Programs before MG-4888 wrote it alone, so it is a rejection too.
inline constexpr const char* kStudioProposalRejectedEvent = "studio.proposal.rejected";
inline constexpr const char* kRejectionSchema = "mg.rejection/1";  // candidate.rejected and candidate.reinstated
inline constexpr const char* kCleanupSchema = "mg.cleanup/1";
inline constexpr std::size_t kMaxCleanupCandidates = 32;  // keeps one cleanup record within the 16 KiB event bound

struct KindTotal {
    std::size_t count = 0;
    std::uint64_t bytes = 0;
    bool operator==(const KindTotal&) const = default;
};

struct VersionGrowth {
    std::uint64_t sequence = 0;
    RevisionId revision;
    std::uint64_t addedBytes = 0;  // bytes of component blobs first referenced by this version
    bool operator==(const VersionGrowth&) const = default;
};

struct StorageReport {
    std::map<std::string, KindTotal> kinds;  // blob kind name -> totals
    std::size_t totalBlobs = 0;
    std::uint64_t totalBytes = 0;
    std::size_t versions = 0;
    std::uint64_t referencedBytes = 0;     // every version's component blobs, each reference counted
    std::uint64_t storedVersionBytes = 0;  // the same blobs, each counted once
    std::uint64_t sharedBytes = 0;         // referenced - stored (saved by content addressing)
    std::vector<VersionGrowth> growth;     // ascending sequence; sums to storedVersionBytes
    std::size_t candidates = 0;            // assistant candidates (alone on a non-main branch)
    std::uint64_t candidateOnlyBytes = 0;  // component bytes used by no version other than candidates
    std::uint64_t draftBytes = 0;          // checkpoint draft blobs
};
// Totals per blob kind. The hashes in `leaveOut` are neither counted nor read. Errors: ws.store.*, ws.blob.*.
Result<std::map<std::string, KindTotal>> storedKinds(StoreReader& reader, const std::set<std::string>& leaveOut = {});
// One snapshot; reads only. Errors: ws.store.*.
Result<StorageReport> measureStorage(StoreReader& reader);

// MG-3813: what uses the space, for people. One entry per kind of stored content with its musician name, largest first
// (equal sizes by kind name); the bytes add up to report.totalBytes. Pure.
struct StorageConsumer {
    std::string kind;  // stored kind name
    std::string text;  // "Notes and tracks", ...; "Other content" for a kind this program does not know
    std::uint64_t bytes = 0;
    std::size_t count = 0;
    bool operator==(const StorageConsumer&) const = default;
};
std::vector<StorageConsumer> storageConsumers(const StorageReport& report);
// The versions that added the most (only those that added something), largest first, then newer first. Pure.
std::vector<VersionGrowth> largestVersions(const StorageReport& report, std::size_t limit);

struct StorageBudget {
    std::uint64_t limitBytes = kDefaultBudgetBytes;
    int warnPercent = kDefaultBudgetWarnPercent;
    std::string setBy;  // "" = default
    UtcTime setAt;
    bool operator==(const StorageBudget&) const = default;
};
// Newest storage.budget event of the workspace, else the default. Errors: ws.store.*.
Result<StorageBudget> currentBudget(StoreReader& reader, const WorkspaceId& workspace);
// The person sets a budget (limit 1 MiB..1 TiB, warning 1..99 percent). Errors: ws.storage.quota,
// ws.service.not_permitted, ws.service.read_only, ws.store.*.
Result<StorageBudget> setStorageBudget(WorkspaceService& service, std::uint64_t limitBytes, int warnPercent, const Actor& caller);

enum class BudgetLevel { Ok, Approaching, Over };
std::string_view budgetLevelName(BudgetLevel l);  // ok | approaching | over
// Over when total > limit; approaching when total * 100 >= limit * warnPercent; else ok. Pure.
BudgetLevel budgetLevel(const StorageReport& report, const StorageBudget& budget);

// MG-4263 (FR-013): a draft that was taken only in part (a merge or promotion limited to tracks or bars, also one that an
// older program recorded as complete, or the acceptance of selected bars) and still holds changes. The cleanup never offers
// it: reason rest_not_merged, or rest_unknown when it cannot be told whether something was left out.
inline constexpr const char* kReasonRestNotMerged = "rest_not_merged";
inline constexpr const char* kReasonRestUnknown = "rest_unknown";
struct LeftOver {
    std::string into;  // the branch that took part of the draft
    DraftRest rest;
    bool operator==(const LeftOver&) const = default;
};
struct CleanupCandidate {
    RevisionId revision;
    BranchId branch;
    std::string branchName;
    std::string role;
    std::string hash;
    bool rejected = false;              // a recorded rejection names it
    bool eligible = false;
    std::vector<std::string> reasons;   // why not eligible (sorted); empty when eligible
    std::optional<LeftOver> leftOver;   // MG-4263: what would be lost with it
    bool onlyLeftOver = false;          // MG-4263: that is the only reason to keep it
};
// Every assistant candidate with eligibility, newest first. Errors: ws.store.*.
Result<std::vector<CleanupCandidate>> cleanupCandidates(StoreReader& reader);
// MG-2900: one step in the life of a candidate version: rejected or reinstated (specs/2900-mg-2900-additions-mg-509-pcps).
struct RejectionStep {
    bool rejected = false;
    EventId event;  // empty for a rejection known only from the composer session's saved state
    std::string candidateHash, actor, reason;  // empty when the record has none or is damaged
    UtcTime at;
    std::size_t order = 0;  // place among all events of the song; 0 is before the first event
};
// MG-2900: the one reader of rejections. For each version its steps, oldest first; the last step decides. It reads
// candidate.rejected, candidate.reinstated, studio.proposal.rejected, the approval inbox's mode.decision with choice reject,
// and, for a version that no event names, the status "rejected" in the composer session's saved state of a branch. A damaged
// rejection counts, a damaged restoration doesn't. Reads only. Errors: ws.store.*.
Result<std::map<RevisionId, std::vector<RejectionStep>>> rejectionSteps(StoreReader& reader);
// MG-2900: the versions that are rejected now, for a caller that asks again and again (the window at every save). The whole song is read
// again only when it has a new event; each rejection, restoration and saved session state writes one.
class RejectedVersions {
public:
    Result<std::set<RevisionId>> now(StoreReader& reader);  // errors: ws.store.*
    std::size_t reads() const { return reads_; }            // how often the whole song was read

private:
    std::set<RevisionId> versions_;
    std::string newest_;  // the song's newest event when versions_ was read; empty: read again
    std::size_t reads_ = 0;
};
// MG-509: candidates whose newest reject-and-retain record is a rejection, newest rejection first. Errors: ws.store.*.
Result<std::vector<RevisionId>> currentlyRejectedCandidates(StoreReader& reader);
// MG-2011: refuses the promotion of a candidate whose last step in rejectionSteps is a rejection: ws.promote.rejected
// "version <id> was rejected; reinstate it before promoting it". Reads only. Errors: also ws.store.*.
Status refuseRejectedCandidate(StoreReader& reader, const RevisionId& candidate);

// MG-4263: what would be lost, for people: "it still holds changes that are not in main: track 3 (Bass) bars 4-6, 2 changes;
// ...", or that it cannot be told. Pure.
std::string leftOverText(const LeftOver& leftOver);

// A draft in the plan that still holds changes no branch took (MG-4263).
struct CleanupLoss {
    RevisionId revision;
    std::string branchName;
    LeftOver leftOver;
    bool operator==(const CleanupLoss&) const = default;
};

struct CleanupPlan {
    std::vector<RevisionId> revisions;  // sorted
    std::vector<BranchId> branches;     // sorted
    std::vector<std::string> branchNames;
    std::vector<std::string> blobs;     // sorted unique hashes removed
    std::uint64_t freedBytes = 0;
    std::vector<CleanupLoss> losses;    // MG-4263: only with loseLeftOver; changes that would exist nowhere any more
    std::string code;                   // SHA-256 hex of the canonical plan JSON
};
// Exact plan for removing the given candidates (at most 32). Errors: ws.cleanup.empty, ws.cleanup.too_many, ws.cleanup.ineligible (first reason in the
// message), ws.cleanup.left_over (MG-4263), ws.service.revision, ws.store.*.
// MG-4263 (FR-013): a draft whose only reason to stay is that it still holds changes is refused with ws.cleanup.left_over,
// which names them, unless `loseLeftOver` says that the person knows and wants to lose them; the plan then lists them in
// `losses`, and they are part of its code.
Result<CleanupPlan> previewCleanup(StoreReader& reader, const std::vector<RevisionId>& revisions, bool loseLeftOver = false);
// Canonical plan JSON (the code is its SHA-256).
std::string cleanupPlanJson(const CleanupPlan& plan);

}  // namespace mg::ws
