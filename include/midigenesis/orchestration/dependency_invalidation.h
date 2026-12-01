#pragma once
// Dependency invalidation (MG-364). Contract: specs/364-mg-364-dependency-invalidation/contracts/dependency-invalidation.md.
// Each task declares the upstream inputs it requires as a read set (mg.task.reads/1, the MG-319 tasks.read_set payload):
// plan, constraint ids, harmony, motif ids, locks and note reads over a region (whole song or 1-based bars); a default
// is derived from the MG-358 task kind. The upstream change between two versions lists chord bars and note cells (the
// MG-206 coordinator footprint, both positions of a move), motif ids, lock changes located by track and bars (MG-202
// lock summaries), constraint ids and whether the plan changed. A task or stored candidate (its task's reads plus the
// notes of its own footprint) is stale exactly when its reads intersect the change; every verdict names the matching
// dependency kinds and bars/ids. Unaffected work is reported as retained and never touched. Stale labels are
// append-only events (task.stale / candidate.stale, subject = the task id) referencing the causing revision, idempotent
// per subject and revision; they never change the MG-357 lifecycle, delete or alter tasks, assignments or candidates,
// dispatch work or move a branch. Stale candidates are not offered for approval. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kReadSetSchema = "mg.task.reads/1";
inline constexpr const char* kStaleSchema = "mg.stale/1";
inline constexpr const char* kTaskStaleEvent = "task.stale";
inline constexpr const char* kCandidateStaleEvent = "candidate.stale";
inline constexpr std::size_t kMaxReadIds = 256;

struct ReadRegion {
    bool song = true;
    int fromBar = 0, toBar = 0;  // 1-based inclusive when !song
    static ReadRegion wholeSong() { return ReadRegion{}; }
    static ReadRegion bars(int from, int to) { return ReadRegion{false, from, to}; }
    bool contains(int bar) const { return song || (bar >= fromBar && bar <= toBar); }
    bool operator==(const ReadRegion&) const = default;
};

struct ReadSet {
    ReadRegion region;
    bool plan = false;
    bool allConstraints = false;
    std::vector<std::string> constraints;
    bool harmony = false;
    bool locks = false;
    bool allMotifs = false;
    std::vector<std::string> motifs;
    bool notes = false;                    // note reads in the region
    std::vector<std::string> noteTracks;   // empty with notes = every track
    std::set<std::pair<std::string, int>> noteCells;  // extra exact (track, bar) reads (a candidate's own footprint)
    bool operator==(const ReadSet&) const = default;
};
// Default reads of an MG-358 task kind (form | harmony | motif | bass | rhythm | orchestration | expression | review);
// an unknown kind reads everything in its region.
ReadSet defaultReadSet(std::string_view taskKind, const ReadRegion& region);
// The reads of a durable session task (MG-359): its stored tasks.read_set when that holds mg.task.reads/1, otherwise
// the default of its MG-358 kind over its region.
ReadSet readSetFor(const SessionTaskView& task);
Json readSetToJson(const ReadSet& r);
Result<ReadSet> readSetFromJson(const Json& j);  // orch.reads.json

struct LockChange {
    std::string item;   // "track:X" | "note:N" | "chord:I" | "section:L"
    std::string track;  // owning track, "" for chords and sections (all tracks)
    std::set<int> bars;  // empty = every bar (whole track)
};
struct UpstreamChange {
    std::set<int> chordBars;
    std::set<std::string> motifs;
    std::vector<LockChange> locks;
    std::set<std::pair<std::string, int>> noteCells;
    std::set<std::string> constraints;
    bool plan = false;
    bool empty() const { return chordBars.empty() && motifs.empty() && locks.empty() && noteCells.empty() && constraints.empty() && !plan; }
};
UpstreamChange upstreamChange(const ws::RevisionEnvelope& before, const ws::RevisionEnvelope& after);

struct StaleReason {
    std::string kind;    // harmony | motif | lock | notes | constraint | plan
    std::string detail;  // e.g. "bars 10", "hook", "note:12", "Bass@3", "tempo", "plan"
    bool operator==(const StaleReason&) const = default;
};
std::vector<StaleReason> staleReasons(const ReadSet& reads, const UpstreamChange& change);

struct InvalidationSubject {
    enum class Kind { Task, Candidate };
    Kind kind = Kind::Task;
    ws::TaskId task;
    std::string record;  // candidate record hash (Candidate only)
    ReadSet reads;
    bool final = false;  // succeeded or cancelled task: never labelled (Task only)
};
struct InvalidationVerdict {
    InvalidationSubject subject;
    bool stale = false;
    bool skipped = false;  // final task
    std::vector<StaleReason> reasons;
};
struct InvalidationReport {
    std::vector<InvalidationVerdict> verdicts;  // input order
    std::size_t staleCount() const;
    std::size_t retainedCount() const;
};
InvalidationReport evaluateInvalidation(const std::vector<InvalidationSubject>& subjects, const UpstreamChange& change);
// A candidate's reads: its task's reads plus the note cells of its own footprint.
ReadSet candidateReads(const ReadSet& taskReads, const CandidateRecord& record);

struct StaleLabel {
    InvalidationSubject::Kind kind = InvalidationSubject::Kind::Task;
    ws::TaskId task;
    std::string record;  // Candidate only
    ws::RevisionId causingRevision;
    std::vector<StaleReason> reasons;
};
// Appends one event per stale verdict not already labelled for (subject, causing revision), in one transaction.
// Returns the number of labels written. Errors: orch.stale.revision (null), ws.store.*.
Result<std::size_t> recordStaleLabels(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::RevisionId& causingRevision,
                                      const InvalidationReport& report, ws::UtcTime at);
// Labels of a task and of its candidates, oldest first.
Result<std::vector<StaleLabel>> staleLabels(ws::WorkspaceStore& store, const ws::TaskId& task);
// The task's stored candidates (MG-363) that carry no stale label.
Result<std::vector<StoredCandidate>> offerableCandidates(ws::WorkspaceService& service, const ws::TaskId& task);
// For each stored candidate of `task`: change from its base version to `newHead`, evaluated against
// candidateReads(reads, record), stale ones labelled with newHead's revision.
Result<InvalidationReport> invalidateTaskCandidates(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task,
                                                    const ReadSet& reads, const ws::Snapshot& newHead, ws::UtcTime at);

}  // namespace mg::orch
