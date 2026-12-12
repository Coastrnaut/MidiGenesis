// MG-1248..MG-1253 literature metrics: planted known answers for each metric, read through computeSymbolicMetrics (the
// engine of the MCP tool evaluate.metrics), with the planted failure of each acceptance row checked as a different
// value. Qt-free (mg_core only), offline. Usage: literature_metrics_check <mode>, mode one of onset_chord_tones,
// anchoring_index, structureness, beat_sync, swing_ratio,
// section_repeat; prints "literature_metrics_check: OK (<mode>)".
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/generators/rhythm_guide.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick Q = 480;
constexpr Tick BAR = 1920;

bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }

Composition base() {
    Composition c;
    c.key = {0, "major"};
    c.tracks.reserve(16);
    return c;
}
void chord(Composition& c, Tick start, Tick dur, std::vector<int> pcs) {
    ChordEvent e;
    e.start = start;
    e.duration = dur;
    e.root = pcs.front();
    e.pitchClasses = std::move(pcs);
    c.chords.push_back(e);
}
Track& track(Composition& c, const std::string& name, TrackRole role, int channel = 0) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    c.tracks.push_back(t);
    return c.tracks.back();
}
void note(Composition& c, Track& t, Tick start, Tick dur, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 90;
    t.notes.push_back(n);
}
std::optional<MetricValue> get(const Composition& c, const std::string& id) {
    for (const auto& m : computeSymbolicMetrics(c))
        if (m.id == id) return m;
    return std::nullopt;
}
bool known(const std::optional<MetricValue>& m) { return m && !m->unknown; }
bool unknown(const std::optional<MetricValue>& m) { return m && m->unknown; }

// ---- MG-1248 ----
int onsetChordTones() {
    const std::string id = "harmony.melody_onset_chord_tone_ratio";
    const MetricSpec* spec = findMetricSpec(id);
    CHECK(spec && spec->family == "literature" && spec->source.find("10.1109/ACCESS.2021.3065831") != std::string::npos);
    Composition c = base();
    chord(c, 0, 2 * BAR, {0, 4, 7});
    Track& lead = track(c, "Lead", TrackRole::Lead);
    note(c, lead, 0, 240, 60);
    note(c, lead, 240, 240, 64);
    note(c, lead, 480, 240, 67);
    note(c, lead, 720, 1200, 62);
    auto m = get(c, id);
    CHECK(known(m));
    CHECK(near(m->raw, 0.75) && near(m->value, 0.75));
    // Planted failure: the duration-weighted ratio of the same notes is 720 / 1920 = 0.375; the metric must not be it.
    const double weighted = 720.0 / 1920.0;
    CHECK(!near(m->raw, weighted));
    CHECK(m->explanation.find("3 of 4") != std::string::npos);
    std::printf("onset ratio %.4f (3 of 4 onsets), duration-weighted %.4f\n", m->raw, weighted);
    // Unknown cases.
    Composition noChords = c;
    noChords.chords.clear();
    CHECK(unknown(get(noChords, id)));
    Composition noMelody = base();
    chord(noMelody, 0, BAR, {0, 4, 7});
    CHECK(unknown(get(noMelody, id)));
    Composition outside = c;
    outside.chords.clear();
    chord(outside, 4 * BAR, BAR, {0, 4, 7});
    CHECK(unknown(get(outside, id)));
    return 0;
}

