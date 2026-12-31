#pragma once
// Version diff (MG-383). Contract: specs/383-mg-383-version-diff/contracts/version-diff.md.
// Two-way comparison of any two versions of a song by stable identity: notes and tracks by their stable IDs (a note
// whose start or track changed is one move, not a removal plus an addition), chords by start tick and sections by start
// bar (they carry no ID), intent constraints by constraint ID, the plan by state, content hash and detach reason (never
// compiled), song settings (title, key, key changes, tempo and meter map) and every lock kind (note, track, chord,
// section, region) separately from content changes. Deterministic: every list is sorted by identity; identical content
// gives an empty diff. MG-384 (selective merge) and MG-385 (three-way conflicts) build on it. Reads only; no provider.
// Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

enum class DiffKind { Added, Removed, Modified, Moved };
std::string_view diffKindName(DiffKind k);  // added | removed | modified | moved

struct NoteChange {
    StableId note = 0;
    DiffKind kind = DiffKind::Modified;   // Moved: start or track changed (other fields may also change)
    StableId fromTrack = 0, toTrack = 0;  // 0 when absent on that side
    std::vector<std::string> fields;      // changed fields, sorted: articulation, duration, motif, pitch, release_velocity, start, track, velocity
    std::optional<Note> before, after;
    bool operator==(const NoteChange&) const = default;
};

struct TrackChange {
    StableId track = 0;
    DiffKind kind = DiffKind::Modified;
    std::string name;                  // name in the newer version (older when removed)
    std::vector<std::string> fields;   // channel, controls, engine, group, muted, name, program, role, solo
    std::size_t controlsBefore = 0, controlsAfter = 0;  // controller events (CC, program, bend) on each side
    bool operator==(const TrackChange&) const = default;
};

struct ChordChange {
    Tick start = 0;  // identity
    DiffKind kind = DiffKind::Modified;
    std::vector<std::string> fields;   // bass, duration, pitch_classes, roman, root, symbol
    std::optional<ChordEvent> before, after;
    bool operator==(const ChordChange&) const = default;
};

struct SectionChange {
    int startBar = 0;  // identity
    DiffKind kind = DiffKind::Modified;
    std::vector<std::string> fields;   // bars, energy, label, tension, type
    std::optional<Section> before, after;
    bool operator==(const SectionChange&) const = default;
};

struct ConstraintChange {
    std::string id;
    DiffKind kind = DiffKind::Modified;
    std::vector<std::string> fields;   // hard, kind, owner, rationale, value
    bool operator==(const ConstraintChange&) const = default;
};

enum class LockSubject { Note, Track, Chord, Section, Region };
std::string_view lockSubjectName(LockSubject s);  // note | track | chord | section | region
struct LockChange {
    LockSubject subject = LockSubject::Note;
    std::string identity;  // note/track id, chord start tick, section start bar, region lock entry
    bool before = false, after = false;
    bool operator==(const LockChange&) const = default;
};

struct PlanChange {
    PlanState before = PlanState::None, after = PlanState::None;
    std::optional<std::string> beforeHash, afterHash;  // plan content hashes
    bool detachReasonChanged = false;
    bool operator==(const PlanChange&) const = default;
};

struct VersionDiff {
    std::string fromHash, toHash;  // envelope content hashes
    std::vector<NoteChange> notes;          // by note id
    std::vector<TrackChange> tracks;        // by track id
    std::vector<ChordChange> chords;        // by start tick
    std::vector<SectionChange> sections;    // by start bar
    std::vector<ConstraintChange> constraints;  // by id
    std::vector<LockChange> locks;          // by subject, then identity
    std::optional<PlanChange> plan;
    std::vector<std::string> song;          // changed song settings: key, key_changes, meters, ppq, setting:<name>, tempos, title
    // MG-4161: notes of equal content that have a new number (old number -> new number, by old number); not in `notes`.
    std::vector<std::pair<StableId, StableId>> renumbered;
    bool empty() const;
    std::size_t count(DiffKind k) const;  // notes of that kind
    std::string summary() const;          // plain text with counts per category (screen-reader friendly)
};

// The changed fields of one note, as in NoteChange::fields; `a` in track `trackA`, `b` in track `trackB`.
std::vector<std::string> changedNoteFields(const Note& a, StableId trackA, const Note& b, StableId trackB);

// Pure comparison; never fails. `from` is the older (base) side, `to` the newer side.
VersionDiff diffEnvelopes(const RevisionEnvelope& from, const RevisionEnvelope& to);

// A version named by revision id ("rev_..."), branch name or id (its head) or named version (MG-380), in that order,
// with verified content. Shared by MG-384 merge and MG-386 restore. Errors: ws.diff.unknown, ws.blob.*, ws.envelope.*,
// ws.version.content, ws.store.*.
Result<Snapshot> resolveVersionRef(WorkspaceService& service, std::string_view what);

// Resolves each side with resolveVersionRef, then compares the verified content. Errors: as resolveVersionRef.
Result<VersionDiff> diffVersions(WorkspaceService& service, std::string_view from, std::string_view to);

// MG-1789: per-bar note F1 between two versions. Bars are counted on `to`'s time map for both sides (bar = 1-based bar
// of a note's onset). A note matches by (track id, onset tick, pitch), repeated notes counted (multiset intersection).
// f1 = 2*matched/(fromNotes+toNotes), exactly 1.0 when both are 0. Rows for every bar 1..N, N = max(the bars of `to`
// (its end tick), the last bar holding a note on either side). `from` is the older side: its notes past the end of `to`
// are placed in further bars counted on its own time map (compared against no notes). Pure, deterministic.
struct BarMatch {
    int bar = 0;
    std::size_t fromNotes = 0, toNotes = 0, matched = 0;
    double f1 = 1.0;
    bool operator==(const BarMatch&) const = default;
};
std::vector<BarMatch> barMatches(const Composition& from, const Composition& to);

}  // namespace mg::ws
