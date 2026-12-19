#pragma once
// MG-1524 text notation: the song as an ABC tune (score.abc) and a LilyPond score (score.ly), for the bundle export's
// --text-notation. Contract: specs/1524-mg-1524-exported-midi-or-package-musician-create-part-2--part-3/contracts/text-notation.md.
//
// Both files carry pitches and rhythm only: every pitched part, split into voices that play one note at a time (overlapping
// notes go to further voices, so no note is shortened), on a sixteenth grid, split and tied at bar lines, with the metre
// and tempo changes at the bars where they apply and the song's first key. Drum parts (channel 10, role drums or
// percussion) are left out. Pure C++20 (mg_core): no Qt, no clock, no paths in the text.
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::exporter {

struct TextNotation {
    std::string abc;          // score.abc
    std::string ly;           // score.ly
    int voices = 0;           // voices written (each part has one or more)
    int movedToGrid = 0;      // notes whose start or end moved to the sixteenth grid, plus tempo changes moved to a bar start
    int drumsLeftOut = 0;     // drum parts with notes that were left out
    bool keyChanged = false;  // the song's scale is not major, minor or a church mode and was written as major or minor
};

// Errors: notation.empty (no pitched notes), notation.meter (a bar that is not a whole number of sixteenths).
Result<TextNotation> toTextNotation(const Composition& c);

}  // namespace mg::exporter
