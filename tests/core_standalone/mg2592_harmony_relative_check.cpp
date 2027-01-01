// MG-2592 (extends MG-620) acceptance checks, planted songs only, offline.
//   ac01 (US1): the chord-beat share judges the note sounding at each chord change against the new chord.
//   ac03 (US2): the section rows judge each section's notes in that section's key.
//   ac02 / ac04 (US3): FOLLOW HARMONY ... RELATIVE (added with US3).
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/chord_beat_fit.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/theme_follow.h"

#include <fstream>
#include <sstream>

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

// ---------------- US3: FOLLOW HARMONY ... RELATIVE ----------------

std::string followPlan(const std::string& mode, const std::string& motif = "C5 E5 G5 A5") {
    return "MGL 1\nCOMPOSITION \"Relative\"\nPPQ 480\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 2 BARS\nHARMONY { A | G7 }\n"
           "THEME M { MOTIF " + motif + "; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK LEAD { ROLE LEAD; THEME M; FOLLOW HARMONY main " + mode + " }\n";
}

std::vector<int> leadPitches(const std::string& text) {
    std::vector<int> out;
    auto p = mgl::parseText(text);
    if (!p.ok()) {
        expect(false, "plan parses: " + (p.diagnostics.empty() ? std::string() : p.diagnostics[0].message));
        return out;
    }
    auto c = mgl::compile(*p.document);
    if (!c.ok()) {
        expect(false, "plan compiles: " + (c.diagnostics.empty() ? std::string() : c.diagnostics[0].message));
        return out;
    }
    for (const auto& t : c.composition->tracks)
        if (t.name == "LEAD") {
            auto notes = t.notes;
            std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
            for (const auto& n : notes) out.push_back(n.pitch);
        }
    return out;
}

void ac02() {
    // A major is outside C major: roles land on its tones (C#), TRANSPOSE keeps the scale's minor third (C).
    const auto rel = leadPitches(followPlan("RELATIVE"));
    const std::vector<int> wantRel{69, 73, 76, 77, 67, 71, 74, 76};  // A4 C#5 E5 F5 | G4 B4 D5 E5
    expect(rel == wantRel, "RELATIVE over | A | G7 | gives A C# E F and G B D E");
    const auto tr = leadPitches(followPlan("TRANSPOSE"));
    const std::vector<int> wantTr{69, 72, 76, 77, 67, 71, 74, 76};  // A4 C5 E5 F5 | G4 B4 D5 E5
    expect(tr == wantTr, "TRANSPOSE gives A C E F (diatonic steps C->A) and G B D E");
    expect(rel != tr, "RELATIVE differs from TRANSPOSE over a chord outside the key");
    // A seventh role (B over C major) over a triad lands on the root an octave up; over G7 on its own seventh F.
    const auto sev = leadPitches(followPlan("RELATIVE", "C5 E5 G5 B5"));
    expect(sev.size() == 8 && sev[3] == 81 && sev[7] == 77, "seventh role: A5 over A (triad), F5 over G7");
    // Direct: a note over no chord stays; a chromatic note keeps its semitones from the preceding role note.
    std::vector<Note> notes(3);
    notes[0].start = 0; notes[0].pitch = 72;          // C5, root role
    notes[1].start = 480; notes[1].pitch = 73;        // C#5, chromatic: +1 from the root
    notes[2].start = 4 * 480; notes[2].pitch = 64;    // E4 over no chord
    ChordEvent a;
    a.start = 0; a.duration = 4 * 480; a.root = 9; a.pitchClasses = {9, 1, 4};
    auto tp = mgl::parseText(followPlan("RELATIVE"));
    const auto tr0 = mgl::buildTimeline(*tp.document);
    if (!tr0.ok()) { expect(false, "timeline"); return; }
    const mgl::MusicalTimeline& tl = *tr0.timeline;
    mgl::followHarmony(notes, {a}, tl, KeySignature{0, "major"}, mgl::FollowMode::Relative);
    expect(notes[0].pitch == 69 && notes[1].pitch == 70 && notes[2].pitch == 64, "chromatic +1 from the realised root; no chord: unchanged");
}