// ---- MG-1249 ----
int anchoringIndex() {
    const std::string id = "harmony.melodic_anchoring_index";
    const MetricSpec* spec = findMetricSpec(id);
    CHECK(spec && spec->family == "literature" && spec->source.find("10.5334/tismir.357") != std::string::npos);
    Composition c = base();
    chord(c, 0, 2 * BAR, {0, 4, 7});
    Track& lead = track(c, "Lead", TrackRole::Lead);
    note(c, lead, 0, 240, 60);     // structural, C
    note(c, lead, 240, 120, 65);   // inflection, F
    note(c, lead, 480, 240, 64);   // structural, E
    note(c, lead, 720, 120, 69);   // inflection, A
    note(c, lead, 960, 240, 67);   // structural, G
    note(c, lead, 1200, 120, 71);  // inflection, B
    note(c, lead, 1440, 240, 62);  // structural, D
    note(c, lead, 1680, 120, 74);  // inflection, D
    auto m = get(c, id);
    CHECK(known(m));
    CHECK(near(m->raw, 0.75));
    CHECK(m->explanation.find("4 inflection") != std::string::npos);
    // Planted failure: the all-note chord-tone share (onset ratio of every note) is 3 / 8.
    auto all = get(c, "harmony.melody_onset_chord_tone_ratio");
    CHECK(known(all) && near(all->raw, 0.375) && !near(m->raw, all->raw));
    std::printf("anchoring %.4f, all-note %.4f\n", m->raw, all->raw);
    Composition noChords = c;
    noChords.chords.clear();
    CHECK(unknown(get(noChords, id)));
    Composition onlyInflections = base();
    chord(onlyInflections, 0, BAR, {0, 4, 7});
    Track& l2 = track(onlyInflections, "Lead", TrackRole::Lead);
    note(onlyInflections, l2, 240, 120, 60);
    CHECK(unknown(get(onlyInflections, id)));
    return 0;
}

// ---- MG-1250 ----
Composition barsSong(const std::vector<int>& pitches) {
    Composition c = base();
    Track& lead = track(c, "Lead", TrackRole::Lead);
    for (std::size_t b = 0; b < pitches.size(); ++b) note(c, lead, static_cast<Tick>(b) * BAR, BAR, pitches[b]);
    return c;
}
int structureness() {
    const std::vector<int> A = {60, 64, 67, 71}, B = {62, 65, 69, 61};
    std::vector<int> aaba;
    for (const auto* part : {&A, &A, &B, &A}) aaba.insert(aaba.end(), part->begin(), part->end());
    const Composition c = barsSong(aaba);
    auto s = get(c, "form.structureness_short");
    CHECK(known(s) && near(s->raw, 2.0 / 3.0));
    CHECK(findMetricSpec("form.structureness_short")->source.find("2008.01307") != std::string::npos);
    CHECK(known(get(c, "form.structureness_mid")));
    CHECK(unknown(get(c, "form.structureness_long")));  // 16 bars < 18
    // Planted failure: the metric must not be the repeated-block coverage of the same song.
    auto cover = get(c, "form.repeated_block_coverage");
    CHECK(cover && (cover->unknown || !near(cover->raw, s->raw)));
    // Shuffled bars: A0 A2 B1 A1 A3 B3 A0 A1 B0 A3 A2 B2 A1 A3 A0 A2.
    const std::vector<int> shuffled = {A[0], A[2], B[1], A[1], A[3], B[3], A[0], A[1], B[0], A[3], A[2], B[2], A[1], A[3], A[0], A[2]};
    auto sh = get(barsSong(shuffled), "form.structureness_short");
    CHECK(known(sh) && near(sh->raw, 3.0 / 8.0) && sh->raw < s->raw);
    std::printf("SI-short AABA %.4f, shuffled %.4f, repeated_block_coverage %s\n", s->raw, sh->raw,
                cover->unknown ? "unknown" : std::to_string(cover->raw).c_str());
    const Composition tiny = barsSong({60, 64, 67});
    for (const char* id : {"form.structureness_short", "form.structureness_mid", "form.structureness_long"}) CHECK(unknown(get(tiny, id)));
    return 0;
}

