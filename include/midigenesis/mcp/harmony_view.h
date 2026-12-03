// MG-627: roman numeral view of a chord event for MCP score.harmony. Toolservice layer: no Qt, no I/O.
#pragma once

#include <string>

#include "midigenesis/core/score.h"

namespace mg::mcp {

struct RomanView {
    std::string roman;   // the stored numeral, a derived numeral, or "" when none can be named
    std::string source;  // "score" (stored), "derived" (from the key in force at the chord) or "none"
};

// Key in force at the chord: the last key change whose bar is at or before the chord's bar, else the score key.
// Derivation: chord quality from the symbol (or the pitch classes), scale degree of the root in the key's scale (a
// root one semitone off a degree gets a b/# prefix), upper case for major-family and lower case for minor/diminished
// qualities, the quality suffix kept ("m7" -> "ii7", "dim" -> "viio"). Inversions are not shown.
RomanView romanNumeralOf(const Composition& c, const ChordEvent& chord);

}  // namespace mg::mcp
