#pragma once
// Section values of a metric (MG-1385). Contract: specs/1385-mg-1385-a-b-player-musician-measure/contracts/. A section
// is cut out into a small song of its own (its notes, tempos, time signatures, keys and chords, starting at bar 1) and
// measured with the unchanged registry computations, so a section's value comes from that section's music only. A
// section without notes, or a value the registry can't give, stays unmeasured with its reason in words, never zero.
// Pure; nothing is stored. Part of mg_core: no Qt, no network.
#include <map>
#include <string>

#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kNoNotesInSection = "no notes in this section";

struct SectionValue {
    bool measured = false;
    double raw = 0.0;         // registry units; only when measured
    double value = 0.0;       // normalized 0..1; only when measured
    double confidence = 0.0;  // only when measured
    std::string reason;       // always set when not measured
    bool operator==(const SectionValue&) const = default;
};

// The notes that start in the section's bars (clipped at its end) as a song of `section.bars` bars; tracks, settings and
// metadata stay. `section` needs startBar >= 0 and bars >= 1.
Composition sectionCut(const Composition& song, const Section& section);

// Every symbolic metric of the section by metric id. A section without notes gives kNoNotesInSection for all of them.
std::map<std::string, SectionValue> measureSection(const Composition& song, const Section& section);

}  // namespace mg::analysis
