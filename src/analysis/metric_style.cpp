// MG-261 style-aware interpretation (extended by later families). Advisory, uncalibrated ranges on the
// normalized value per style and metric; they document convention, never quality, and never change values.
// Calibration against corpora is MG-273. Rationale strings cite the register where a convention is sourced.
#include <algorithm>
#include <set>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

namespace {
std::vector<StyleTarget> buildVoice() {
    const std::string cp = "common_practice", pr = "pop_rock", el = "electronic";
    const std::string huron = "part-writing convention (Huron 2001, register S002)";
    return {
        // MG-261 voice family
        {cp, "voice.assignment_cost", 0.0, 0.4, "efficient voice leading between successive chords (Tymoczko 2006, S014): up to about 5 semitones per change"},
        {pr, "voice.assignment_cost", 0.0, 0.5, "block-chord and riff voicings tolerate larger displacement"},
        {el, "voice.assignment_cost", 0.0, 0.6, "pads, stabs and planed chords may jump freely"},
        {cp, "voice.outer_contrary_motion", 0.3, 0.7, "outer voices favour contrary motion; " + huron},
        {pr, "voice.outer_contrary_motion", 0.1, 0.6, "bass often doubles or follows the chord root; contrary motion optional"},
        {el, "voice.outer_contrary_motion", 0.0, 0.6, "parallel planing common; no contrary-motion convention"},
        {cp, "voice.crossing_rate", 0.0, 0.05, "parts rarely cross; " + huron},
        {pr, "voice.crossing_rate", 0.0, 0.3, "melody may dip below accompaniment voicings"},
        {el, "voice.crossing_rate", 0.0, 0.5, "layered parts overlap in register by design"},
        {cp, "voice.spacing_wide_rate", 0.0, 0.1, "upper voices within an octave of each other; " + huron},
        {pr, "voice.spacing_wide_rate", 0.0, 0.5, "open voicings and melody far above the comp are common"},
        {el, "voice.spacing_wide_rate", 0.0, 0.7, "wide pads and lead/bass separation are common"},
        {cp, "voice.unresolved_tendency", 0.0, 0.2, "leading tones and chordal sevenths normally resolve; " + huron},
        {pr, "voice.unresolved_tendency", 0.0, 0.7, "leading tones often left hanging (mixolydian/ostinato practice)"},
        {el, "voice.unresolved_tendency", 0.0, 1.0, "no tendency-tone resolution convention"},
        {cp, "voice.parallel_perfect_rate", 0.0, 0.02, "parallel fifths and octaves avoided; " + huron},
        {pr, "voice.parallel_perfect_rate", 0.0, 0.6, "power chords and doubled riffs move in parallel fifths/octaves"},
        {el, "voice.parallel_perfect_rate", 0.0, 1.0, "parallel stacks and octave doubling are idiomatic"},
    };
}
std::vector<StyleTarget> buildTargets() {
    // MG-264 genre-conditioned groove targets: documented conventions, uncalibrated until MG-273; interpretation
    // only, never a groove or pleasure claim (groove responses are style dependent, Witek et al. 2014, S020).
    const std::string ho = "house", fu = "funk", ro = "rock", hh = "hiphop";
    const std::string u = "uncalibrated convention: ";
    std::vector<StyleTarget> groove = {
        {ho, "groove.kick_bass_alignment", 0.5, 1.0, u + "four-on-the-floor kick with bass locked to or answering it"},
        {fu, "groove.kick_bass_alignment", 0.3, 0.8, u + "bass interlocks with the kick, often between kicks"},
        {ro, "groove.kick_bass_alignment", 0.5, 0.95, u + "bass commonly doubles the kick pattern"},
        {hh, "groove.kick_bass_alignment", 0.4, 0.9, u + "bass follows the kick with occasional offsets"},
        {ho, "groove.complementary_coverage", 0.3, 0.8, u + "hats and percussion fill the off-beats"},
        {fu, "groove.complementary_coverage", 0.4, 0.9, u + "interlocking parts cover the sixteenth grid"},
        {ro, "groove.complementary_coverage", 0.2, 0.7, u + "parts often reinforce the same backbeat positions"},
        {hh, "groove.complementary_coverage", 0.2, 0.7, u + "sparse layers leave space"},
        {ho, "groove.accent_agreement", 0.6, 1.0, u + "parts share the downbeat/backbeat accent profile"},
        {fu, "groove.accent_agreement", 0.4, 0.8, u + "parts accent different positions (call and response)"},
        {ro, "groove.accent_agreement", 0.6, 1.0, u + "ensemble accents align on the backbeat"},
        {hh, "groove.accent_agreement", 0.5, 0.9, u + "loop-based parts mostly share accents"},
        {ho, "groove.onset_collision_density", 0.3, 0.8, u + "kick, hat and bass stack on the grid"},
        {fu, "groove.onset_collision_density", 0.1, 0.5, u + "parts avoid each other's onsets"},
        {ro, "groove.onset_collision_density", 0.3, 0.8, u + "ensemble hits together"},
        {hh, "groove.onset_collision_density", 0.2, 0.6, u + "moderate stacking around kick and snare"},
        {ho, "groove.timing_deviation", 0.0, 0.2, u + "quantized programming, offsets under about 6 ms"},
        {fu, "groove.timing_deviation", 0.05, 0.5, u + "small push/pull between players"},
        {ro, "groove.timing_deviation", 0.0, 0.4, u + "live-band spread"},
        {hh, "groove.timing_deviation", 0.1, 0.7, u + "laid-back, behind-the-beat placement"},
    };
    // MG-265 texture: thick or thin, silent or continuous, layered or constant are all stylistic choices; these
    // rows document common conventions only (uncalibrated until MG-273), never a preference for higher values.
    const std::string cp = "common_practice", pr = "pop_rock", el = "electronic";
    std::vector<StyleTarget> texture = {
        {cp, "texture.polyphony_mean", 2.0 / 7, 4.0 / 7, u + "three to five sounding pitches in chorale and keyboard textures"},
        {pr, "texture.polyphony_mean", 1.0 / 7, 4.0 / 7, u + "melody over a few chord tones; power chords are thin"},
        {el, "texture.polyphony_mean", 0.0, 5.0 / 7, u + "from a single acid line to wide stacked pads"},
        {cp, "texture.empty_beat_rate", 0.0, 0.15, u + "rests mostly at phrase ends"},
        {pr, "texture.empty_beat_rate", 0.0, 0.1, u + "continuous band texture; stops are short breaks"},
        {el, "texture.empty_beat_rate", 0.0, 0.3, u + "breakdowns and drops may leave whole bars silent"},
        {cp, "texture.sustained_overlap", 0.2, 0.8, u + "suspensions and held bass notes under moving voices"},
        {pr, "texture.sustained_overlap", 0.2, 0.9, u + "held chords under the vocal line"},
        {el, "texture.sustained_overlap", 0.0, 1.0, u + "from staccato sequences to drones"},
        {cp, "texture.active_track_variance", 0.0, 0.25, u + "ensemble parts mostly play throughout"},
        {pr, "texture.active_track_variance", 0.0, 0.3, u + "instruments drop in and out between sections"},
        {el, "texture.active_track_variance", 0.05, 0.6, u + "layer-by-layer build-ups and breakdowns"},
    };
    std::vector<StyleTarget> all = buildVoice();
    all.insert(all.end(), groove.begin(), groove.end());
    all.insert(all.end(), texture.begin(), texture.end());
    return all;
}
}  // namespace

