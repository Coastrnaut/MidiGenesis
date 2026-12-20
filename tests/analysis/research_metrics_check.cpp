// Group feat/w1-metrics-research planted checks (480 ticks to the quarter), one case per test:
//  relative_register_known (MG-1485 core.relative_register_known): bands from the song's lowest note; drums excluded.
//  relative_register_metamorphic <repo root> (MG-1485 core.relative_register_metamorphic): transposes +1, +7, +12, -12, -5
//    of three planted songs and the four MG-3716 gate-matching chart fixtures (35 cases) leave both values byte-equal;
//    a transposition that clips at 127 is reported as not invariant.
//  onset_alignment, range_overlap, late_surprise, hierarchy_depth (MG-2051 core.coordination_*).
//  voice_pairs_tracks, closing_tonic_section, all_lead_tracks, chromaticism_weighted (MG-2063 analysis.*).
//  accent_grouping (MG-2074 backlog.cap_0477d.ac01_accent_metric_real_bar_grouping).
//  shared_motif (MG-2045 backlog.cap_0461.ac01_require_pitch_match_shared_motif).
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/shared_motifs.h"
#include "midigenesis/analysis/v4_target.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

constexpr Tick kQ = 480;
constexpr Tick kBar = 4 * kQ;

Note note(Tick start, Tick duration, int pitch, int velocity = 90) {
    Note n;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}

Track track(StableId id, const std::string& name, TrackRole role, int channel = 0) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}

Section section(const std::string& label, int startBar, int bars) {
    Section s;
    s.label = label;
    s.type = "verse";
    s.startBar = startBar;
    s.bars = bars;
    return s;
}

analysis::MetricValue metric(const Composition& c, const std::string& id) {
    for (auto& v : analysis::computeAllMetrics(c))
        if (v.id == id) return v;
    std::printf("FAIL metric %s not computed\n", id.c_str());
    ++failures;
    return {};
}

std::string g17(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", v);
    return buf;
}

std::string bytes(const analysis::MetricValue& v) {
    return g17(v.raw) + "|" + g17(v.value) + "|" + g17(v.confidence) + "|" + (v.unknown ? "u" : "k") + "|" + v.explanation;
}

