#pragma once
// MG-257 reference fixtures for the frozen metric baseline. Deterministic, mg_core only (shared by the
// QtTest suite and the Qt-free metric_tool). Never edit an existing fixture: the frozen values in
// tests/fixtures/metrics/baseline_v1.txt depend on it. Add new fixtures only with a schema bump.
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::testfx {

inline Track fxTrack(Composition& c, TrackRole r, int ch) {
    Track t; t.id = c.allocateId(); t.role = r; t.channel = ch; t.name = roleName(r); return t;
}
inline void fxNote(Composition& c, Track& t, Tick s, Tick d, int p, int v = 90) {
    Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = p; n.velocity = v; t.notes.push_back(n);
}
// 8 bars of C major, 120 BPM, 4/4, PPQ 480, chords I-IV-V-I (one per bar), one section.
inline Composition fxBase(int bars = 8) {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "verse", 0, bars, 0.5, 0.5, false}};
    const char* prog[] = {"I", "IV", "V", "I"};
    for (int b = 0; b < bars; ++b) {
        auto ch = theory::romanToChord(prog[b % 4], c.key).value();
        c.chords.push_back({c.timeMap.barToTick(b), 1920, ch.symbol(), prog[b % 4], ch.root, ch.pitchClasses(), -1, false});
    }
    return c;
}

inline Composition fxEmpty() { return Composition{}; }

inline Composition fxSingleNote() {
    auto c = fxBase(1);
    Track t = fxTrack(c, TrackRole::Lead, 0);
    fxNote(c, t, 0, 480, 72);
    c.tracks.push_back(t);
    return c;
}

inline Composition fxDrumsOnly() {
    auto c = fxBase(4);
    Track d = fxTrack(c, TrackRole::Drums, 9);
    for (int i = 0; i < 16; ++i) fxNote(c, d, i * 480, 120, i % 2 ? 38 : 36, i % 4 == 0 ? 110 : 80);
    c.tracks.push_back(d);
    return c;
}

// Lead melody (scale, steps and leaps, motif-tagged), block-chord piano, root bass, two sections.
inline Composition fxCMajorSong() {
    auto c = fxBase(8);
    c.sections = {{"a", "verse", 0, 4, 0.3, 0.3, false}, {"b", "chorus", 4, 4, 0.8, 0.6, false}};
    c.motifs.push_back({"m1", {0, 2, 4, 2}, {240, 240, 240, 240}, "fixture"});
    Track lead = fxTrack(c, TrackRole::Lead, 0), piano = fxTrack(c, TrackRole::Piano, 1), bass = fxTrack(c, TrackRole::Bass, 2);
    const int mel[] = {72, 74, 76, 74, 72, 79, 77, 76, 74, 72, 71, 72, 76, 81, 79, 77};
    for (int i = 0; i < 64; ++i) {
        fxNote(c, lead, i * 480, 440, mel[i % 16] + (i >= 32 ? 2 : 0), 70 + (i % 8) * 5);
        if (i % 16 < 4) lead.notes.back().motifId = "m1";
    }
    for (int b = 0; b < 8; ++b) {
        const auto& ch = c.chords[static_cast<std::size_t>(b)];
        for (int pcx : ch.pitchClasses) fxNote(c, piano, b * 1920, 1800, 60 + theory::pc(pcx - 60), 75);
        fxNote(c, bass, b * 1920, 900, 36 + ch.root, 95);
        fxNote(c, bass, b * 1920 + 960, 900, 36 + ch.root, 85);
    }
    c.tracks.push_back(lead); c.tracks.push_back(piano); c.tracks.push_back(bass);
    return c;
}

inline Composition fxDissonantCluster() {
    auto c = fxBase(8);
    Track p = fxTrack(c, TrackRole::Piano, 0);
    for (int b = 0; b < 8; ++b) for (int x : {61, 62, 66, 70}) fxNote(c, p, b * 1920, 1800, x, 80);
    c.tracks.push_back(p);
    return c;
}

inline Composition fxSyncopatedExpressive() {
    auto c = fxBase(8);
    Track a = fxTrack(c, TrackRole::Lead, 0);
    for (int i = 0; i < 64; ++i) {
        int v = 50 + static_cast<int>(60 * std::sin(3.14159 * (i % 16) / 15.0));
        fxNote(c, a, i * 240 + (i % 2 ? 120 : 0) + (i % 3) * 7, 100 + (i % 4) * 30, 67 + (i * 5) % 12, v);
    }
    c.tracks.push_back(a);
    return c;
}

// The preserved round-1 reference song: progressive trance, 128 BPM, D minor, seed 2026.
inline Composition fxReferenceTrance() {
    gen::ComposeRequest req;
    req.preset = "progressive_trance";
    req.tempo = 128;
    req.key = KeySignature{2, "minor"};
    req.seed = 2026;
    // MG-3844: the frozen metric baselines (baseline_v1/v2 and the platform runtime pins) record this song with the theme
    // stated in its quiet breakdown, so the fixture keeps the earlier theme route.
    req.themeBelowEntryEnergy = true;
    return gen::composeSong(req).value();
}

inline std::vector<analysis::NamedComposition> metricReferenceFixtures() {
    return {{"empty", fxEmpty()},
            {"single_note", fxSingleNote()},
            {"drums_only", fxDrumsOnly()},
            {"c_major_song", fxCMajorSong()},
            {"dissonant_cluster", fxDissonantCluster()},
            {"syncopated_expressive", fxSyncopatedExpressive()},
            {"reference_trance", fxReferenceTrance()}};
}

}  // namespace mg::testfx
