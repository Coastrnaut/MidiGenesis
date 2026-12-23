#pragma once
// MG-3756: the section-to-section contrast readout (specs/3756-mg-3756-energy-drives-arrangement). Report only: no CHART term or metric
// reads it (mgl.arrange.contrast_guard). Part of mg_core: no Qt, no I/O, deterministic.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

struct TrackContrast {
    std::string name, role;
    std::size_t onsets = 0;        // distinct note starts in the section
    double onsetsPerBeat = 0.0;    // per quarter-note beat
    double meanVelocity = 0.0;     // 0 when the track does not play
    int low = -1, high = -1;       // pitch range; -1 when the track does not play
    bool plays = false;
};

struct SectionContrast {
    std::string name;
    std::optional<double> energy;  // the section's stated ENERGY (start value)
    std::size_t playing = 0;       // tracks that play
    std::vector<TrackContrast> tracks;
};

struct ContrastPair {
    SectionContrast from, to;
    // The stated energies differ by at least 0.25 but no track's onsets per beat, pitch span or playing state, nor the playing count,
    // differs by at least 10 percent: the sections differ only in loudness.
    bool belowIntent = false;
};

struct ContrastReport {
    std::uint64_t seed = 1;
    std::vector<ContrastPair> pairs;  // neighbouring sections in order
    std::vector<Diagnostic> diagnostics;  // the compile's, when it failed
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: the measured notes that another engine wrote
    bool ok = false;
};

ContrastReport sectionContrast(const Document& doc, std::uint64_t seed = 1);
std::string contrastText(const ContrastReport& r);
Json contrastJson(const ContrastReport& r);

}  // namespace mg::mgl
