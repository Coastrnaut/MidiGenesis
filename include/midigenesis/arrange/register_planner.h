#pragma once
// MG-638 whole-mix register planner, score part (Qt-free, module `arrange`; research EP-17).
// Contract: specs/638-mg-638-whole-mix-register-planner/contracts/register-planner.md.
//
// - registerCollisions(): the product metric arrangement.register_collisions (src/analysis/analysis.cpp) recomputed
//   with per-pair detail: a note of a pitched track collides when it overlaps in time a note of another pitched track
//   within 2 semitones; rate = colliding notes / pitched notes.
// - planScoreRegisters(): a proposal of whole-octave shifts per pitched track that strictly lowers the colliding-note
//   count, keeping every shifted note inside the track's gate range (theory::instrumentForTrack, MG-618), every moved
//   track's median inside its roleWindow(), the bass lowest, and locked tracks / tracks with locked notes unshifted. Nothing is applied: applyScoreRegisterPlan()
//   returns a new composition and the caller decides (the studio commits it only on the person's approval).
// Pure and deterministic; no Qt, no I/O, no network.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

struct RegisterBand {
    int low = 0, high = -1;  // inclusive MIDI pitches
    bool valid() const { return low <= high; }
    bool operator==(const RegisterBand&) const = default;
};
std::string bandText(const RegisterBand& b);  // "C3..G4" (sharps); "" when invalid

// Whole-mix lanes from the lab layouts (docs/lab/songwriter-guide.md, songs2/NOTES.md): low E1..A2, mid G2..G4,
// melody C4..C6, high G5..A6.
struct RegisterLane {
    std::string id;  // low | mid | melody | high
    RegisterBand band;
};
const std::vector<RegisterLane>& registerLanes();
const RegisterLane& lane(const std::string& id);  // unknown id -> mid
const RegisterLane& laneForRole(TrackRole role);  // Bass low; Lead/Winds/Brass melody; Arpeggio high; others mid

// Where a role's median pitch may sit after an octave move (musical guard so a move that only dodges collisions does
// not put keys under the bass or a lead in the whistle register): Bass E1..E3, Lead/Winds/Brass G3..A5,
// Piano/Chords/Guitar/Other A2..G5, Pad/Strings A2..G6, Arpeggio E3..G6.
RegisterBand roleWindow(TrackRole role);

bool isPitchedTrack(const Track& t);  // same rule as the analysis metric: not Drums/Percussion role

struct PairCollision {
    std::size_t a = 0, b = 0;      // track indices into Composition::tracks, a < b
    std::size_t notesAinB = 0;     // notes of a colliding with b
    std::size_t notesBinA = 0;     // notes of b colliding with a
    std::size_t total() const { return notesAinB + notesBinA; }
};
struct CollisionStats {
    std::size_t pitchedNotes = 0;
    std::size_t collidingNotes = 0;
    double rate = 0.0;  // 0 when there are no pitched notes
    std::vector<PairCollision> pairs;  // pairs with at least one colliding note, by (a, b)
};
CollisionStats registerCollisions(const Composition& c);

inline constexpr std::size_t kMaxOverlapFlags = 64;
struct OverlapFlag {
    std::string a, b;
    RegisterBand bandA, bandB;
    int overlapSemitones = 0;           // max(0, min(high) - max(low))
    std::vector<std::string> sections;  // shared sections (plan) or sections where both sound (score)
    std::size_t collidingNotes = 0;     // both directions
    std::string hint;
};

struct ScoreTrackPlan {
    std::size_t track = 0;
    std::string name;
    TrackRole role = TrackRole::Other;
    std::string lane;
    RegisterBand laneBand, current, suggested;
    int shift = 0;  // semitones, multiple of 12 in [-24, 24]
    bool fixed = false;
    std::string fixedReason;  // "track locked" | "has locked notes" | ""
    std::string reason;
};

struct ScorePlanOptions {
    bool respectLocks = true;
    int maxPasses = 4;
};

struct ScoreRegisterPlan {
    std::vector<ScoreTrackPlan> tracks;  // pitched tracks with notes, in score order
    CollisionStats before, after;
    std::vector<OverlapFlag> overlapsBefore, overlapsAfter;
    bool changed = false;  // some shift != 0 and after.collidingNotes < before.collidingNotes
};

ScoreRegisterPlan planScoreRegisters(const Composition& c, const ScorePlanOptions& options = {});
// A copy of `c` with each planned shift applied to its track's notes (ids, timing, velocities unchanged).
Composition applyScoreRegisterPlan(const Composition& c, const ScoreRegisterPlan& plan);
// Overlap flags of a composition (pairs with colliding notes, most first, at most kMaxOverlapFlags).
std::vector<OverlapFlag> scoreOverlaps(const Composition& c, const CollisionStats& stats);
Json scoreRegisterPlanJson(const ScoreRegisterPlan& plan);
Json overlapJson(const OverlapFlag& f);

}  // namespace mg::arrange