// A locked note, and every note of a locked track, keeps its pitch when the plan asks for RELATIVE (FR-004, PF-3).
void ac02Locks() {
    auto before = mgl::parseText(followPlan("TRANSPOSE"));
    auto after = mgl::parseText(followPlan("RELATIVE"));
    if (!before.ok() || !after.ok()) return expect(false, "the two plans parse");
    const auto first = mgl::compile(*before.document);
    if (!first.ok() || first.composition->tracks.size() != 1) return expect(false, "the plan with TRANSPOSE compiles");
    auto lead = [](const Composition& c) {
        std::vector<Note> n = c.tracks[0].notes;
        std::stable_sort(n.begin(), n.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        return n;
    };
    // The second note is C5 with TRANSPOSE and would be C#5 with RELATIVE.
    Composition base = *first.composition;
    for (Note& n : base.tracks[0].notes) n.locked = n.start == 480;
    mgl::CompileOptions o;
    o.base = &base;
    const auto kept = mgl::compile(*after.document, o);
    if (!kept.ok()) return expect(false, "RELATIVE over a song with a locked note compiles");
    int lockedNotes = 0;
    std::vector<int> others;
    for (const Note& n : lead(*kept.composition)) {
        if (n.locked) {
            ++lockedNotes;
            expect(n.start == 480 && n.pitch == 72, "the locked note keeps its place and its pitch C5, got " + std::to_string(n.pitch));
        } else if (n.start != 480) {
            others.push_back(n.pitch);
        }
    }
    expect(lockedNotes == 1, "the locked note is still there, once");
    expect(others == std::vector<int>{69, 76, 77, 67, 71, 74, 76}, "the notes that are not locked follow with RELATIVE");
    // The whole track locked: not one note changes.
    Composition whole = *first.composition;
    whole.tracks[0].locked = true;
    o.base = &whole;
    const auto same = mgl::compile(*after.document, o);
    expect(same.ok() && lead(*same.composition) == lead(whole), "a locked track keeps every note under RELATIVE");
}

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// T016: the guide and the warning of a FOLLOW HARMONY without effect name all three modes. The reference of revision 10 keeps its words.
void ac04Words() {
    for (const auto& guide : {mgl::modelReference(), mgl::modelReferenceLintClean()}) {
        expect(guide.find("`FOLLOW HARMONY [name [SNAP|TRANSPOSE|RELATIVE]]`") != std::string::npos, "the guide shows the three modes");
        const auto first = guide.find("RELATIVE");
        expect(first != std::string::npos && guide.find("RELATIVE ", first + 1) != std::string::npos, "the guide says what RELATIVE does");
    }
    expect(mgl::modelReferenceRevision10().find("RELATIVE") == std::string::npos, "the reference of revision 10 is not changed");
    std::string plan = followPlan("RELATIVE");
    const std::string theme = "THEME M; FOLLOW";
    plan.replace(plan.find(theme), theme.size(), "ENGINE contour_arch; FOLLOW");  // on an ENGINE track the mode changes nothing
    const auto p = mgl::parseText(plan);
    if (!p.ok()) return expect(false, "the plan with an ENGINE parses");
    bool warned = false;
    for (const auto& d : mgl::compile(*p.document).diagnostics) {
        if (d.code != "mgl.compile.no_effect" || d.message.find("FOLLOW HARMONY has no effect") == std::string::npos) continue;
        warned = true;
        expect(d.message.find("SNAP, TRANSPOSE and RELATIVE apply to THEME tracks only") != std::string::npos, "the warning names RELATIVE: " + d.message);
        expect(d.hint.find("follows with SNAP, TRANSPOSE or RELATIVE") != std::string::npos, "the hint names RELATIVE: " + d.hint);
    }
    expect(warned, "FOLLOW HARMONY main RELATIVE on an ENGINE track warns");
}

void ac04(const std::string& fixtures) {
    ac04Words();
    auto p = mgl::parseText(followPlan("RELATIVE"));
    expect(p.ok() && p.document->tracks.size() == 1 && p.document->tracks[0].follow && p.document->tracks[0].follow->mode &&
               *p.document->tracks[0].follow->mode == mgl::FollowMode::Relative,
           "parse FOLLOW HARMONY main RELATIVE");
    auto f = mgl::formatSource(followPlan("RELATIVE"), mgl::OutputForm::Text);
    expect(f.ok() && f.text->find("FOLLOW HARMONY main RELATIVE") != std::string::npos, "the formatter writes RELATIVE");
    auto j = mgl::formatSource(followPlan("RELATIVE"), mgl::OutputForm::Json);
    expect(j.ok() && j.text->find("\"mode\": \"relative\"") != std::string::npos, "JSON mode relative");
    if (j.ok()) {
        auto back = mgl::loadJson(*j.text);
        expect(back.ok() && back.document->tracks[0].follow->mode == mgl::FollowMode::Relative, "JSON round trip keeps relative");
    }
    auto bad = mgl::parseText(followPlan("SIDEWAYS"));
    expect(!bad.ok(), "an unknown mode word is refused");
    // Plans without RELATIVE compile byte-identically to the build before MG-2592 (hashes recorded from it).
    std::istringstream pins(readFile(fixtures + "/mg2592/follow_pins.sha256"));
    std::string line;
    int checked = 0;
    while (std::getline(pins, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto sp = line.find("  ");
        if (sp == std::string::npos) continue;
        const std::string want = line.substr(0, sp), rel = line.substr(sp + 2);
        auto pp = mgl::parseText(readFile(fixtures + "/" + rel));
        if (!pp.ok()) { expect(false, rel + " parses"); continue; }
        auto c = mgl::compile(*pp.document);
        if (!c.ok()) { expect(false, rel + " compiles"); continue; }
        const auto bytes = midi::writeSmf(midi::compositionToSmf(*c.composition));
        const std::string got = sha256Hex(bytes);
        expect(got == want, rel + " compiles byte-identically (got " + got + ")");
        ++checked;
    }
    expect(checked >= 3, "at least three pinned plans checked");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2592_harmony_relative_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") ac01();
    else if (mode == "ac03") ac03();
    else if (mode == "ac02") {
        ac02();
        ac02Locks();
    }
    else if (mode == "ac04" && argc > 2) ac04(argv[2]);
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
