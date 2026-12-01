#pragma once
// MG-529: words for track colours and spoken track descriptions, so colour is never the only cue (WCAG 1.4.1).
// Qt-free, part of mg_core. Colour words are approximate (hue family plus light/dark from HSL lightness); the track
// number label and the fill pattern stay the exact identity cues.
#include <string>
#include <string_view>

#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/palette.h"

namespace mg::roll {

// "red", "orange", "yellow", "green", "teal", "cyan", "blue", "purple", "fuchsia", "pink", "brown", "grey", "black",
// "white", optionally prefixed by "light " or "dark ".
std::string colorWords(Rgba c);
std::string_view patternName(FillPattern p);  // "solid", "diagonal", "dots", "cross-hatch"

struct TrackStates {
    bool muted = false;
    bool solo = false;
    bool locked = false;
};
// "Track <label>[, <name>], colour <words>, <pattern> pattern[, role <role>][, muted][, soloed][, locked]"
std::string trackDescription(const TrackStyle& style, std::string_view trackName, std::string_view role, TrackStates states);

}  // namespace mg::roll
