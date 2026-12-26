#pragma once
// Where the notes of a THEME or PHRASE fall in a section (MG-4024): repeated from the section start to its end, as the compiler
// places them. Shared by the plan lint and the place of a warning. Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

struct ThemeTile {
    Tick start = 0;
    Tick length = 0;           // as placed; not cut at the section end
    int pitch = 60;            // as written, before any FOLLOW or KEY_CHANGE
    std::size_t item = 0;      // index of the note in the theme's notes and rests
    std::size_t statement = 0;  // 0 = the first time in the section
    bool asWritten = true;     // false in a statement whose rhythm DEVELOPMENT changed
};

// The notes of `notes` (the resolved theme or phrase `theme`) in one section, in order of time. nullopt when a length is not a
// whole number of ticks (the compiler reports it). `development`: the theme's DEVELOPMENT when its changed statements are to be
// counted too, else null (every statement as written).
std::optional<std::vector<ThemeTile>> tileTheme(const Document& doc, const MotifResolution& motifs, const std::string& theme,
                                                const std::vector<MotifNote>& notes, const ArrangementSection& section, const MusicalTimeline& tl,
                                                const std::string* development = nullptr, const KeySignature& key = {});

}  // namespace mg::mgl
