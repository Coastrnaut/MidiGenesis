#pragma once
// MG-1679 (CAP-0242 AC-2): an offline candidate that raises one section's measured energy toward its target. Only
// notes that start inside the section's bars, on unlocked tracks, unlocked and outside every note region lock, change:
// their velocities are scaled by one common factor first (capped at 127), then, when that is not enough, notes at least
// an eighth note long are split into two halves (longest first). No bar is raised above the song's busiest bar, so the
// relative scale and every other section's measured value stay the same. Deterministic, no provider. Qt-free (mg_core).
// Contract: specs/1679-mg-1679-studio-window-musician-interact-part-3-of-3-part-2/contracts/energy-candidate.md.
#include <cstddef>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

struct EnergyCandidate {
    std::size_t section = 0;
    std::string label;
    int startBar = 0, endBar = 0;  // half-open
    double before = 0.0, after = 0.0, target = 0.0;  // measured section energy on the song's 0..1 scale
    double velocityFactor = 1.0;
    int splits = 0;
    Composition song;          // the candidate
    std::string fingerprint;   // of the song it was made from
};

// Errors: energy.bad_section, energy.locked (section locked, or the candidate would change locked material),
// energy.not_above, energy.no_material, energy.no_headroom; region.malformed passes through.
Result<EnergyCandidate> makeEnergyCandidate(const Composition& song, std::size_t section, double target);

}  // namespace mg::arrange
