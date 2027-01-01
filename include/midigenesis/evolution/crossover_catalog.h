#pragma once
// MG-278 crossover catalog: section, phrase, rhythm, harmonic and motif crossover between two parents with
// alignment (meter check, tonic transposition, track pairing by role, section / bar mapping), repair (clip,
// octave fold, same-pitch overlap, velocity clamp, harmonic and motif scale snapping) and note-level provenance.
// The child is based on parent A: A's identities, form, time map, key and locked material are kept. The round-1
// MG-090 `crossover` is unchanged. Deterministic per random stream state. Pure C++20, no Qt, no network.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/random.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::evo {

inline constexpr const char* kCrossoverCatalogVersion = "mg.crossover.v1";
inline constexpr std::size_t kMaxCrossoverNotes = 200000;

enum class CrossoverKind { Section, Phrase, Rhythm, Harmonic, Motif };
std::string crossoverKindName(CrossoverKind k);
Result<CrossoverKind> crossoverKindFromName(const std::string& name);  // crossover.unknown_kind
const std::vector<CrossoverKind>& crossoverKinds();

struct CrossoverOptions {
    int track = -1;  // A track index for phrase / rhythm / motif; -1 = automatic (seeded among eligible paired tracks)
    // MG-5404 (core/owned_bars.h): 1 = an early first note goes with its own bar, 0 = by its start tick, as in work stored before.
    int earlyNotes = kEarlyNotesRule;
};

struct NoteOrigin {
    StableId childNoteId = 0;
    char parent = 'A';            // 'A' or 'B'
    StableId sourceNoteId = 0;    // A: the same id; B: the B note
    StableId pitchSourceId = 0;   // rhythm: the A note whose pitch is used; otherwise 0
    int transpose = 0;            // semitones applied to the B pitch (B origins)
    Tick shift = 0;               // ticks added to the B onset (B origins)
    bool repaired = false;        // clipped, octave-folded, overlap-shortened, clamped or snapped
};

struct ChordOrigin {
    std::size_t childChordIndex = 0;
    char parent = 'A';
    std::size_t sourceChordIndex = 0;
    int transpose = 0;
};

struct ProvenanceSpan {
    std::string unit;             // "section <label>", "phrase <n>", "bar <n>"
    int startBar = 0, bars = 0;   // child bars
    char parent = 'B';
    std::string parentId;
    int track = -1;               // child track index; -1 = all paired tracks / chords
    int sourceStartBar = 0;       // B bar aligned with startBar
};

struct CrossoverChild {
    Composition child;
    CrossoverKind kind = CrossoverKind::Section;
    std::vector<NoteOrigin> noteOrigins;    // track order, then child note order
    std::vector<ChordOrigin> chordOrigins;  // chord order
    std::vector<ProvenanceSpan> spans;
    std::vector<std::string> repairs;       // human-readable repair notes
    int transpose = 0;                      // tonic alignment B -> A, -6..5
};

// Errors (no child returned): crossover.incompatible, crossover.no_material, crossover.locked,
// crossover.bad_options, crossover.size_limit, crossover.invalid_result (defensive).
Result<CrossoverChild> crossoverWithProvenance(const Composition& a, const std::string& idA, const Composition& b, const std::string& idB,
                                               CrossoverKind kind, RandomStream& rng, const CrossoverOptions& options = {});

}  // namespace mg::evo