// ---- MG-1251 ----
Composition twoParts(const std::vector<Tick>& a, const std::vector<Tick>& b) {
    Composition c = base();
    Track& p = track(c, "Piano", TrackRole::Piano);
    for (Tick t : a) note(c, p, t, 240, 60);
    Track& s = track(c, "Strings", TrackRole::Strings);
    for (Tick t : b) note(c, s, t, 240, 67);
    return c;
}
int beatSync() {
    std::vector<Tick> eight, alt, late;
    for (int k = 0; k < 8; ++k) {
        eight.push_back(k * Q);
        late.push_back(k * Q + 30);
        if (k % 2 == 0) alt.push_back(k * Q);
    }
    CHECK(findMetricSpec("rhythm.cross_track_beat_sync")->source.find("2603.01101") != std::string::npos);
    const Composition same = twoParts(eight, eight);
    auto sync = get(same, "rhythm.cross_track_beat_sync");
    auto disp = get(same, "rhythm.cross_track_beat_dispersion");
    CHECK(known(sync) && near(sync->raw, 1.0) && known(disp) && near(disp->raw, 0.0));
    // Planted failure: the kick-bass pair is not needed (no kick, no bass: that metric is unknown, this one is not).
    CHECK(unknown(get(same, "groove.kick_bass_alignment")));
    auto half = get(twoParts(eight, alt), "rhythm.cross_track_beat_sync");
    CHECK(known(half) && near(half->raw, 0.5));
    const Composition lateSong = twoParts(eight, late);
    auto ls = get(lateSong, "rhythm.cross_track_beat_sync");
    auto ld = get(lateSong, "rhythm.cross_track_beat_dispersion");
    CHECK(known(ls) && near(ls->raw, 1.0) && known(ld) && near(ld->raw, 0.03125) && near(ld->value, 0.25));
    std::printf("CBS same %.4f half %.4f late %.4f; CBD same %.4f late %.5f\n", sync->raw, half->raw, ls->raw, disp->raw, ld->raw);
    Composition one = base();
    Track& p = track(one, "Piano", TrackRole::Piano);
    for (Tick t : eight) note(one, p, t, 240, 60);
    CHECK(unknown(get(one, "rhythm.cross_track_beat_sync")) && unknown(get(one, "rhythm.cross_track_beat_dispersion")));
    return 0;
}

// ---- MG-1252 ----
Composition eighths(int count) {
    Composition c = base();
    Track& lead = track(c, "Lead", TrackRole::Lead);
    for (int k = 0; k < count; ++k) note(c, lead, k * 240, 200, 60 + (k % 5));
    return c;
}
std::optional<Composition> roundTrip(const Composition& c) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    auto smf = midi::readSmf(bytes);
    if (!smf.ok()) return std::nullopt;
    midi::ImportReport rep;
    auto back = midi::smfToComposition(smf.value(), rep);
    if (!back.ok()) return std::nullopt;
    return back.value();
}
int swingRatio() {
    const std::string id = "rhythm.measured_swing_ratio";
    CHECK(findMetricSpec(id)->source.find("10.1038/s42005-022-00995-z") != std::string::npos);
    Composition straight = eighths(32);  // 4 bars of straight eighths
    Composition swung = straight;
    auto sw = gen::swingNotes(swung.tracks[0].notes, swung.timeMap, 0.66);
    CHECK(sw.ok());
    swung.tracks[0].notes = sw.value();
    auto exported = roundTrip(swung);
    CHECK(exported.has_value());
    auto m = get(*exported, id);
    CHECK(known(m) && std::fabs(m->raw - 2.0) < 0.1);
    CHECK(near(m->raw, 317.0 / 163.0, 1e-9));
    // Planted failure: declared metadata is never read. Straight notes declaring 0.66 measure 1:1 ...
    Composition declared = straight;
    declared.metadata["analysis.swing"] = "0.66";
    auto st = get(declared, id);
    CHECK(known(st) && near(st->raw, 1.0) && near(st->value, 0.0));
    // ... and swung notes declaring 0.5 still measure the swing.
    Composition swungDeclaredStraight = *exported;
    swungDeclaredStraight.metadata["analysis.swing"] = "0.5";
    auto sd = get(swungDeclaredStraight, id);
    CHECK(known(sd) && near(sd->raw, m->raw));
    std::printf("swing 0.66 after SMF round trip: ratio %.4f; straight with metadata 0.66: %.4f\n", m->raw, st->raw);
    CHECK(unknown(get(eighths(7), id)));  // three eighth pairs
    return 0;
}

