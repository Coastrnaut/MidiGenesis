#pragma once
// MG-2592 (extends MG-620; evaluation: harmony): two descriptive readings beside the chord-fit block of `studio adherence`.
// Chord beat: for each track, the share of chord changes (the start of every chord event after the first whose root or
// pitch classes differ from the previous event's) where a note sounding there (starting at the change, or started before
// it and still sounding) is a chord tone of the new chord; any sounding note that is one counts the change once. Chord
// tones as melodyChordFitByTrack (pitch classes plus root + each planned tension). Section scale: per section (or 8-bar
// window) of sectionCadencesLocalKey, per track the duration share of the notes starting inside it that are in that
// section key's scale. Same tracks and order as melodyChordFitByTrack. Descriptive only; no metric, registry row or CHART
// input changes. Contract: specs/2592-mg-2592-extends-mg-620-harmony-aware-themes/data-model.md. Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kChordBeatNoNote = "no note at any chord change";
inline constexpr const char* kChordBeatNoChordMap = "no chord map";

struct ChordBeatFit {
    std::string track;
    int changes = 0;                     // counted chord changes (a note sounds there)
    std::optional<double> chordTones;    // changes on a chord tone of the new chord / changes; none when 0 changes or no chord map
    std::string reason;                  // "" | kChordBeatNoNote | kChordBeatNoChordMap
};

struct SectionScaleTrack {
    std::string track;
    std::optional<double> inScaleTime;  // none when the track has no note starting in the section
};

struct SectionScaleRow {
    std::string section;
    int firstBar = 1, lastBar = 1;  // 1-based, inclusive
    std::string key;                // "E major"; "" without a key
    std::string keySource;          // declared | key_change | estimated | local_estimate | ""
    std::vector<SectionScaleTrack> tracks;
};

struct ChordBeatAndSectionScale {
    std::vector<ChordBeatFit> tracks;
    std::vector<SectionScaleRow> sections;
};

ChordBeatAndSectionScale chordBeatAndSectionScaleFit(const Composition& c, const HarmonicSettings& s);
// The `sections` array of the chord_fit block (data-model.md field names).
Json sectionScaleJson(const std::vector<SectionScaleRow>& rows);

}  // namespace mg::analysis
