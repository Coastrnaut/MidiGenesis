// MG-2592 (extends MG-620) acceptance checks, planted songs only, offline.
//   ac01 (US1): the chord-beat share judges the note sounding at each chord change against the new chord.
//   ac03 (US2): the section rows judge each section's notes in that section's key.
//   ac02 / ac04 (US3): FOLLOW HARMONY ... RELATIVE (added with US3).
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/chord_beat_fit.h"
#include "midigenesis/analysis/metric_registry.h"

using namespace mg;

namespace {

int g_failures = 0;
void expect(bool cond, const std::string& what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++g_failures;
    }
}
bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

constexpr Tick Q = 480;

ChordEvent chord(Tick start, Tick len, int root, std::vector<int> pcs, const char* symbol) {
    ChordEvent e;
    e.start = start;
    e.duration = len;
    e.root = root;
    e.pitchClasses = std::move(pcs);
    e.symbol = symbol;
    return e;
}
Track track(const char* name, TrackRole role) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = role == TrackRole::Bass ? 1 : 0;
    return t;
}
void note(Track& t, Tick start, Tick len, int pitch) {
    Note n;
    n.start = start;
    n.duration = len;
    n.pitch = pitch;
    t.notes.push_back(n);
}
Json adherence(const Composition& c) {
    analysis::InstrumentPlan p;
    p.realised = c;
    auto r = analysis::adherenceInstrumentJson(nullptr, p, c);
    if (!r.ok()) {
        expect(false, "adherence report: " + r.error().code + " " + r.error().message);
        return Json::object();
    }
    return r.value();
}

// Chords change on beat 2 of every bar (C from bar 1 beat 1, then F, C, F, C from beat 2 of bars 1..4); the melody plays
// a tone of the old chord on beat 1 for two beats, so it sounds across each change; FILL never sounds at a change.
Composition chordBeatSong() {
    Composition c;
    c.timeMap = TimeMap(480);
    c.chords.push_back(chord(0, Q, 0, {0, 4, 7}, "C"));
    for (int bar = 0; bar < 4; ++bar) {
        const bool f = bar % 2 == 0;
        c.chords.push_back(f ? chord(bar * 4 * Q + Q, 4 * Q, 5, {5, 9, 0}, "F") : chord(bar * 4 * Q + Q, 4 * Q, 0, {0, 4, 7}, "C"));
    }
    Track lead = track("LEAD", TrackRole::Lead), fill = track("FILL", TrackRole::Piano);
    for (int bar = 0; bar < 4; ++bar) {
        note(lead, bar * 4 * Q, 2 * Q, bar % 2 == 0 ? 64 : 69);  // E over C (not in F), A over F (not in C)
        note(fill, bar * 4 * Q + 2 * Q, Q, 67);
    }
    c.tracks = {lead, fill};
    return c;
}

void ac01() {
    const Composition c = chordBeatSong();
    const auto fit = analysis::chordBeatAndSectionScaleFit(c, analysis::harmonicSettingsFrom(c));
    expect(fit.tracks.size() == 2, "two pitched tracks");
    if (fit.tracks.size() == 2) {
        const auto& lead = fit.tracks[0];
        expect(lead.track == "LEAD" && lead.changes == 4, "LEAD counts the four chord changes");
        expect(lead.chordTones && near(*lead.chordTones, 0.0), "LEAD chord-beat share 0.0 against the new chord");
        expect(lead.reason.empty(), "LEAD has no reason");
        const auto& f = fit.tracks[1];
        expect(!f.chordTones && f.changes == 0 && f.reason == "no note at any chord change", "FILL: null, no note at any chord change");
    }
    // The onset reading is unchanged: the strong-beat share stays 1.0.
    const auto onset = analysis::melodyChordFitByTrack(c, analysis::harmonicSettingsFrom(c));
    expect(!onset.empty() && onset[0].strongBeatChordTones && near(*onset[0].strongBeatChordTones, 1.0), "strong-beat share 1.0");
    const Json j = adherence(c);
    const Json& row = j["chord_fit"]["tracks"].asArray().empty() ? Json() : j["chord_fit"]["tracks"].asArray()[0];
    expect(row["chord_beat_chord_tones"].isNumber() && near(row["chord_beat_chord_tones"].asDouble(), 0.0), "report: chord_beat_chord_tones 0.0");
    expect(row["chord_beat_changes"].asInt() == 4, "report: chord_beat_changes 4");
    expect(row["chord_beat_reason"].isNull(), "report: chord_beat_reason null");
    expect(row["strong_beat_chord_tones"].isNumber() && near(row["strong_beat_chord_tones"].asDouble(), 1.0), "report: strong_beat_chord_tones 1.0");
    // No chord map.
    Composition bare = c;
    bare.chords.clear();
    const auto none = analysis::chordBeatAndSectionScaleFit(bare, analysis::harmonicSettingsFrom(bare));
    expect(!none.tracks.empty() && !none.tracks[0].chordTones && none.tracks[0].reason == "no chord map", "no chord map: null with reason");
    const Json jb = adherence(bare);
    expect(jb["chord_fit"]["tracks"].asArray()[0]["chord_beat_reason"].asString() == "no chord map", "report: no chord map");
}

