#pragma once
// MG-2303 (extends MG-078): the played-harmony report beside the harmony metrics. One row per bar: the declared chord
// (the chord-track chord sounding at the bar's first tick) and the played chord (the one-triad-per-bar reading of the
// notes, harmonyOverlay of MG-1472); the bars where each changes (compared with the nearest earlier bar that has a chord
// of the same kind), the played transitions in first-appearance order (no self-transitions) and the agreement of the
// declared and played chords on the bars that have both. Chords are compared by root pitch class and triad quality
// (sevenths and tensions dropped). Descriptive, not a quality judgement; no metric value, registry row or CHART input
// changes. Contract: specs/2303-mg-2303-extends-mg-078-harmony-metrics/contracts/harmony-report.md. Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kHarmonyReportSchema = "midigenesis.harmony_report/1";
inline constexpr const char* kHarmonyReportNote = "descriptive; triads read one per bar from the notes; not a quality judgement";

struct HarmonyReportBar {
    int bar = 1;                          // 1-based
    std::optional<std::string> declared;  // "C", "Em", "Bdim", "Caug"; root + quality only
    std::optional<std::string> played;
    std::string state = "unanalysed";     // analysed | no_chord_data | unanalysed
    bool declaredChange = false;
    bool playedChange = false;
};

struct HarmonyTransition {
    std::string from, to;
    int count = 0;
    int firstBar = 1;  // the bar of the first arrival
};

struct HarmonyDisagreement {
    int bar = 1;
    std::string declared, played;
};

struct HarmonyAgreement {
    int comparable = 0;
    int agreeing = 0;
    std::optional<double> share;  // agreeing / comparable; none without a comparable bar
    std::vector<HarmonyDisagreement> disagreements;
};

struct HarmonyReport {
    std::vector<HarmonyReportBar> bars;
    std::vector<int> declaredChanges, playedChanges;
    std::vector<HarmonyTransition> transitions;
    std::optional<HarmonyAgreement> agreement;  // none when the song has no chord track ("no declared chords")
};

HarmonyReport harmonyReport(const Composition& song);
// The `midigenesis.harmony_report/1` document.
Json harmonyReportJson(const HarmonyReport& r);
// Root pitch class + triad quality name of a chord ("C", "Em", "Bdim", "Caug"; a chord without a third and fifth of a
// triad is named by its root alone). Spelled with sharps except Eb, Ab, Bb.
std::string triadName(const ChordEvent& c);

}  // namespace mg::analysis
