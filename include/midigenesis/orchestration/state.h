#pragma once
// Composition state (MG-202). Contract: specs/202-mg-202-composition-state/contracts/state-api.md.
// Shared immutable snapshots of an MGL project (plan + score of record) with its resolved motif library, timeline,
// intent constraints, lock summary and append-only revision history. Every change (transaction, plan revision,
// constraint update, lock update, revert) is staged against the snapshot it was prepared on, dry-run on a private
// copy, checked by an independent lock invariant and published only by a matching user approval while its base is
// still current (no stale overwrite). Roles receive snapshots, never the state object, so they cannot approve.
// Part of mg_core (ADR 0003): no Qt, no network, no filesystem.
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/transaction.h"

namespace mg::orch {

inline constexpr const char* kUserAuthor = "user";
inline constexpr std::size_t kMaxConstraintValueBytes = 500;
inline constexpr std::size_t kMaxRoleIdLength = 32;

// "user" or a lowercase identifier of 1..32 characters ([a-z][a-z0-9_]*).
bool isValidAuthor(std::string_view author);

// ---------------- intent constraints ----------------
enum class ConstraintKind { Genre, Mood, Tempo, Key, Meter, Duration, Form, Energy, Narrative, Motif, Harmony, Range, Exclude, Other };
std::string constraintKindName(ConstraintKind k);  // genre | mood | ... | other
std::optional<ConstraintKind> constraintKindFromName(std::string_view name);

struct IntentConstraint {
    std::string id;     // MGL identifier, 1..64
    ConstraintKind kind = ConstraintKind::Other;
    std::string value;  // 1..500 bytes
    bool hard = false;
    std::string owner = kUserAuthor;  // "user" or role id
    std::string rationale;            // 0..2000 bytes
    bool operator==(const IntentConstraint&) const = default;
};

// ---------------- snapshot ----------------
struct MotifEntry {
    std::string name;
    bool phrase = false;
    std::vector<mgl::MotifNote> notes;
    std::string identity;
    std::vector<std::string> lineage;
};

struct TimelineSection {
    std::string label, type;
    int startBar = 0;  // 0-based score bar
    int bars = 0;
    double energy = 0.5, tension = 0.5;
    bool locked = false;
};

struct TimelineSummary {
    int totalBars = 0;
    int ppq = 480;
    std::string key;                  // e.g. "G major"
    std::vector<std::string> meters;  // "N/D@bar" (0-based score bar)
    std::vector<double> tempos;       // bpm in order
    std::vector<TimelineSection> sections;
};

struct LockSummary {
    std::vector<std::string> tracks;      // locked track names
    std::vector<StableId> notes;          // ids of locked notes (ascending)
    std::vector<std::size_t> chords;      // indices of locked chord events
    std::vector<std::string> sections;    // labels of locked sections
    // MG-443 region locks: "<id>#<digest>" per lock, or "malformed#<hex>" (core/region_locks.h); serialized only when
    // non-empty so summaries (and envelope hashes) of songs without region locks are unchanged.
    std::vector<std::string> regions;
};

struct Snapshot {
    std::uint64_t sequence = 0;
    std::uint64_t parent = 0;
    std::string contentRevision;  // mgl::revisionOf(project)
    mgl::Project project;
    std::vector<MotifEntry> motifs;  // themes by name, then phrases by name
    TimelineSummary timeline;
    std::vector<IntentConstraint> constraints;  // sorted by id
    LockSummary locks;
};
using SnapshotPtr = std::shared_ptr<const Snapshot>;

// Canonical deterministic JSON of a snapshot (no file paths, no secrets).
Json snapshotToJson(const Snapshot& s);
Json constraintToJson(const IntentConstraint& c);

// ---------------- change requests ----------------
enum class ChangeKind { Transaction, PlanRevision, ConstraintUpdate, LockUpdate, Revert };
std::string changeKindName(ChangeKind k);  // transaction | plan_revision | constraint_update | lock_update | revert

struct ConstraintEdit {
    enum class Op { Upsert, Remove };
    Op op = Op::Upsert;
    IntentConstraint constraint;  // Remove: only constraint.id is used
};

enum class LockTarget { Track, Note, Chord, Section };
struct LockEdit {
    LockTarget target = LockTarget::Track;
    std::string name;         // Track: track name; Section: section label
    StableId trackId = 0;     // Track (MG-829): the track's id; 0 = by name (a name shared by several tracks is refused)
    StableId noteId = 0;      // Note
    std::size_t chordIndex = 0;  // Chord
    bool locked = true;
};

struct ChangeRequest {
    std::string author = kUserAuthor;
    std::uint64_t baseSequence = 0;
    std::string baseRevision;
    ChangeKind kind = ChangeKind::Transaction;
    std::string rationale;  // 0..2000 bytes
    mgl::Transaction transaction;                 // Transaction
    std::optional<mgl::Document> plan;            // PlanRevision
    std::optional<std::uint64_t> seed;            // PlanRevision (default: current score seed, or 1)
    std::vector<ConstraintEdit> constraintEdits;  // ConstraintUpdate; optional with Transaction / PlanRevision
    std::vector<LockEdit> lockEdits;              // LockUpdate (author "user" only)
    std::uint64_t revertTo = 0;                   // Revert
};
// A request of `kind` by `author` based on snapshot `s` (base sequence and revision filled in).
ChangeRequest requestOn(const Snapshot& s, std::string author, ChangeKind kind);

struct StateError {
    std::string code;  // empty = no error; orch.state.*
    std::string message;
    std::vector<mgl::Diagnostic> diagnostics;  // MGL diagnostics for orch.state.mgl
    bool ok() const { return code.empty(); }
};

struct ChangePreview {
    mgl::ScoreDiff diff;
    std::vector<std::string> constraintsChanged;  // ids
    std::vector<std::string> locksChanged;        // "track:X", "note:N", "chord:I", "section:L"
    std::string resultRevision;
    std::string summary;  // one-line difference summary
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: new notes that another engine wrote, or that are missing; not in `summary`
};

enum class PendingStatus { Pending, Applied, Rejected, Stale };
std::string pendingStatusName(PendingStatus s);

struct PendingInfo {
    std::string id;  // "p1", "p2", ...
    std::string author;
    ChangeKind kind = ChangeKind::Transaction;
    std::uint64_t baseSequence = 0;
    std::string baseRevision;
    std::string rationale;
    ChangePreview preview;
    PendingStatus status = PendingStatus::Pending;
};

struct StageResult {
    std::optional<PendingInfo> pending;  // set iff ok
    StateError error;
    bool ok() const { return pending.has_value(); }
};

struct Approval {
    std::string pendingId;
    std::string contentRevision;  // the content revision the pending change was staged on
    std::string approver;         // non-empty
};

struct CommitResult {
    SnapshotPtr snapshot;  // the new current snapshot iff ok
    StateError error;
    bool ok() const { return snapshot != nullptr; }
};

struct RevisionRecord {
    std::uint64_t sequence = 0, parent = 0;
    std::string contentRevision;
    std::string author;
    std::string kind;  // changeKindName or "initial"
    std::string rationale;
    std::string approver;
    std::string pendingId;
    std::string summary;
};

struct StateLimits {
    std::size_t maxPending = 64;
    std::size_t retainedSnapshots = 32;  // 1..256; initial and current are always retained in addition
    std::size_t maxHistory = 100000;
    std::size_t maxConstraints = 256;
    std::size_t maxRationaleBytes = 2000;
};

class CompositionState;
struct CreateResult {
    std::unique_ptr<CompositionState> state;
    StateError error;
    bool ok() const { return state != nullptr; }
};

class CompositionState {
public:
    // Validates the initial constraints and limits; the initial snapshot is sequence 1 authored by "user".
    static CreateResult create(mgl::Project initial, std::vector<IntentConstraint> constraints = {}, StateLimits limits = {});

