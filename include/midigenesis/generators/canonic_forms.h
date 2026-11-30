#pragma once
// MG-230 canonic and fugal forms: six strategies (delayed canon, interval canon, diminution canon, augmentation
// canon, stretto, subject/countersubject exposition). Each form is a plan of free and copied note events; a
// bounded, seeded depth-first search finds free pitches so that every copy keeps its exact time and scale-step
// relationship and all voices sound well together (diatonic ranges, consonant beats, no collisions, no parallel
// perfect intervals). Pure C++20, deterministic; no Qt.
//
// Provenance: canon, augmentation/diminution canon, stretto and fugal exposition as defined in counterpoint
// pedagogy (Fux 1725 and later textbooks; register source S001). Subjects, rhythms, voice plans, thresholds and
// the search are original; no canon, fugue subject or melody is copied.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::canonic {

inline constexpr int kMinRegister = 24;       // semitones
inline constexpr int kMinBars = 4;
inline constexpr int kMaxAmbitus = 16;        // semitones per voice
inline constexpr long kSearchBound = 20000;   // search nodes per attempt (random restarts beat deep backtracking)
inline constexpr int kAttempts = 48;          // fresh rhythms tried before failing

struct VoiceNote {
    Tick start = 0;
    Tick duration = 0;  // > 0
    int pitch = 60;
    bool operator==(const VoiceNote&) const = default;
};
struct CanonicScore {
    std::vector<std::vector<VoiceNote>> voices;  // voice 1 (leader) first; each monophonic, in time order
};

// The voices strategy `id` renders, from the same stream the strategy receives (the registry's substream).
Result<CanonicScore> canonicVoices(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-230 strategies (cnf_*). Called at the end of registerBuiltinStrategies.
void registerCanonicFormStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::canonic
