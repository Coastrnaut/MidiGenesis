#pragma once
// MG-1982: flags for a song that is valid but holds no notes, holds a section without notes, or repeats one pitch class on
// every pitched track. They follow from the notes alone. A flagged song stays accepted and stored; it is only counted
// apart from successes. A song without flags is not a good song for that reason: the flags do not find every poor result.
// One more flag is a hint and changes no count: a tuned drum that sounds on the bass note or one of its harmonics.
// Read-only, deterministic, offline, Qt-free. Contract: specs/1982-mg-1982-mgl-plan-and-diagnostics-system-present/contracts/flags.md.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::mgl {

inline constexpr const char* kFlagNoNotes = "song.no_notes";
inline constexpr const char* kFlagEmptySection = "song.empty_section";
inline constexpr const char* kFlagOnePitchClass = "song.one_pitch_class";
inline constexpr const char* kFlagDrumOnBass = "song.pitched_drum_on_bass";
// MG-1966: a hint, changes no count: an aligned span of 8 full bars (bars 1-8, 9-16, ... of the bar map, a pickup bar
// excluded) in which no note of any track starts. Held notes do not count.
inline constexpr const char* kFlagSilentSpan = "song.silent_span";
inline constexpr int kSilentSpanBars = 8;
inline constexpr std::size_t kMaxFlagsPerCode = 32;

struct SongFlag {
    std::string code;
    bool countsApart = false;  // true: not counted with the successes
    std::string message;       // the reason in plain words
    std::string section;       // empty when the flag is about the whole song
    std::string track;
    int bar = 0;               // from 1; 0 = no single bar
    bool operator==(const SongFlag&) const = default;
};

std::vector<SongFlag> songFlags(const Composition& song);

bool countsApart(const std::vector<SongFlag>& flags);          // any flag that leaves the success count
std::string songFlagsText(const std::vector<SongFlag>& flags);  // "CODE: message; CODE: message"
Json songFlagsJson(const std::vector<SongFlag>& flags);        // [{code, counts_apart, message, section?, track?, bar?}]
std::vector<SongFlag> songFlagsFromJson(const Json& list);     // an absent or damaged list reads as no flags

// The output schema of `flags`, shared by the AI tools.
const char* songFlagsSchema();

}  // namespace mg::mgl
