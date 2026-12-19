#pragma once
// MG-1472 harmony overlay view model (and the carried MG-1470 AC-1 passage states). One row per bar: the authored chords
// of the chord track and, apart from them, the chord the existing one-triad-per-bar analysis reads from the notes in the
// key in force there. Only chooseAnalysedChord writes to the song. Labels carry an authored/inferred mark; a spelling
// explanation names the key-signature and scale-degree rules and the chosen spelling; the tooltip is the registry card
// text of harmony.chord_tone_ratio, unchanged. Qt-free, deterministic.
// Contract: specs/1472-mg-1472-evaluation-harmony-musician-present/contracts/harmony-overlay.md
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

enum class BarHarmonyState { Analysed, NoChordData, Unanalysed };
enum class LabelMark { Authored, Inferred };

struct OverlayBar {
    int bar = 1;                            // 1-based
    std::vector<ChordEvent> authored;       // chord-track chords starting in this bar, unchanged
    std::optional<ChordEvent> analysed;     // present iff state == Analysed; spans the bar, estimated = true
    BarHarmonyState state = BarHarmonyState::Unanalysed;
};

struct HarmonyOverlay {
    std::vector<OverlayBar> bars;           // one per song bar, in order
};

struct HarmonyPassage {
    BarHarmonyState state = BarHarmonyState::Unanalysed;
    int firstBar = 1;                       // 1-based: the bar to jump to
    int bars = 0;
    bool operator==(const HarmonyPassage&) const = default;
};

struct SpellingExplanation {
    std::string keySignature;  // spelling by the key's sharp/flat preference
    std::string scaleDegree;   // spelling by the roman numeral's degree letter, "none" without a roman numeral
    bool conflict = false;
    std::string chosen;
    std::string rule;          // "scale degree" | "key signature"
    std::string text;          // "key signature: <a>; scale degree: <b>; chosen <c> (<rule>)" or "rules agree: <c>"
};

// Analyses bars [firstBar, firstBar + bars) (0-based; bars < 0: to the end of the song); other bars are Unanalysed.
HarmonyOverlay harmonyOverlay(const Composition& song, int firstBar = 0, int bars = -1);
// Replaces the chord-track chords starting in `bar` (1-based) by the overlay's analysed chord of that bar.
// Errors: harmony.bad_bar (no such row), harmony.no_analysis (the row has no analysed chord). Nothing changes on error.
Status chooseAnalysedChord(Composition& song, const HarmonyOverlay& overlay, int bar);
LabelMark labelMark(const ChordEvent& chord);  // estimated -> Inferred, else Authored
std::string labelMarkName(LabelMark m);        // "authored" | "inferred"
SpellingExplanation explainSpelling(const ChordEvent& chord, const KeySignature& key);
std::string harmonyTooltip();                  // the registry card text of harmony.chord_tone_ratio ("" if absent)
std::vector<HarmonyPassage> harmonyPassages(const HarmonyOverlay& overlay);
std::string harmonyStateName(BarHarmonyState s);  // "analysed" | "no chord data" | "unanalysed"
std::string harmonyPassageText(const std::vector<HarmonyPassage>& passages);  // "<state>: bar <first> (<n> bars)" lines

}  // namespace mg::analysis
