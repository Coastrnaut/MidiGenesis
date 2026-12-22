#pragma once
// MG-3314 edit impact review: what an edit really changed between two versions of a song. Per track, exact counts of
// added, removed and changed notes by field (onset, length, pitch, velocity, articulation, lock) and of controller
// events, so an edit that keeps the note count but swaps velocities is seen; every change outside a declared target
// (tracks and a tick range); every change to a locked unit; and every new unison or octave doubling of another track's
// note. Read-only, deterministic, part of mg_core (no Qt, no network). Contract:
// specs/3314-mg-3314-full-review-group-draft-w3/contracts/edit-impact.md.
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::orch {

struct ImpactTarget {
    std::set<StableId> tracks;  // empty = no target track
    Tick start = 0, end = 0;    // [start, end)
};

struct FieldCounts {
    int onset = 0, length = 0, pitch = 0, velocity = 0, articulation = 0, lock = 0;
    bool operator==(const FieldCounts&) const = default;
};

struct TrackImpact {
    StableId track = 0;
    std::string name;
    int notesAdded = 0, notesRemoved = 0, notesChanged = 0, notesUnchanged = 0;
    FieldCounts fields;
    int controlsAdded = 0, controlsRemoved = 0, controlsChanged = 0;
    bool operator==(const TrackImpact&) const = default;
};

struct ImpactChange {
    std::string track;
    std::string kind;  // note | control
    StableId id = 0;   // note id; 0 for a controller event
    Tick tick = 0;
    std::string what;  // "added", "removed", "changed: pitch, velocity"
    bool locked = false;
    bool operator==(const ImpactChange&) const = default;
};

struct Doubling {
    std::string editedTrack, otherTrack;
    StableId editedNote = 0, otherNote = 0;
    Tick tick = 0;
    int bar = 1, beat = 1;  // 1-based
    int editedPitch = 0, otherPitch = 0;
    bool operator==(const Doubling&) const = default;
};

struct EditImpact {
    std::vector<TrackImpact> tracks;          // after-side order, then tracks only in before
    std::vector<ImpactChange> outsideTarget;  // track order, then tick, then id
    std::vector<ImpactChange> lockChanges;
    std::vector<Doubling> doublings;
    std::string summary() const;
};

// Errors: region.malformed (the before side's region locks cannot be read).
Result<EditImpact> editImpact(const Composition& before, const Composition& after, const ImpactTarget& target);

// The oracle: "" when `r` is the right review, else the first wrong rule: counts, outside_target, locks, doublings.
std::string checkEditImpact(const Composition& before, const Composition& after, const ImpactTarget& target,
                            const EditImpact& r);

}  // namespace mg::orch
