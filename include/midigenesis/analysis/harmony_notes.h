#pragma once
// MG-3320 (full-review group DRAFT-03a): the whole song's chord map judged from the rendered notes only. Per bar, the chord the
// pitched notes make (MG-3833 soundingChord; drums and channel-10 tracks are not judged), the declared chord sounding at the
// bar's first tick beside it, and whether they agree; and every pitched note whose pitch class is not a tone of the heard chord
// of the bar it starts in, located by track, bar and beat. The declared chords, the plan and the section names are never read for
// the heard chord. Qt-free. Contract: specs/3320-mg-3320-full-review-group-draft-03a/contracts/harmony-notes.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kHarmonyNotesSchema = "mg.studio.harmony_notes/1";

struct BarHarmony {
    int bar = 1;  // from 1
    Tick start = 0;
    std::optional<ChordEvent> heard;     // from the notes only; none when no known chord fits or nothing pitched sounds
    std::vector<int> sounding;           // pitch classes that sound at all in the bar, ascending
    std::optional<ChordEvent> declared;  // the song's chord sounding at the bar's first tick
    std::string agreement;               // "agree" (same root and pitch-class set), "differ" or "unknown"
};

struct NonChordTone {
    std::string track;
    int trackIndex = 0;
    int bar = 1;    // from 1, the bar the note starts in
    int beat = 1;   // from 1, in that bar's metre
    Tick offset = 0;  // ticks after the beat
    int pitch = 0;
    Tick start = 0;
};

struct HarmonyMap {
    std::vector<BarHarmony> bars;
    std::vector<NonChordTone> nonChordTones;  // by start, then track index, then pitch
    int heard = 0, agree = 0, differ = 0, unknown = 0;
};

// Fails with theory.harmony_notes.too_long for a song of more than kEstimateMaxBars bars. A song without notes gives an empty map.
Result<HarmonyMap> harmonyFromNotes(const Composition& song);
Json harmonyMapJson(const HarmonyMap& m);
std::string harmonyMapText(const HarmonyMap& m);

}  // namespace mg::analysis
