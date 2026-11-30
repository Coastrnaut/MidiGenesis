#pragma once
// MG-227 harmonic progressions: eight harmonization strategies, each defined by a harmonic map (chord spans with
// root, pitch classes and bass) that is rendered as four-voice chords with the MG-226 voice-leading optimiser.
// Pure C++20, deterministic; no Qt.
//
// Provenance: root-motion categories, pedal points, modal mixture, applied dominants and cadence types from
// common-practice harmony pedagogy (e.g. Piston; Aldwell & Schachter; Kostka & Payne; Meeus 2000) and chromatic
// approach chords from arranging practice. Rules, probabilities and voicing choices are original; no progression
// from a specific work is reproduced.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"
#include "midigenesis/generators/voice_leading.h"

namespace mg::gen::prog {

struct HarmonySpan {
    Tick start = 0;
    Tick end = 0;
    std::string roman;        // label, e.g. "V7", "bVI", "V7/V"
    int root = 0;             // pitch class
    std::vector<int> pcs;     // pitch classes, root first
    int bass = 0;             // pitch class: the root, or the pedal
    bool borrowed = false;    // modal interchange
};

// The harmonic map strategy `id` renders. `in.params` must hold every parameter (the registry fills defaults);
// `rng` must be the stream the strategy receives (the registry's substream named by id). Context chords are only read.
Result<std::vector<HarmonySpan>> harmonicMap(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Renders a map as chord notes (velocity 80): four or five voices in root position with minimum total movement
// (seeded first voicing), or with `pedal` one sustained bass note on the first span's bass plus three upper voices.
// `extra` adds voice-leading rules (MG-228 holds a common tone with it). Fails with harmony.infeasible.
Result<std::vector<Note>> renderHarmonicMap(const StrategyInput& in, RandomStream& rng, const std::vector<HarmonySpan>& map, bool pedal,
                                            const voicelead::Objective& extra = {});

// Appends the eight MG-227 strategies (hp_*). Called at the end of registerBuiltinStrategies.
void registerHarmonicProgressionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::prog
