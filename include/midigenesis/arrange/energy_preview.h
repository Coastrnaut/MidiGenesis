#pragma once
// MG-3023: the section energy preview beside the MG-441 energy curve: per section, the curve's target and measured
// energy, the parts entering and leaving (the MG-1467 part rule) and the controller motions inside the section.
// Read-only; the energy curve, its text and every stored song are unchanged; no metric or CHART input changes.
// Contract: specs/3023-mg-3023-cap-arrangement-structure-section-energy-preview-eng/contracts/section-energy-preview.md.
// Kept beside energy_curve.h in its own header so the MG-441 curve files stay unchanged.
// Qt-free, part of mg_core (module `arrange`).
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/arrange/energy_curve.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

struct ControllerMotion {
    std::string part;
    std::string kind;  // cc or pitch_bend
    int number = 0;    // controller number (cc)
    std::string name;  // volume, pan, expression, sustain, modulation, brightness, "cc N" or "pitch bend"
    int first = 0, last = 0, lowest = 0, highest = 0;
    std::string direction;  // up, down or both
};

struct SectionPreviewRow {
    std::size_t index = 0;  // the section's place in Composition::sections; the rows themselves are in start-bar order
    std::string label;
    int startBar = 0, bars = 0;
    double target = 0;
    std::optional<double> measured;
    std::vector<std::string> entering, leaving;
    std::vector<ControllerMotion> motions;
    std::vector<std::string> programChanges;  // "Pad 1 (pad) program 88 -> 89"
};

// Errors pass through from buildEnergyCurve. No declared sections: an empty list.
Result<std::vector<SectionPreviewRow>> sectionEnergyPreview(const Composition& song);
// The same from the curve the energy panel already holds (buildEnergyCurve of this song), so the preview adds only its
// own work to the curve's.
std::vector<SectionPreviewRow> sectionEnergyPreview(const Composition& song, const EnergyCurve& curve);
// One line per section, then indented lists; "no change" for an empty list; "no declared sections" without rows.
std::string sectionEnergyPreviewText(const std::vector<SectionPreviewRow>& rows);

}  // namespace mg::arrange