    CompositionState(const CompositionState&) = delete;
    CompositionState& operator=(const CompositionState&) = delete;

    SnapshotPtr current() const;
    SnapshotPtr snapshotAt(std::uint64_t sequence) const;  // null if unknown or evicted
    StageResult stage(const ChangeRequest& request);
    CommitResult approve(const Approval& approval);
    // MG-3932: the error that approve() would give now, or none. Changes nothing, so that an approval can be put to the
    // song before it is recorded here.
    StateError checkApproval(const Approval& approval) const;
    // MG-4044: the current version with exactly the locks of `song` (withLocksOf, session_locks.h), as a version of the
    // person's own: a role never locks. Changes no music. orch.state.empty_change when the locks are the same already.
    CommitResult takeLocks(const Composition& song);
    StateError reject(const std::string& pendingId);
    std::vector<PendingInfo> pending() const;
    // MG-330: the staged result of a pending change (the snapshot its approval would install), or null when unknown
    // or no longer pending. Read only: approval still goes through approve().
    SnapshotPtr pendingResult(const std::string& pendingId) const;
    std::vector<RevisionRecord> history() const;
    const StateLimits& limits() const { return limits_; }

private:
    struct Pending {
        PendingInfo info;
        std::shared_ptr<const Snapshot> result;  // staged result (sequence/parent assigned on approval)
    };
    explicit CompositionState(StateLimits limits) : limits_(limits) {}
    void retain(const SnapshotPtr& s);
    StateError approvalError(const Approval& approval) const;  // with mutex_ held

