#pragma once
// Internal (not installed) hooks through which metric families added after the baseline register their
// specs and computations. Each family appends in a fixed order so registry order is stable.
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis::detail {

// Shared helpers for extended families.
double clamp01(double x);
double confidenceFor(std::size_t n, double full);
MetricValue knownValue(const MetricSpec& s, double raw, double normalized, double confidence, std::string explanation);
MetricValue unknownValue(const MetricSpec& s, const std::string& why);

bool isPitched(const Track& t);                       // not Drums / Percussion
std::vector<Note> skylineLine(const Track& t);        // top note per onset, onset order
bool onStrongBeat(const TimeMap& tm, Tick start);    // the bar start, and beat 3 of a bar of 4 (MG-3380 shares it)
double entropyBits(const std::map<int, double>& h);   // -sum p log2 p over positive bins
double conditionalEntropyBits(const std::vector<std::pair<int, int>>& pairs);  // H(next | prev)
double jensenShannonBits(const std::map<int, double>& p, const std::map<int, double>& q);  // 0..1

// MG-712 (R6-138): relation declarations of one metric id, key order (src/analysis/metric_relations_data.cpp).
std::vector<MetricRelation> metricRelationsFor(const std::string& id);

// MG-258 pitch family
std::vector<MetricSpec> pitchSpecs();
std::vector<MetricValue> computePitchMetrics(const Composition& c);

// MG-259 interval family. Melody line = analysis::melodyNotes (MG-617): all Lead-role tracks merged, else all non-bass
// theme tracks, else the non-empty pitched track with the highest mean pitch (first on ties); highest note per onset.
std::vector<Note> melodyLineOf(const Composition& c);
std::size_t longestNonOverlappingRepeat(const std::vector<int>& s);
std::vector<MetricSpec> intervalSpecs();
std::vector<MetricValue> computeIntervalMetrics(const Composition& c);

// MG-260 harmony.ext family
std::vector<MetricSpec> harmonicSpecs();
std::vector<MetricValue> computeHarmonicMetrics(const Composition& c, const HarmonicSettings& s);

// MG-261 voice family. Sonority stream: sorted distinct pitches of pitched notes sounding (start <= t < end)
// at every distinct onset t of a pitched note with positive duration, over all non-drum tracks.
struct Sonority { Tick tick; std::vector<int> pitches; };
std::vector<Sonority> sonorityStream(const Composition& c);
// Helpers of the voice family shared with the MG-742 metric reading (bodies unchanged from MG-261).
std::vector<std::vector<int>> soundingAt(const std::vector<Tick>& onsets, std::vector<const Note*> notes);
std::vector<const Note*> pitchedNotes(const Track& t);
std::vector<Tick> pitchedOnsets(const Composition& c);
const ChordEvent* chordSoundingAt(const Composition& c, Tick t);
std::vector<MetricSpec> voiceSpecs();
std::vector<MetricValue> computeVoiceMetrics(const Composition& c);

// MG-262 tension family
std::vector<MetricSpec> tensionSpecs();
std::vector<MetricValue> computeTensionMetrics(const Composition& c);

// MG-263 rhythm.ext family
std::vector<MetricSpec> rhythmSpecs();
std::vector<MetricValue> computeRhythmMetrics(const Composition& c, const RhythmSettings& s);

// MG-263 sixteenth grid (shared with MG-264): bars from the meter map, optional deswing, floor(x + 0.5).
struct GridBar { Tick start; int num; int den; };
struct SixteenthGrid {
    double unit = 120.0;  // ticks per sixteenth
    int ppq = 480;
    double swing = 0.5;
    std::vector<GridBar> bars;
    std::size_t barIndex(Tick t) const;
    long long slotOf(Tick tick) const;                    // global sixteenth index of an onset tick
    std::pair<std::size_t, int> where(long long g) const;  // bar index, slot in bar
    int slotsIn(std::size_t bar) const;
    int level(long long g) const;                         // metrical level (0 = bar start)
};
SixteenthGrid makeSixteenthGrid(const Composition& c, const RhythmSettings& s);

// MG-264 groove family
std::vector<MetricSpec> grooveSpecs();
std::vector<MetricValue> computeGrooveMetrics(const Composition& c, const RhythmSettings& s);

// MG-265 texture family
std::vector<MetricSpec> textureSpecs();
std::vector<MetricValue> computeTextureMetrics(const Composition& c);

// MG-266 form family
std::vector<MetricSpec> formSpecs();
std::vector<MetricValue> computeFormMetrics(const Composition& c);

// MG-267 development family
std::vector<MetricSpec> developmentSpecs();
std::vector<MetricValue> computeDevelopmentMetrics(const Composition& c);

// MG-266 phrase rule (shared with MG-268): melody-line phrases split by rests of at least one beat.
std::vector<std::vector<Note>> melodyPhrases(const Composition& c);

// MG-268 expressive family
std::vector<MetricSpec> expressiveSpecs();
std::vector<MetricValue> computeExpressiveMetrics(const Composition& c);

// MG-269 audio family (renders the composition preview)
std::vector<MetricSpec> audioSpecs();
std::vector<MetricValue> computeAudioMetrics(const Composition& c);

// MG-623 song family
std::vector<MetricSpec> songSpecs();
std::vector<MetricValue> computeSongMetrics(const Composition& c);

// MG-756 seam family (src/analysis/metric_seam.cpp; frozen contract docs/lab/engineering/rounds/round6/contracts/seam-metrics.md)
std::vector<MetricSpec> seamSpecs();
std::vector<MetricValue> computeSeamMetrics(const Composition& c);

// MG-272: values of one round-2 family exactly as computeExtendedMetrics computes them (audio not dispatched;
// empty for unknown family names).
std::vector<MetricValue> computeFamilyMetrics(const Composition& c, const std::string& family);

}  // namespace mg::analysis::detail