std::string readAll(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

Track drums() {
    Track d = track(9, "Drums", TrackRole::Drums, kPercussionChannel);
    for (int i = 0; i < 32; ++i) d.notes.push_back(note(i * kQ, 120, i % 2 ? 38 : 36, 100));
    return d;
}

// ---------------- MG-1485 ----------------

// Section 1 plays 58 and 59, section 2 plays 60 and 61: the old octave bands split them (4 / 5), the bands counted
// from the lowest note (58) do not. A drum track at 36 is not the lowest note.
Composition straddle() {
    Composition c;
    c.sections = {section("a", 0, 2), section("b", 2, 2)};
    Track lead = track(1, "Lead", TrackRole::Lead);
    for (int i = 0; i < 8; ++i) lead.notes.push_back(note(i * kQ, kQ, i % 2 ? 59 : 58));
    for (int i = 8; i < 16; ++i) lead.notes.push_back(note(i * kQ, kQ, i % 2 ? 61 : 60));
    Track pad = track(2, "Pad", TrackRole::Pad, 1);
    pad.notes.push_back(note(0, 4 * kBar, 58));
    pad.notes.push_back(note(0, 4 * kBar, 61));
    c.tracks = {lead, pad, drums()};
    return c;
}

int relativeRegisterKnown() {
    const Composition c = straddle();
    const auto oldJsd = metric(c, "pitch.register_shift_jsd");
    const auto relJsd = metric(c, "pitch.relative_register_shift_jsd");
    check(!oldJsd.unknown && oldJsd.raw > 0.2, "the old metric sees a register change across the C boundary");
    check(!relJsd.unknown && relJsd.raw == 0.0, "relative bands: no register change (raw " + g17(relJsd.raw) + ")");
    check(relJsd.confidence == 1.0 / 6.0, "confidence = one section pair / 6");
    const auto oldOcc = metric(c, "texture.register_occupancy");
    const auto relOcc = metric(c, "texture.relative_register_occupancy");
    check(!relOcc.unknown && relOcc.raw == 1.0 && relOcc.value == 0.0, "relative occupancy: one band all the time (raw " + g17(relOcc.raw) + ")");
    check(oldOcc.raw > 1.0, "the old occupancy counts two octave bands");
    // Two octaves apart in section 2: band 0 vs band 2.
    Composition wide = c;
    for (auto& n : wide.tracks[0].notes)
        if (n.start >= 2 * kBar) n.pitch += 24;
    check(metric(wide, "pitch.relative_register_shift_jsd").raw == 1.0, "disjoint relative bands give divergence 1");
    // No pitched note: both unknown; drums alone never count.
    Composition onlyDrums;
    onlyDrums.sections = c.sections;
    onlyDrums.tracks = {drums()};
    check(metric(onlyDrums, "pitch.relative_register_shift_jsd").unknown, "drums only: shift unknown");
    check(metric(onlyDrums, "texture.relative_register_occupancy").unknown, "drums only: occupancy unknown");
    Composition one = c;
    one.sections = {section("a", 0, 4)};
    check(metric(one, "pitch.relative_register_shift_jsd").unknown, "one section: shift unknown");
    return failures;
}

Composition transposed(const Composition& c, int k, bool* clipped) {
    Composition t = c;
    for (auto& tr : t.tracks) {
        if (!pitched(tr)) continue;
        for (auto& n : tr.notes) {
            const int p = n.pitch + k;
            if ((p < 0 || p > 127) && clipped) *clipped = true;
            n.pitch = p < 0 ? 0 : (p > 127 ? 127 : p);
        }
    }
    return t;
}

// Three planted songs: the straddle song, a wide-range song with three parts, a bass-and-chords song over drums.
std::vector<std::pair<std::string, Composition>> plantedSongs() {
    std::vector<std::pair<std::string, Composition>> out;
    out.emplace_back("straddle", straddle());
    Composition wide;
    wide.sections = {section("a", 0, 2), section("b", 2, 2), section("c", 4, 2)};
    Track a = track(1, "Lead", TrackRole::Lead), b = track(2, "Bass", TrackRole::Bass, 1), p = track(3, "Pad", TrackRole::Pad, 2);
    for (int i = 0; i < 24; ++i) {
        a.notes.push_back(note(i * kQ, kQ, 64 + (i * 5) % 19));
        if (i % 2 == 0) b.notes.push_back(note(i * kQ, 2 * kQ, 30 + (i * 3) % 14));
        if (i % 4 == 0) p.notes.push_back(note(i * kQ, 4 * kQ, 52 + (i % 8)));
    }
    wide.tracks = {a, b, p, drums()};
    out.emplace_back("wide", wide);
    Composition chords;
    chords.sections = {section("a", 0, 4), section("b", 4, 4)};
    Track k = track(1, "Keys", TrackRole::Chords), bass = track(2, "Bass", TrackRole::Bass, 1);
    for (int bar = 0; bar < 8; ++bar) {
        const int root = 48 + (bar * 7) % 12;
        for (int off : {0, 4, 7}) k.notes.push_back(note(bar * kBar, kBar, root + off + (bar >= 4 ? 12 : 0)));
        bass.notes.push_back(note(bar * kBar, kBar / 2, root - 12));
    }
    chords.tracks = {k, bass, drums()};
    out.emplace_back("chords", chords);
    return out;
}

int relativeRegisterMetamorphic(const std::string& root) {
    auto songs = plantedSongs();
    for (const char* name : {"v1", "repitch", "add", "thin"}) {
        auto in = analysis::target::loadChartInput(readAll(root + "/tests/fixtures/target/gate-matching/" + name + ".mgchart"), chart::Dialect::Funk);
        check(in.ok(), std::string("chart fixture ") + name + " loads");
        if (in.ok()) songs.emplace_back(std::string("gate-matching/") + name, in.value().song);
    }
    int cases = 0;
    for (const auto& [name, song] : songs) {
        const auto j0 = bytes(metric(song, "pitch.relative_register_shift_jsd"));
        const auto o0 = bytes(metric(song, "texture.relative_register_occupancy"));
        for (int k : {1, 7, 12, -12, -5}) {
            bool clipped = false;
            const Composition t = transposed(song, k, &clipped);
            check(!clipped, name + " transposed by " + std::to_string(k) + " stays in the MIDI range");
            check(bytes(metric(t, "pitch.relative_register_shift_jsd")) == j0, name + " shift JSD byte-equal under transpose " + std::to_string(k));
            check(bytes(metric(t, "texture.relative_register_occupancy")) == o0, name + " occupancy byte-equal under transpose " + std::to_string(k));
            ++cases;
        }
    }
    check(cases >= 35, "at least 35 transposition cases (" + std::to_string(cases) + ")");
    // Clipping: 117 and 120 clip to 127 under +12 and merge into one band, so the values change (not invariant).
    Composition clip;
    clip.sections = {section("a", 0, 2), section("b", 2, 2)};
    Track lead = track(1, "Lead", TrackRole::Lead);
    lead.notes = {note(0, 2 * kBar, 60), note(0, 2 * kBar, 117), note(2 * kBar, 2 * kBar, 117), note(2 * kBar, 2 * kBar, 120), note(2 * kBar, 2 * kBar, 60)};
    clip.tracks = {lead};
    bool clipped = false;
    const Composition up = transposed(clip, 12, &clipped);
    const bool changed = bytes(metric(up, "texture.relative_register_occupancy")) != bytes(metric(clip, "texture.relative_register_occupancy")) ||
                         bytes(metric(up, "pitch.relative_register_shift_jsd")) != bytes(metric(clip, "pitch.relative_register_shift_jsd"));
    check(clipped && changed, "a transposition that clips at 127 is reported as not invariant");
    std::printf("relative_register_metamorphic: %d in-range cases byte-equal; clipping case: %s\n", cases, changed ? "not invariant (reported)" : "unchanged");
    return failures;
}

// ---------------- MG-2051 ----------------

// Four distinct sixteenth slots per bar, different from bar to bar (a small fixed generator).
std::vector<Tick> irregularOnsets(int bars) {
    std::vector<Tick> out;
    unsigned s = 12345;
    for (int b = 0; b < bars; ++b) {
        std::vector<int> slots;
        while (slots.size() < 4) {
            s = s * 1103515245u + 12345u;
            const int slot = int((s >> 16) % 16);
            bool dup = false;
            for (int x : slots) dup = dup || x == slot;
            if (!dup) slots.push_back(slot);
        }
        for (int x : slots) out.push_back(b * kBar + x * (kQ / 4));
    }
    return out;
}

int onsetAlignment() {
    Composition same;
    Track a = track(1, "Lead", TrackRole::Lead), b = track(2, "Keys", TrackRole::Chords, 1);
    for (Tick t : irregularOnsets(8)) {
        a.notes.push_back(note(t, 60, 72));
        b.notes.push_back(note(t, 60, 60));
    }
    same.tracks = {a, b};
    const auto v = metric(same, "texture.onset_alignment_excess");
    check(!v.unknown && v.raw > 0.3, "identical irregular parts align beyond the shift reference (raw " + g17(v.raw) + ")");
    check(std::fabs(v.value - (v.raw + 1) / 2) < 1e-12, "normalized = (raw + 1) / 2");
    Composition off;
    Track on = track(1, "Lead", TrackRole::Lead), offb = track(2, "Keys", TrackRole::Chords, 1);
    for (int i = 0; i < 32; ++i) {
        on.notes.push_back(note(i * kQ, 120, 72));
        offb.notes.push_back(note(i * kQ + kQ / 2, 120, 60));
    }
    off.tracks = {on, offb};
    const auto o = metric(off, "texture.onset_alignment_excess");
    check(!o.unknown && std::fabs(o.raw) < 0.05, "on-beat against off-beat parts: no excess (raw " + g17(o.raw) + ")");
    Composition shortParts;
    Track s1 = track(1, "Lead", TrackRole::Lead), s2 = track(2, "Keys", TrackRole::Chords, 1);
    for (int i = 0; i < 7; ++i) {
        s1.notes.push_back(note(i * kBar, 120, 72));
        s2.notes.push_back(note(i * kBar, 120, 60));
    }
    shortParts.tracks = {s1, s2};
    check(metric(shortParts, "texture.onset_alignment_excess").unknown, "parts with 7 onsets: unknown");
    return failures;
}

Composition rangePair(int la, int ha, int lb, int hb) {
    Composition c;
    Track a = track(1, "Lead", TrackRole::Lead), b = track(2, "Keys", TrackRole::Chords, 1);
    a.notes = {note(0, kQ, la), note(kQ, kQ, ha)};
    b.notes = {note(0, kQ, lb), note(kQ, kQ, hb)};
    c.tracks = {a, b, drums()};
    return c;
}

int rangeOverlap() {
    check(metric(rangePair(60, 72, 72, 84), "texture.pitch_range_overlap").raw == 0.0, "touching ranges: 0");
    check(std::fabs(metric(rangePair(60, 72, 66, 78), "texture.pitch_range_overlap").raw - 1.0 / 3.0) < 1e-12, "60-72 against 66-78: 1/3");
    check(metric(rangePair(60, 72, 60, 72), "texture.pitch_range_overlap").raw == 1.0, "equal ranges: 1");
    check(metric(rangePair(60, 60, 60, 60), "texture.pitch_range_overlap").raw == 1.0, "joint span 0: 1");
    Composition one;
    Track a = track(1, "Lead", TrackRole::Lead);
    a.notes = {note(0, kQ, 60), note(kQ, kQ, 72)};
    one.tracks = {a, drums()};
    check(metric(one, "texture.pitch_range_overlap").unknown, "one pitched part (drums do not count): unknown");
    return failures;
}

Composition leadLine(const std::vector<int>& pitches) {
    Composition c;
    Track a = track(1, "Lead", TrackRole::Lead);
    for (std::size_t i = 0; i < pitches.size(); ++i) a.notes.push_back(note(Tick(i) * kQ, kQ, pitches[i]));
    c.tracks = {a};
    return c;
}

int lateSurprise() {
    const int fig[4] = {60, 64, 67, 72};
    std::vector<int> repeat;
    for (int i = 0; i < 64; ++i) repeat.push_back(fig[i % 4]);
    const auto r = metric(leadLine(repeat), "melody.late_song_surprise");
    check(!r.unknown, "64 notes: known");
    check(r.explanation.find("early") != std::string::npos, "the explanation gives the early value");
    const auto at = r.explanation.find("early ");
    const double early = at == std::string::npos ? 0.0 : std::stod(r.explanation.substr(at + 6));
    check(r.raw < early, "repeated figure: late IC below early IC (" + g17(r.raw) + " < " + g17(early) + ")");
    std::vector<int> fresh = repeat;
    for (int i = 48; i < 64; ++i) fresh[std::size_t(i)] = 30 + i;  // new pitches in the last quarter
    const auto f = metric(leadLine(fresh), "melody.late_song_surprise");
    check(!f.unknown && f.raw > r.raw, "new pitches late are more surprising than the repeated figure");
    // late < early for the repeated figure: the late value is below the first quarter's learning cost (> 1 bit).
    check(r.raw < 1.0, "repeated figure: late IC under 1 bit (raw " + g17(r.raw) + ")");
    check(f.raw > 7.0, "unseen pitches late: more than 7 bits (raw " + g17(f.raw) + ")");
    std::vector<int> few(repeat.begin(), repeat.begin() + 20);
    check(metric(leadLine(few), "melody.late_song_surprise").unknown, "20 lead notes: unknown");
    return failures;
}

// Bars of four quarter notes; bar b uses the pitches of `ids[b]` (a bar with the same id repeats exactly).
Composition barsOf(const std::vector<int>& ids) {
    Composition c;
    Track a = track(1, "Lead", TrackRole::Lead);
    for (std::size_t b = 0; b < ids.size(); ++b)
        for (int q = 0; q < 4; ++q) a.notes.push_back(note(Tick(b) * kBar + q * kQ, kQ, 40 + ids[b] * 3 + q));
    c.tracks = {a};
    return c;
}

int hierarchyDepth() {
    // AABA of four-bar blocks: A = bars 1 2 3 4, B = 5 6 7 8.
    const auto aaba = metric(barsOf({1, 2, 3, 4, 1, 2, 3, 4, 5, 6, 7, 8, 1, 2, 3, 4}), "form.hierarchy_depth");
    check(!aaba.unknown && aaba.raw >= 1.0, "AABA: at least one level (raw " + g17(aaba.raw) + ")");
    std::vector<int> distinct;
    for (int b = 0; b < 16; ++b) distinct.push_back(b + 1);
    const auto none = metric(barsOf(distinct), "form.hierarchy_depth");
    check(!none.unknown && none.raw == 0.0, "no repetition: 0");
    check(metric(barsOf({1, 2, 3, 1, 2, 3}), "form.hierarchy_depth").unknown, "6 bars: unknown");
    return failures;
}

// ---------------- MG-2063 ----------------

int voicePairsTracks() {
    Composition c;
    Track a = track(1, "Lead", TrackRole::Lead), b = track(2, "Keys", TrackRole::Chords, 1);
    a.notes = {note(0, kQ, 60), note(kQ, kQ, 69)};
    b.notes = {note(0, kQ, 67), note(kQ, kQ, 62)};
    c.tracks = {a, b};
    const auto old = metric(c, "voice.parallel_perfect_rate");
    const auto v2 = metric(c, "voice.parallel_perfect_rate_v2");
    check(!old.unknown && old.raw == 1.0, "old id pairs by register rank: parallel fifths (raw " + g17(old.raw) + ")");
    check(!v2.unknown && v2.raw == 0.0, "v2 pairs by part: contrary motion, no parallel (raw " + g17(v2.raw) + ")");
    return failures;
}

int closingTonicSection() {
    Composition c;
    c.key = {0, "major"};
    KeyChange k;
    k.bar = 4;
    k.key = {9, "minor"};
    c.keyChanges = {k};
    c.sections = {section("a", 0, 4), section("b", 4, 4)};
    ChordEvent cmaj, am;
    cmaj.start = 0; cmaj.duration = 4 * kBar; cmaj.root = 0; cmaj.symbol = "C"; cmaj.pitchClasses = {0, 4, 7};
    am.start = 4 * kBar; am.duration = 4 * kBar; am.root = 9; am.symbol = "Am"; am.pitchClasses = {9, 0, 4};
    c.chords = {cmaj, am};
    Track a = track(1, "Lead", TrackRole::Lead);
    for (int i = 0; i < 32; ++i) a.notes.push_back(note(i * kQ, kQ, i < 16 ? 60 + (i % 3) * 2 : 69 + (i % 3) * 2));
    c.tracks = {a};
    check(metric(c, "harmony.cadence_strength").raw == 0.5, "old cadence: the A minor section reads as off the song tonic");
    check(metric(c, "harmony.cadence_strength_v2").raw == 1.0, "v2 cadence: both sections end on the tonic of their key");
    check(metric(c, "longform.final_resolution").raw == 0.0, "old final: ends away from C");
    check(metric(c, "longform.final_resolution_v2").raw == 1.0, "v2 final: ends on A, the key in force");
    return failures;
}

int allLeadTracks() {
    Composition c;
    Track step = track(1, "Lead", TrackRole::Lead), leap = track(2, "Lead 2", TrackRole::Lead, 1);
    const int steps[8] = {60, 62, 64, 65, 67, 65, 64, 62};
    for (int i = 0; i < 16; ++i) {
        step.notes.push_back(note(i * kQ, kQ, steps[i % 8]));
        leap.notes.push_back(note(i * kQ + 16 * kQ, kQ, i % 2 ? 77 : 72));
    }
    c.tracks = {step, leap};
    const auto v2 = metric(c, "melody.stepwise_ratio_v2");
    check(!v2.unknown && v2.raw > 0.0 && v2.raw < 1.0, "two leads: v2 lies between the stepwise lead (1) and the leaping lead (0), raw " + g17(v2.raw));
    check(std::fabs(v2.raw - 0.5) < 1e-12, "equal interval counts: the mean 0.5");
    Composition one = c;
    one.tracks = {step};
    const auto o = metric(one, "melody.stepwise_ratio");
    const auto o2 = metric(one, "melody.stepwise_ratio_v2");
    check(o2.raw == o.raw && o2.value == o.value && o2.confidence == o.confidence && o2.unknown == o.unknown, "one lead: v2 equals the old value");
    check(o2.explanation == "single lead: " + o.explanation, "one lead: explanation prefixed");
    return failures;
}

Composition chromaSong(Tick fsharp) {
    Composition c;
    c.key = {0, "major"};
    Track a = track(1, "Lead", TrackRole::Lead);
    for (int i = 0; i < 8; ++i) a.notes.push_back(note(i * kQ, kQ, 60 + (i % 2) * 4));
    a.notes.push_back(note(8 * kQ, fsharp, 66));
    c.tracks = {a};
    return c;
}

int chromaticismWeighted() {
    const Composition shortF = chromaSong(60), longF = chromaSong(8 * kQ);
    check(metric(shortF, "harmony.chromaticism").raw == metric(longF, "harmony.chromaticism").raw, "old chromaticism counts one class in both");
    const double ws = metric(shortF, "harmony.chromaticism_weighted").raw, wl = metric(longF, "harmony.chromaticism_weighted").raw;
    check(ws < wl, "weighted: the long F# weighs more (" + g17(ws) + " < " + g17(wl) + ")");
    check(std::fabs(ws - 12.0 * 60.0 / (8.0 * kQ + 60.0)) < 1e-12, "weighted short = 12 x T_F# / T");
    check(wl == 1.0, "a class sounding a twelfth of the time or more counts 1");
    Composition none;
    none.tracks = {drums()};
    check(metric(none, "harmony.chromaticism_weighted").unknown, "no pitched notes: unknown");
    return failures;
}

// ---------------- MG-2074 ----------------

// Four bars of num/den with `sub` notes per metre unit; step i is loud when listed in `loud`.
Composition eighths(int num, int den, const std::vector<int>& loud, const std::string& grouping, int sub = 1) {
    Composition c;
    c.timeMap.setMeter(0, num, den);
    if (!grouping.empty()) c.metadata["analysis.grouping"] = grouping;
    Track a = track(1, "Keys", TrackRole::Chords);
    const Tick unit = kQ * 4 / den / sub;
    for (int bar = 0; bar < 4; ++bar)
        for (int i = 0; i < num * sub; ++i) {
            bool isLoud = false;
            for (int l : loud) isLoud = isLoud || l == i;
            a.notes.push_back(note(c.timeMap.barToTick(bar) + i * unit, unit, 60, isLoud ? 110 : 60));
        }
    c.tracks = {a};
    return c;
}

int accentGrouping() {
    const Composition g = eighths(8, 8, {0, 3, 6}, "3+3+2");
    const auto v2 = metric(g, "rhythm.accent_alignment_v2");
    check(!v2.unknown && v2.raw > 0.5, "8/8 as 3+3+2 with loud eighths 1, 4, 7: v2 > 0.5 (raw " + g17(v2.raw) + ")");
    const Composition plain = eighths(8, 8, {0, 3, 6}, "");
    check(bytes(metric(g, "rhythm.accent_alignment")) == bytes(metric(plain, "rhythm.accent_alignment")), "the old id ignores the grouping");
    check(bytes(metric(eighths(8, 8, {0, 3, 6}, "3+3+x"), "rhythm.accent_alignment_v2")) == bytes(metric(plain, "rhythm.accent_alignment_v2")),
          "a malformed grouping is ignored");
    check(bytes(metric(eighths(8, 8, {0, 3, 6}, "3+3+3"), "rhythm.accent_alignment_v2")) == bytes(metric(plain, "rhythm.accent_alignment_v2")),
          "a grouping whose sum is not the numerator is ignored");
    const Composition four = eighths(4, 4, {0, 2, 4, 6}, "", 2);
    const auto o = metric(four, "rhythm.accent_alignment"), n = metric(four, "rhythm.accent_alignment_v2");
    check(!o.unknown && o.value == n.value && o.unknown == n.unknown, "4/4: v2 equals the old value (" + g17(o.value) + ", " + g17(n.value) + ")");
    return failures;
}

// ---------------- MG-2045 ----------------

int sharedMotif() {
    Composition c;
    Track a = track(1, "Lead", TrackRole::Lead), b = track(2, "Keys", TrackRole::Chords, 1), r = track(3, "Bass", TrackRole::Bass, 2);
    const int fig[4] = {60, 62, 64, 67}, other[4] = {60, 64, 62, 67};
    for (int i = 0; i < 4; ++i) {
        a.notes.push_back(note(i * 240, 240, fig[i]));
        b.notes.push_back(note(kBar + i * 240, 240, fig[i] + 5));
        r.notes.push_back(note(2 * kBar + i * 240, 240, other[i] - 24));
    }
    c.tracks = {a, b, r, drums()};
    const auto s = analysis::findSharedMotifs(c);
    check(s.entries.size() == 1 && !s.truncated, "one shared motif");
    if (!s.entries.empty()) {
        const auto& m = s.entries.front();
        check(m.parts.size() == 2 && m.parts[0].track == 0 && m.parts[1].track == 1, "shared by lead and keys only (the rhythm-only bass is absent)");
        check(m.parts.size() == 2 && m.parts[1].transposition == 5, "the keys copy is transposed by 5");
        check(m.intervals == std::vector<int>({2, 2, 3}), "interval sequence 2 2 3");
    }
    analysis::SharedMotifOptions planted;
    planted.requirePitchMatch = false;
    const auto loose = analysis::findSharedMotifs(c, planted);
    check(loose.entries.size() == 1 && loose.entries.front().parts.size() == 3, "planted: without the pitch match the rhythm-only bass would be listed");
    const Json j = analysis::sharedMotifsJson(s);
    check(j.dump() == analysis::sharedMotifsJson(analysis::findSharedMotifs(c)).dump(), "deterministic output");
    return failures;
}

}  // namespace

MG_TEST_MAIN_ARGS(research_metrics_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    const std::string root = argc > 2 ? argv[2] : ".";
    int failed = 2;
    if (wanted == "relative_register_known") failed = relativeRegisterKnown();
    if (wanted == "relative_register_metamorphic") failed = relativeRegisterMetamorphic(root);
    if (wanted == "onset_alignment") failed = onsetAlignment();
    if (wanted == "range_overlap") failed = rangeOverlap();
    if (wanted == "late_surprise") failed = lateSurprise();
    if (wanted == "hierarchy_depth") failed = hierarchyDepth();
    if (wanted == "voice_pairs_tracks") failed = voicePairsTracks();
    if (wanted == "closing_tonic_section") failed = closingTonicSection();
    if (wanted == "all_lead_tracks") failed = allLeadTracks();
    if (wanted == "chromaticism_weighted") failed = chromaticismWeighted();
    if (wanted == "accent_grouping") failed = accentGrouping();
    if (wanted == "shared_motif") failed = sharedMotif();
    if (failed == 0) std::printf("research_metrics_check %s: OK\n", wanted.c_str());
    else std::printf("research_metrics_check %s: %d failures\n", wanted.c_str(), failed);
    return failed == 0 ? 0 : 1;
}
