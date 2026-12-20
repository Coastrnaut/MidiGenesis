#pragma once
// MG-2029: form inference. The song's form (a letter per unit, such as A A B A) is read from what the units play, not
// from their labels. A unit is a section (label and type ignored) or, in a song without sections, a block of 4 bars.
// Each unit's pitched onsets (drums and percussion excluded) become (slot, pitch) pairs, slots on a grid of an eighth of
// a beat from the unit start. Two units of equal length repeat when, under the best transposition in -12..+12 semitones,
// 2 x matched / (onsets of both) is at least 0.8. A unit with fewer than 4 onsets is never a repeat and never repeated
// (a held pedal is too little evidence). Letters follow first appearance. Read-only, deterministic, Qt-free; adds no
// metric. Contract: specs/2029-mg-2029-evaluation-form-and-tension-system-measure-part-2/contracts/form-inference.md.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr double kFormRepeatSimilarity = 0.8;
inline constexpr int kFormMinOnsets = 4;
inline constexpr int kFormBlockBars = 4;

struct FormUnit {
    int startBar = 0;          // 0-based
    int bars = 0;
    std::string letter;        // "A".."Z", then "A2", "B2", ...
    int repeats = -1;          // index of the earlier unit this one repeats, or -1 (new material)
    int transpose = 0;         // semitones from that unit to this one
    double similarity = 0.0;   // 0 when new
    int onsets = 0;            // pitched onsets in the unit
};

struct FormReading {
    std::vector<FormUnit> units;
    std::string form;   // the letters, joined by spaces
    std::string basis;  // "sections" or "blocks4"
};

FormReading inferForm(const Composition& c);
Json formReadingJson(const FormReading& r);

}  // namespace mg::analysis