const std::vector<StyleTarget>& styleTargets() {
    static const std::vector<StyleTarget> t = buildTargets();
    return t;
}

std::vector<std::string> styleNames() {
    std::set<std::string> s;
    for (const auto& t : styleTargets()) s.insert(t.style);
    return {s.begin(), s.end()};
}

std::optional<StyleTarget> findStyleTarget(const std::string& style, const std::string& metricId) {
    for (const auto& t : styleTargets())
        if (t.style == style && t.metricId == metricId) return t;
    return std::nullopt;
}

std::string targetFitName(TargetFit f) {
    switch (f) {
        case TargetFit::Below: return "below";
        case TargetFit::Within: return "within";
        case TargetFit::Above: return "above";
        case TargetFit::Unknown: break;
    }
    return "unknown";
}

TargetFit interpretMetric(const MetricValue& v, const std::string& style) {
    if (v.unknown) return TargetFit::Unknown;
    const MetricSpec* spec = findMetricSpec(v.id);
    if (!spec) return TargetFit::Unknown;
    double lo = spec->targetLow, hi = spec->targetHigh;
    if (auto t = findStyleTarget(style, v.id)) { lo = t->low; hi = t->high; }
    if (v.value < lo) return TargetFit::Below;
    if (v.value > hi) return TargetFit::Above;
    return TargetFit::Within;
}

std::string styleFrom(const Composition& c) {
    auto it = c.metadata.find("analysis.style");
    return it == c.metadata.end() ? std::string() : it->second;
}

}  // namespace mg::analysis