// C major song; KEY_CHANGE to E major at section B (bars 5-8); the melody of B plays the E major scale (G#, C# among it).
Composition keyChangeSong() {
    Composition c;
    c.timeMap = TimeMap(480);
    c.key = KeySignature{0, "major"};
    c.keyChanges.push_back(KeyChange{4, KeySignature{4, "major"}});
    Section a, b;
    a.label = "A"; a.type = "verse"; a.startBar = 0; a.bars = 4;
    b.label = "B"; b.type = "chorus"; b.startBar = 4; b.bars = 4;
    c.sections = {a, b};
    Track lead = track("LEAD", TrackRole::Lead);
    const int cmaj[] = {60, 62, 64, 65, 67, 69, 71, 72};
    const int emaj[] = {64, 66, 68, 69, 71, 73, 75, 76};
    for (int i = 0; i < 8; ++i) {
        note(lead, i * 2 * Q, 2 * Q, cmaj[i]);
        note(lead, 16 * Q + i * 2 * Q, 2 * Q, emaj[i]);
    }
    c.tracks = {lead};
    return c;
}

void ac03() {
    const Composition c = keyChangeSong();
    const auto fit = analysis::chordBeatAndSectionScaleFit(c, analysis::harmonicSettingsFrom(c));
    expect(fit.sections.size() == 2, "two section rows");
    if (fit.sections.size() == 2) {
        const auto& b = fit.sections[1];
        expect(b.section == "B" && b.firstBar == 5 && b.lastBar == 8, "row B bars 5-8");
        expect(b.key == "E major" && b.keySource == "key_change", "row B key E major from the key change, got " + b.key + " / " + b.keySource);
        expect(!b.tracks.empty() && b.tracks[0].inScaleTime && near(*b.tracks[0].inScaleTime, 1.0), "row B in scale 1.0");
        const auto& a = fit.sections[0];
        expect(!a.tracks.empty() && a.tracks[0].inScaleTime && near(*a.tracks[0].inScaleTime, 1.0), "row A in scale 1.0");
    }
    // The song-level share still reads the song key: G#, C#, D# and F# of B are out of C major.
    const auto onset = analysis::melodyChordFitByTrack(c, analysis::harmonicSettingsFrom(c));
    expect(!onset.empty() && near(onset[0].inScaleTime, 12.0 / 16.0), "song-level in_scale_time unchanged (0.75)");
    const Json j = adherence(c);
    const auto& rows = j["chord_fit"]["sections"].asArray();
    expect(rows.size() == 2 && rows[1]["key"].asString() == "E major" && rows[1]["key_source"].asString() == "key_change" &&
               near(rows[1]["tracks"].asArray()[0]["in_scale_time"].asDouble(), 1.0),
           "report: sections[B] E major 1.0");
    expect(near(j["chord_fit"]["tracks"].asArray()[0]["in_scale_time"].asDouble(), 0.75), "report: song in_scale_time 0.75");

    // One key: the section rows equal the song-key share.
    Composition one = c;
    one.keyChanges.clear();
    for (auto& n : one.tracks[0].notes)
        if (n.start >= 16 * Q) n.pitch -= 4;  // B now plays C major too, with one C# held one beat
    one.tracks[0].notes.back().pitch = 61;
    one.tracks[0].notes.back().duration = Q;
    const auto f1 = analysis::chordBeatAndSectionScaleFit(one, analysis::harmonicSettingsFrom(one));
    const auto o1 = analysis::melodyChordFitByTrack(one, analysis::harmonicSettingsFrom(one));
    double total = 0, in = 0;
    for (const auto& r : f1.sections) {
        for (const auto& n : one.tracks[0].notes) {
            const Tick a0 = one.timeMap.barToTick(r.firstBar - 1), b0 = one.timeMap.barToTick(r.lastBar);
            if (n.start >= a0 && n.start < b0) total += double(n.duration);
        }
        if (!r.tracks.empty() && r.tracks[0].inScaleTime) {
            for (const auto& n : one.tracks[0].notes) {
                const Tick a0 = one.timeMap.barToTick(r.firstBar - 1), b0 = one.timeMap.barToTick(r.lastBar);
                if (n.start >= a0 && n.start < b0) in += *r.tracks[0].inScaleTime * double(n.duration);
            }
        }
    }
    expect(f1.sections.size() == 2 && total > 0 && !o1.empty() && std::fabs(in / total - o1[0].inScaleTime) < 1e-9,
           "one key: section rows add up to the song-key share");

    // No sections: 8-bar windows.
    Composition win = c;
    win.sections.clear();
    win.keyChanges.clear();
    for (int i = 0; i < 16; ++i) note(win.tracks[0], 32 * Q + i * 4 * Q, Q, 60 + (i % 3) * 4);
    const auto fw = analysis::chordBeatAndSectionScaleFit(win, analysis::harmonicSettingsFrom(win));
    expect(fw.sections.size() >= 2 && fw.sections[0].section == "window 1" && fw.sections[0].firstBar == 1 && fw.sections[0].lastBar == 8,
           "no sections: 8-bar windows");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2592_harmony_relative_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") ac01();
    else if (mode == "ac03") ac03();
    else {
        std::fprintf(stderr, "usage: mg2592_harmony_relative_check ac01|ac02|ac03|ac04\n");
        return 2;
    }
    if (g_failures) {
        std::fprintf(stderr, "mg2592_harmony_relative_check %s: %d failure(s)\n", mode.c_str(), g_failures);
        return 1;
    }
    std::printf("mg2592_harmony_relative_check: OK\n");
    return 0;
}
