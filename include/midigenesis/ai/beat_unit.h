#pragma once
// MG-1408: a tempo written with a note value ("dotted quarter = 60", "a half note at 70 bpm", a note sign = 120).
// Contract: specs/1408-mg-1408-mgl-plan-and-diagnostics-musician-persist-part-3/contracts/beat-unit-tempo.md. The prompt
// reader (ai.h) and the brief reader (composer/brief.h) both call this one function, so they know the same forms.
#include <cstddef>
#include <optional>
#include <string_view>

namespace mg::ai {

struct BeatUnitTempo {
    double bpm = 0;              // quarter notes per minute
    double quartersPerBeat = 1;  // 1.5 for a dotted quarter
    std::size_t end = 0;         // index after the phrase
    bool range = false;          // the number is the middle of a written range
    bool bpmWord = false;        // "bpm" follows the number
};

// The phrase that starts at byte i of `text`; nullopt when none starts there. Not a tempo: "eighth notes at 120 bpm" (a
// rhythm), "second half at 120 bpm" (a part of the song), "half = 16 bars", "half = 50%".
std::optional<BeatUnitTempo> beatUnitTempoAt(std::string_view text, std::size_t i);

}  // namespace mg::ai
