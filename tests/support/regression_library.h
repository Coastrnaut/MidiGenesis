#pragma once
// MG-288 musical regression library. Original, hand-constructed cases (all pitches, rhythms and voicings below were
// written for this library; no copied melodies, songs or corpora), contrasts with written justifications, and
// intentional-exception checks. Deterministic, mg_core only (Qt-free, network-free).
//
// Pinned values (MIDI hashes, counts, metric values) live in tests/fixtures/regression/library_vN.txt and change only
// through the versioned re-pin procedure (regression_tool repin --reason). Contrasts and exception checks are NOT
// pinned: they encode why a metric must respond and must keep passing after any re-pin.
// Never edit an existing case: add a new one (and re-pin) instead.
#include <functional>
#include <string>
#include <vector>

#include "metric_reference_fixtures.h"

namespace mg::regression {

using testfx::fxBase;
using testfx::fxNote;
using testfx::fxTrack;

struct RegressionCase {
    std::string name;
    std::string category;  // good | repetition | incoherence | empty | voice | timing | exception
    std::string description;
    std::function<Composition()> build;
};

enum class Direction { HighHigher, HighLower };  // HighHigher: value(high) - value(low) >= margin

struct Contrast {
    std::string name;
    std::string category;
    std::string low;   // case expected to have the lower value
    std::string high;  // case expected to have the higher value
    std::string metricId;
    double minMargin = 0.0;  // on the normalized 0..1 value
    std::string reason;      // why the construction must move this metric (independent of measured values)
};

// Metrics pinned (value + unknown flag) for every hand-built case.
inline const std::vector<std::string>& pinnedMetricIds() {
    static const std::vector<std::string> ids = {
        "harmony.scale_alignment", "harmony.chord_tone_ratio", "harmony.dissonance_rate", "harmony.chromaticism",
        "harmony.voice_leading_smoothness", "harmony.chord_tone_duration", "melody.stepwise_ratio",
        "rhythm.meter_coherence", "arrangement.instrumentation_coverage", "longform.repetition_balance",
        "expression.microtiming", "pitch.unique_count", "pitch.repeated_ratio", "interval.mean_abs",
        "interval.leap_ratio", "interval.longest_repeat", "voice.crossing_rate", "voice.parallel_perfect_rate",
        "voice.assignment_cost", "tension.key_distance", "rhythm.onset_entropy", "rhythm.ioi_median",
        "rhythm.lhl_syncopation", "rhythm.pattern_similarity", "rhythm.metric_accent_alignment",
        "groove.timing_deviation", "texture.empty_beat_rate", "form.repeated_block_coverage",
        "development.novelty_ratio"};
    return ids;
}

// ---------------------------------------------------------------- case construction
namespace detail {
inline Track* trackByRole(Composition& c, TrackRole r) {
    for (auto& t : c.tracks)
        if (t.role == r) return &t;
    return nullptr;
}
inline void setLead(Composition& c, const std::vector<int>& pitches, Tick step, Tick dur) {
    Track* lead = trackByRole(c, TrackRole::Lead);
    lead->notes.clear();
    for (std::size_t i = 0; i < pitches.size(); ++i) fxNote(c, *lead, static_cast<Tick>(i) * step, dur, pitches[i], 80);
}
// Four parts (soprano = Lead, alto = Strings, tenor = Winds, bass = Bass), one chord per bar, whole-bar notes.
inline Composition fourParts(const std::vector<std::vector<int>>& bars) {
    auto c = fxBase(static_cast<int>(bars.size()));
    const TrackRole roles[] = {TrackRole::Lead, TrackRole::Strings, TrackRole::Winds, TrackRole::Bass};
    for (int v = 0; v < 4; ++v) {
        Track t = fxTrack(c, roles[v], v);
        for (std::size_t b = 0; b < bars.size(); ++b) fxNote(c, t, static_cast<Tick>(b) * 1920, 1800, bars[b][static_cast<std::size_t>(v)], 80);
        c.tracks.push_back(t);
    }
    return c;
}
// Kick on every beat, closed hat on every eighth, bass on every beat; offsets (ticks) cycle per onset.
inline Composition groove(const std::vector<int>& drumOffsets, const std::vector<int>& bassOffsets) {
    auto c = fxBase(8);
    Track d = fxTrack(c, TrackRole::Drums, 9), b = fxTrack(c, TrackRole::Bass, 1);
    const int roots[] = {36, 41, 43, 36};
    for (int i = 0; i < 64; ++i) {  // 64 eighths
        const Tick base = static_cast<Tick>(i) * 240 + 240;  // start one eighth late so negative offsets stay >= 0
        const int off = drumOffsets.empty() ? 0 : drumOffsets[static_cast<std::size_t>(i) % drumOffsets.size()];
        if (i % 2 == 0) fxNote(c, d, base + off, 60, 36, 110);
        fxNote(c, d, base + off, 60, 42, i % 2 ? 70 : 90);
        if (i % 2 == 0) {
            const int boff = bassOffsets.empty() ? 0 : bassOffsets[static_cast<std::size_t>(i / 2) % bassOffsets.size()];
            fxNote(c, b, base + boff, 200, roots[(i / 8) % 4], 95);
        }
    }
    c.tracks.push_back(d);
    c.tracks.push_back(b);
    return c;
}
// Eighth notes on a C major line; the off-beat eighth starts at `offbeat` ticks after the beat.
inline Composition eighths(Tick offbeat, const char* swingMeta) {
    auto c = fxBase(8);
    Track l = fxTrack(c, TrackRole::Lead, 0);
    const int line[] = {60, 62, 64, 65, 67, 65, 64, 62, 64, 67, 72, 71, 69, 67, 65, 64};
    for (int i = 0; i < 64; ++i) fxNote(c, l, static_cast<Tick>(i / 2) * 480 + (i % 2 ? offbeat : 0), 120, line[i % 16], i % 2 ? 70 : 95);
    c.tracks.push_back(l);
    if (swingMeta) c.metadata["analysis.swing"] = swingMeta;
    return c;
}
inline Composition ninths(bool declare) {
    auto c = fxBase(8);
    Track p = fxTrack(c, TrackRole::Piano, 0), b = fxTrack(c, TrackRole::Bass, 1);
    for (int bar = 0; bar < 8; ++bar) {
        const auto& ch = c.chords[static_cast<std::size_t>(bar)];
        const int root = 48 + ch.root;  // C3..B3
        for (int iv : {0, 4, 7, 14}) fxNote(c, p, static_cast<Tick>(bar) * 1920, 1800, root + 12 + iv, 80);
        fxNote(c, b, static_cast<Tick>(bar) * 1920, 1800, root - 12, 95);
    }
    // IV and V are major triads in C major; intervals 0/4/7 above the root are chord tones, 14 is the ninth.
    if (declare) c.metadata["analysis.tensions"] = "2";
    c.tracks.push_back(p);
    c.tracks.push_back(b);
    return c;
}
inline Composition powerRiff() {
    auto c = fxBase(8);
    Track g = fxTrack(c, TrackRole::Guitar, 0);
    const int roots[] = {48, 50, 52, 53, 55, 53, 52, 50};  // stepwise riff, every chord root + perfect fifth
    for (int i = 0; i < 32; ++i) {
        const int r = roots[i % 8];
        fxNote(c, g, static_cast<Tick>(i) * 480, 440, r, 100);
        fxNote(c, g, static_cast<Tick>(i) * 480, 440, r + 7, 100);
    }
    c.tracks.push_back(g);
    return c;
}
}  // namespace detail

inline std::vector<RegressionCase> handCases() {
    using namespace detail;
    std::vector<RegressionCase> v;
    v.push_back({"good.reference", "good", "MG-257 c_major_song: scale melody with steps and leaps, block-chord piano, root bass, two sections",
                 [] { return testfx::fxCMajorSong(); }});
    v.push_back({"repetition.one_bar_loop", "repetition", "good.reference with the lead replaced by one bar (E4 E4 G4 E4) played eight times",
                 [] {
                     auto c = testfx::fxCMajorSong();
                     std::vector<int> p;
                     for (int i = 0; i < 8; ++i) p.insert(p.end(), {64, 64, 67, 64});
                     setLead(c, p, 480, 440);
                     return c;
                 }});
    v.push_back({"repetition.varied_line", "repetition", "good.reference with a lead of 32 quarter notes that never repeats a bar",
                 [] {
                     auto c = testfx::fxCMajorSong();
                     setLead(c, {60, 62, 64, 67, 65, 64, 62, 59, 60, 64, 69, 67, 65, 69, 72, 71, 72, 74, 76, 72, 71, 67, 69, 65,
                                 64, 65, 67, 62, 64, 60, 62, 60}, 480, 440);
                     return c;
                 }});
    v.push_back({"incoherence.off_key", "incoherence", "good.reference rewritten off-key: chromatic lead, piano clusters off the chord, bass a tritone from the root",
                 [] {
                     auto c = testfx::fxCMajorSong();
                     const int mel[] = {73, 66, 70, 61, 75, 68, 63, 78, 66, 70, 73, 68, 61, 75, 70, 66};
                     std::vector<int> p;
                     for (int i = 0; i < 64; ++i) p.push_back(mel[i % 16]);
                     setLead(c, p, 480, 440);
                     Track* piano = trackByRole(c, TrackRole::Piano);
                     piano->notes.clear();
                     for (int b = 0; b < 8; ++b)
                         for (int x : {61, 63, 66}) fxNote(c, *piano, static_cast<Tick>(b) * 1920, 1800, x, 75);
                     for (auto& n : trackByRole(c, TrackRole::Bass)->notes) n.pitch += 6;
                     return c;
                 }});
    v.push_back({"empty.declared_silent_tracks", "empty", "good.reference plus two declared tracks (strings, pad) that never play",
                 [] {
                     auto c = testfx::fxCMajorSong();
                     c.tracks.push_back(fxTrack(c, TrackRole::Strings, 3));
                     c.tracks.push_back(fxTrack(c, TrackRole::Pad, 4));
                     return c;
                 }});
    v.push_back({"empty.all_silent", "empty", "8 bars, chords and three declared tracks, no notes at all",
                 [] {
                     auto c = fxBase(8);
                     c.tracks.push_back(fxTrack(c, TrackRole::Lead, 0));
                     c.tracks.push_back(fxTrack(c, TrackRole::Piano, 1));
                     c.tracks.push_back(fxTrack(c, TrackRole::Bass, 2));
                     return c;
                 }});
    v.push_back({"voice.smooth_chorale", "voice", "four parts I-IV-V-I twice: common tones held, steps elsewhere, contrary outer voices, no crossing",
                 [] {
                     return fourParts({{76, 72, 67, 48}, {77, 72, 69, 41}, {74, 71, 67, 43}, {76, 72, 67, 48},
                                       {76, 72, 67, 48}, {77, 72, 69, 41}, {74, 71, 67, 43}, {72, 67, 64, 48}});
                 }});
    v.push_back({"voice.awkward_parallels", "voice", "four parts on the same chords: soprano/alto in parallel octaves, tenor/bass in parallel fifths, tenor leaping above alto and soprano",
                 [] {
                     return fourParts({{72, 60, 55, 48}, {65, 53, 72, 41}, {67, 55, 74, 43}, {72, 60, 55, 48},
                                       {72, 60, 79, 48}, {65, 53, 48, 41}, {67, 55, 74, 43}, {72, 60, 55, 48}});
                 }});
    v.push_back({"timing.quantized", "timing", "kick and bass on every beat, hats on every eighth, all exactly on the grid", [] { return groove({}, {}); }});
    v.push_back({"timing.ragged", "timing", "timing.quantized with fixed per-onset displacements of up to 41 ticks (about 43 ms at 120 BPM), bass displaced differently from the kick",
                 [] { return groove({0, 37, -29, 23, -41, 17, 31, -13}, {29, -23, 41, -17}); }});
    v.push_back({"exception.ninths_declared", "exception", "piano root/third/fifth/ninth over each chord, bass root; analysis.tensions = 2", [] { return ninths(true); }});
    v.push_back({"exception.ninths_undeclared", "exception", "exception.ninths_declared without the tension declaration", [] { return ninths(false); }});
    v.push_back({"exception.power_riff", "exception", "guitar root + perfect fifth moving stepwise (parallel fifths by design)", [] { return powerRiff(); }});
    v.push_back({"exception.straight_eighths", "exception", "C major eighth-note line, off-beats at the straight eighth (240 ticks)", [] { return eighths(240, nullptr); }});
    v.push_back({"exception.swung_declared", "exception", "the same line swung (off-beat at 320 ticks = 2/3 of the beat), analysis.swing = 0.666667",
                 [] { return eighths(320, "0.666667"); }});
    v.push_back({"exception.swung_undeclared", "exception", "the swung line without the swing declaration", [] { return eighths(320, nullptr); }});
    return v;
}

// Contrasts: the construction difference (not a measured value) justifies direction and margin. Margins are on the
// normalized 0..1 scale and deliberately loose (at most half of the effect the construction is expected to produce),
// so harmless refactoring does not trip them while a metric that stops responding does.
inline std::vector<Contrast> contrasts() {
    return {
        {"repetition.block_coverage", "repetition", "repetition.varied_line", "repetition.one_bar_loop", "form.repeated_block_coverage", 0.2,
         "one bar repeated eight times makes the whole lead a repeated block; the varied line repeats no bar"},
        {"repetition.novelty", "repetition", "repetition.one_bar_loop", "repetition.varied_line", "development.novelty_ratio", 0.2,
         "a looped bar hears every four-interval figure again; the varied line keeps introducing new figures"},
        {"repetition.pitch_repeats", "repetition", "repetition.varied_line", "repetition.one_bar_loop", "pitch.repeated_ratio", 0.1,
         "the loop E E G E repeats E immediately once per bar; the varied line never repeats a pitch immediately"},
        {"repetition.unique_pitches", "repetition", "repetition.one_bar_loop", "repetition.varied_line", "pitch.unique_count", 0.02,
         "the loop uses two lead pitches; the varied line uses eleven"},
        {"incoherence.scale_fit", "incoherence", "incoherence.off_key", "good.reference", "harmony.scale_alignment", 0.3,
         "the off-key lead uses only C#, F#, Bb, Eb and G# against a declared C major key"},
        {"incoherence.chord_fit", "incoherence", "incoherence.off_key", "good.reference", "harmony.chord_tone_ratio", 0.3,
         "off-key lead, piano and bass pitches are almost never members of the I/IV/V chords"},
        {"incoherence.dissonance", "incoherence", "good.reference", "incoherence.off_key", "harmony.dissonance_rate", 0.05,
         "semitone and tritone clusters (C#-Eb-F#) against a tritone-shifted bass sound together in every bar"},
        {"incoherence.chromaticism", "incoherence", "good.reference", "incoherence.off_key", "harmony.chromaticism", 0.3,
         "five distinct non-scale pitch classes versus none"},
        {"empty.coverage", "empty", "empty.declared_silent_tracks", "good.reference", "arrangement.instrumentation_coverage", 0.2,
         "two of five declared tracks never play (coverage 3/5) versus three of three"},
        {"voice.parallel_perfects", "voice", "voice.smooth_chorale", "voice.awkward_parallels", "voice.parallel_perfect_rate", 0.1,
         "every chord change of the awkward version moves soprano/alto in octaves (parallel perfect intervals, Huron 2001, S002); the chorale has none"},
        {"voice.crossing", "voice", "voice.smooth_chorale", "voice.awkward_parallels", "voice.crossing_rate", 0.05,
         "the awkward tenor sounds above alto (and soprano) in several bars; the chorale keeps part order"},
        {"voice.displacement", "voice", "voice.smooth_chorale", "voice.awkward_parallels", "interval.mean_abs", 0.05,
         "the awkward tenor leaps up to two octaves between chords; chorale voices move by at most a step or a third"},
        {"timing.microtiming", "timing", "timing.quantized", "timing.ragged", "expression.microtiming", 0.3,
         "every second onset of the ragged version is displaced 13-41 ticks from the sixteenth grid; the quantized one has none"},
        {"timing.ensemble", "timing", "timing.quantized", "timing.ragged", "groove.timing_deviation", 0.1,
         "kick and bass are displaced by different amounts, so near-simultaneous onsets drift apart; quantized parts coincide exactly"},
    };
}

}  // namespace mg::regression