// ---- MG-1253 ----
void section(Composition& c, const std::string& label, int startBar, int bars) {
    Section s;
    s.label = label;
    s.startBar = startBar;
    s.bars = bars;
    c.sections.push_back(s);
}
// One two-bar section per letter, a four-note phrase on Lead and a held bass note. Every section has the same label, so a
// reader of labels would call each transition a repeat.
Composition formSong(const std::string& form) {
    Composition c = base();
    Track& lead = track(c, "Lead", TrackRole::Lead);
    Track& bass = track(c, "Bass", TrackRole::Bass, 1);
    for (std::size_t i = 0; i < form.size(); ++i) {
        const int bar = static_cast<int>(i) * 2;
        const Tick at = static_cast<Tick>(bar) * BAR;
        section(c, "part", bar, 2);
        if (form[i] == '-') continue;  // silent section
        const int shift = form[i] - 'A';
        for (int k = 0; k < 4; ++k) note(c, lead, at + k * 2 * Q, Q, 60 + (k * 2 + shift * k) % 11);
        note(c, bass, at, BAR, 36 + shift * 5);
    }
    return c;
}
int sectionRepeat() {
    const std::string id = "form.section_exact_repeat_share";
    const MetricSpec* spec = findMetricSpec(id);
    CHECK(spec && spec->family == "literature" && spec->source.find("arXiv:2010.07518") != std::string::npos);
    auto value = [&](const Composition& c) { auto m = get(c, id); return known(m) ? m->raw : -1.0; };
    auto aab = get(formSong("AAB"), id);
    CHECK(known(aab) && near(aab->raw, 0.5) && near(aab->value, 0.5));
    CHECK(aab->explanation.find("1 of 2") != std::string::npos);
    // Planted failure: the third section of A B A repeats an earlier section, not the previous one.
    CHECK(near(value(formSong("ABA")), 0.0));
    CHECK(near(value(formSong("AAA")), 1.0));
    // Near repeats are no repeats: one pitch, one length, the whole section a semitone up.
    Composition pitch = formSong("AA");
    CHECK(near(value(pitch), 1.0));
    pitch.tracks[0].notes[5].pitch += 1;
    CHECK(near(value(pitch), 0.0));
    Composition length = formSong("AA");
    length.tracks[0].notes[5].duration += 60;
    CHECK(near(value(length), 0.0));
    Composition moved = formSong("AA");
    for (auto& t : moved.tracks)
        for (auto& n : t.notes)
            if (n.start >= 2 * BAR) n.pitch += 1;
    CHECK(near(value(moved), 0.0));
    // The same notes in a longer section, or in bars of another length, are no repeat.
    Composition longer = formSong("AA");
    longer.sections[1].bars = 3;
    CHECK(near(value(longer), 0.0));
    Composition metre = formSong("AA");
    metre.timeMap.setMeter(3, 3, 4);
    CHECK(near(value(metre), 0.0));
    // Loudness and drums are not compared.
    Composition loud = formSong("AA");
    loud.tracks[0].notes[5].velocity = 40;
    Track& drums = track(loud, "Drums", TrackRole::Drums, 9);
    note(loud, drums, 2 * BAR, Q, 36);
    CHECK(near(value(loud), 1.0));
    // Silence: two silent sections are not compared; one silent side is compared and is no repeat.
    CHECK(near(value(formSong("AA--")), 0.5));
    // Stored order does not matter, start bars do.
    Composition stored = formSong("AAB");
    std::swap(stored.sections[0], stored.sections[2]);
    CHECK(near(value(stored), 0.5));
    // Unknown cases carry a reason.
    for (const std::string& form : {std::string("A"), std::string(), std::string("--")}) {
        auto m = get(formSong(form), id);
        CHECK(unknown(m) && !m->explanation.empty());
    }
    std::printf("section repeat share: AAB %.4f\n", aab->raw);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(literature_metrics_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int r = 1;
    if (mode == "onset_chord_tones") r = onsetChordTones();
    else if (mode == "anchoring_index") r = anchoringIndex();
    else if (mode == "structureness") r = structureness();
    else if (mode == "beat_sync") r = beatSync();
    else if (mode == "swing_ratio") r = swingRatio();
    else if (mode == "section_repeat") r = sectionRepeat();
    else std::fprintf(stderr, "literature_metrics_check: unknown mode '%s'\n", mode.c_str());
    if (r == 0) std::printf("literature_metrics_check: OK (%s)\n", mode.c_str());
    return r;
}