    StateLimits limits_;
    mutable std::mutex mutex_;
    SnapshotPtr current_;
    SnapshotPtr initial_;
    std::map<std::uint64_t, SnapshotPtr> retained_;
    std::map<std::uint64_t, Pending> pending_;  // keyed by pending number
    std::uint64_t nextPending_ = 1;
    std::vector<RevisionRecord> history_;
};

// Lock summary of a composition (locked tracks by name, locked note ids ascending, locked chord indices, locked
// section labels) and its canonical JSON {"chords","notes","sections","tracks"} (MG-320 reuses both for revisions).
LockSummary lockSummaryOf(const Composition& c);
Json lockSummaryToJson(const LockSummary& l);
// Validates a constraint set (ids, kinds, value/rationale bounds, owners, no duplicates, count limit).
StateError validateConstraints(const std::vector<IntentConstraint>& constraints, const StateLimits& limits = {});
// Inverse of constraintToJson; nullopt when a field is missing or has the wrong type or kind.
std::optional<IntentConstraint> constraintFromJson(const Json& j);

// Builds a snapshot (motif library, timeline, lock summary, sorted constraints) for a project.
Snapshot buildSnapshot(mgl::Project project, std::vector<IntentConstraint> constraints, std::uint64_t sequence, std::uint64_t parent);

// Independent lock invariant (FR-006): empty when every locked track (by track id, MG-829 rule below), note (by id),
// chord (exact event) and section (by label) of `before` is present and identical in `after`, except the items in `exempt`
// ("track:X", "note:N", "chord:I", "section:L") whose lock the user changed. A locked section is also violated
// ("section:L") when the material in its bar range [barToTick(startBar), barToTick(startBar + bars)) of `before`
// changes on any track: notes whose sounding interval overlaps it, controller events in it, chords overlapping it
// (MG-443 region bounds; a note crossing the section boundary is protected, one ending at its start is not).
// MG-4818: also "tuning" when the song's tuning differs and one of pitchLocks() is not exempt: the tuning moves every pitched note.
std::vector<std::string> lockViolations(const Composition& before, const Composition& after, const std::vector<std::string>& exempt = {});
inline constexpr const char* kTuningLockKey = "tuning";
// MG-4818: the locks that keep a sounding note at its pitch, as keys: locked tracks and notes outside the drum channel, and locked
// sections and region locks in whose bars such a track of theirs sounds. Not among them: chord locks and time locks.
std::vector<std::string> pitchLocks(const Composition& song, const std::vector<std::string>& exempt = {});

// MG-829 (R6-253, RP-178 F2-02): track identity for locks. A track id is usable when it is non-zero and no other track of
// the song has it. lockViolations matches a locked track of `before` in `after` by its usable id; when the id is not
// usable or no track of `after` has it, by its name when the name is unique in both versions; otherwise, when the id is
// not usable, by stored order (the k-th track of that name in `before` is the k-th track of that name in `after`).
// Violation key of a track: "track:<name>" when the name is unique in `before`, else "track:<name>#<position>"
// (1-based position in stored order). A locked track is exempt when `exempt` holds its violation key, its identity key
// or (unique name) "track:<name>".
// Identity key of track `index`: "trackid:<id>" (usable id) or "trackname:<name>#<k>" (k-th track of that name).
std::string trackIdentityKey(const Composition& c, std::size_t index);
// The identity keys of the locked tracks of `c` (lock-change detection per track, also for shared names).
std::set<std::string> lockedTrackKeys(const Composition& c);
// The violation key of track `index` of `c` ("track:<name>" or "track:<name>#<position>").
std::string trackLockKey(const Composition& c, std::size_t index);

// MG-3561: the key of one section among several of its name: "sectionat:17:Chorus", the first bar counted from 1. Worked out
// when needed, never stored: a LockSummary holds names only. lockViolations exempts a locked section by it too.
std::string sectionLockKey(const Section& s);
// The sections that `before` and `after` both hold, equal in everything but the lock.
struct SectionLockChanges {
    std::vector<std::string> cleared, set;  // sectionLockKey
};
SectionLockChanges sectionLockChanges(const Composition& before, const Composition& after);

}  // namespace mg::orch
