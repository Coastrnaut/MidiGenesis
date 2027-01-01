#pragma once
// MG-440 motif lane: occurrences of the song's stored motifs and their exact relation to the stored definition. Qt-free,
// read-only, part of mg_core (module `arrange`). Contract: specs/440-mg-440-motif-lane/contracts/motif-lane.md.
//
// Derived only from what the song stores: Composition::motifs (tonic-relative scale-degree offsets, durations,
// provenance) and Note::motifId tags. Untagged notes are never treated as motif material (no pattern discovery).
// Occurrences are contiguous runs of tagged notes per track and motif (a note continues the run when it starts where
// the previous one ends; a note starting together with the previous one stays in the run and marks it "simultaneous
// notes"), split at the motif length. Relations are compared in scale steps of the key in force at the occurrence; a
// relation is reported only when an exact supported transformation matches, otherwise it is labelled unknown with a
// reason. Building the lane never changes the song.
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"

namespace mg::arrange {

enum class PitchRelation : std::uint8_t { Original, Transposed, Inverted, Retrograde, RetrogradeInversion };
enum class RhythmRelation : std::uint8_t { Same, Augmented, Diminished };
enum class UnknownReason : std::uint8_t { None, MotifNotStored, SimultaneousNotes, OutsideScale, PitchesDoNotMatch, RhythmDoesNotMatch };

std::string_view unknownReasonText(UnknownReason r);  // e.g. "pitches do not match a supported transformation"

struct MotifRelation {
    bool known = false;
    PitchRelation pitch = PitchRelation::Original;
    int steps = 0;                     // transposition in scale steps (octave-free), Transposed only
    RhythmRelation rhythm = RhythmRelation::Same;
    int factor = 1;                    // Augmented / Diminished factor (>= 2)
    bool fragment = false;             // a prefix of the motif
    std::size_t fragmentNotes = 0;
    std::size_t motifNotes = 0;
    UnknownReason reason = UnknownReason::None;
    std::vector<std::string> alsoMatches;  // other pitch relations that fit equally (symmetric motifs)
    std::string label() const;             // "inverted, augmented x2", "fragment (first 3 of 5 notes), original", "unknown: ..."
};

struct MotifOccurrence {
    std::string motifId;
    StableId trackId = 0;
    std::string trackName;
    std::vector<StableId> notes;  // note ids in time order
    Tick begin = 0;               // first onset
    Tick end = 0;                 // latest note end
    MusicalPosition beginPos;
    MusicalPosition endPos;       // position of `end`
    MotifRelation relation;
    std::string description;      // "track 'lead': bar 1 beat 1 to bar 2 beat 1, 4 notes, transposed up 2 steps"
};

struct MotifEntry {
    std::string id;
    bool stored = false;   // false: notes reference an id that is not in Composition::motifs
    std::size_t length = 0;
    Tick totalDuration = 0;
    std::string provenance;  // as stored; empty -> "lineage not stored in the song"
    std::vector<MotifOccurrence> occurrences;  // by begin, then track order
};

struct MotifLane {
    std::string fingerprint;
    std::vector<MotifEntry> motifs;  // stored motifs in song order, then unknown ids sorted
    std::size_t occurrenceCount() const;
    std::string text() const;  // one line per motif and per occurrence; "No stored motifs" / "No motif occurrences"
};

MotifLane buildMotifLane(const Composition& song);

// MG-2502: every theme of the song as checked (its tagged notes were compared with it) or skipped, with the reason. Contract:
// specs/2502-mg-2502-extends-mg-440-motif-lane/contracts/diagnose-motif-check.md. Computed from what the song stores; changes nothing.
struct ThemeCheckEntry {
    std::string id;
    bool stored = false;
    bool checked = false;
    std::size_t occurrences = 0;
    std::size_t known = 0;                                // occurrences with a known relation
    std::map<std::string, std::size_t> unknownByReason;   // unknownReasonText -> count
    std::string skipReason;                               // only when not checked
    bool derived = false;                                 // the stored theme is a transformation of an earlier stored one
    std::string source;                                   // derived: the first such theme
    std::string relation;                                 // derived: MotifRelation::label()
    std::vector<std::string> alsoMatches;                 // derived: later sources that fit too
    std::string lineage;                                  // MotifDef::provenance as stored
};
struct ThemeCheck {
    std::vector<ThemeCheckEntry> entries;  // stored themes in song order, then ids that only notes name, sorted
    std::string note;                      // "No stored motifs" when there are no entries
};
ThemeCheck buildThemeCheck(const Composition& song);

// Relation of occurrence material (absolute scale steps and durations, time order) to a stored motif.
MotifRelation relateToMotif(const MotifDef& motif, const std::vector<int>& steps, const std::vector<Tick>& durations, int scaleSize);

}  // namespace mg::arrange
