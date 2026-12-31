// MG-3056: rests and shortened notes are reported apart. MG-2999: pedal, gate and overlap are counted. One case for each CTest entry; the parts are made up for this test.
// MG-3378 (cases durations, planted): note time, pedal-sustained time and the arrangement length are reported apart, in
// beats and seconds; a checker rejects four planted wrong reports (D1 pedal inside note time, D2 arrangement from the last
// note end, D3 one summed field, D4 the hanging-note finding with its imported length given as the arrangement length).
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/playing_report.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/shell/inspector.h"

using namespace mg;

#define PR_CHECK(x) do { if (!(x)) { std::printf("playing_report_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480;

// Eight bars of 4/4 with one part.
Composition songOf(const std::vector<Note>& notes) {
    Composition c;
    c.sections.push_back({"A", "verse", 0, 8});
    Track t;
    t.name = "GUITAR";
    t.role = TrackRole::Guitar;
    t.notes = notes;
    c.tracks.push_back(t);
    return c;
}

Note noteAt(Tick start, Tick length, int pitch = 60) {
    Note n;
    n.start = start;
    n.duration = length;
    n.pitch = pitch;
    return n;
}

// One note on each of the 32 beats.
std::vector<Note> everyBeat(Tick length) {
    std::vector<Note> notes;
    for (int i = 0; i < 32; ++i) notes.push_back(noteAt(i * kBeat, length, 60 + i % 5));
    return notes;
}

bool near(double a, double b) { return std::fabs(a - b) < 0.001; }
analysis::PlayingTrack measured(const Composition& c) { return analysis::playingReport(c).tracks.at(0); }
bool wholeTime(const analysis::PlayingTrack& t) { return near(t.sounding + t.pedalHeld + t.shortened + t.rest, 1.0); }

int restsAndShortenedNotes() {
    // Short notes on every beat: no rest between them; the half beat after the last note is rest.
    const auto staccato = measured(songOf(everyBeat(kBeat / 2)));
    PR_CHECK(near(staccato.sounding, 0.5) && near(staccato.shortened, 31.0 / 64) && near(staccato.rest, 1.0 / 64));
    PR_CHECK(staccato.shortenedNotes == 31 && staccato.rests == 1 && wholeTime(staccato));

    // A bar of tied notes and a silent bar in turn: the same share of silence, and all of it is rest.
    std::vector<Note> phrases;
    for (const auto& n : everyBeat(kBeat))
        if ((n.start / (4 * kBeat)) % 2 == 0) phrases.push_back(n);
    const auto pausing = measured(songOf(phrases));
    PR_CHECK(near(pausing.sounding, 0.5) && near(pausing.rest, 0.5) && near(pausing.shortened, 0.0));
    PR_CHECK(pausing.rests == 4 && pausing.shortenedNotes == 0 && near(pausing.longestRestBeats, 4.0) && wholeTime(pausing));
    // A report that swaps the two groups, or puts them together, cannot give both results above.
    PR_CHECK(staccato.shortened > staccato.rest && pausing.rest > pausing.shortened);

    // The border: three quarters of a beat of silence after a quarter of sound is a rest, after equal length it is not.
    const auto shortThenSilent = measured(songOf(everyBeat(kBeat / 4)));
    PR_CHECK(near(shortThenSilent.shortened, 0.0) && shortThenSilent.rests == 32);

    // A held pedal fills the silence.
    Composition pedalled = songOf(everyBeat(kBeat / 2));
    pedalled.tracks[0].controls.push_back({0, ControlType::ControlChange, 64, 127});
    const auto held = measured(pedalled);
    PR_CHECK(near(held.pedalHeld, 0.5) && near(held.shortened, 0.0) && near(held.rest, 0.0) && held.rests == 0 && wholeTime(held));

    // Nothing to play is all rest; a song without length has no shares; drums are named as left out.
    PR_CHECK(near(measured(songOf({})).rest, 1.0));
    PR_CHECK(analysis::playingReport(Composition{}).empty());
    Composition drums = songOf(everyBeat(kBeat));
    drums.tracks[0].role = TrackRole::Drums;
    PR_CHECK(analysis::playingReport(drums).tracks.empty() && analysis::playingReport(drums).leftOut == std::vector<std::string>{"GUITAR"});

    // A range counts only its own time: bar 2 of the pausing part is silent.
    analysis::PlayingScope bar2;
    bar2.from = 4 * kBeat;
    bar2.to = 8 * kBeat;
    PR_CHECK(near(analysis::playingReport(songOf(phrases), bar2).tracks.at(0).rest, 1.0));

    // A note that ends exactly at the end of the song leaves no rest behind it.
    const auto tied = measured(songOf(everyBeat(kBeat)));
    PR_CHECK(near(tied.sounding, 1.0) && near(tied.rest, 0.0) && tied.rests == 0 && wholeTime(tied));
    analysis::PlayingScope beat1;  // and the same at the end of a range
    beat1.from = 0;
    beat1.to = kBeat;
    const auto oneBeat = analysis::playingReport(songOf(everyBeat(kBeat)), beat1).tracks.at(0);
    PR_CHECK(oneBeat.notes == 1 && near(oneBeat.sounding, 1.0) && oneBeat.rests == 0);

    const Json j = analysis::playingReportToJson(analysis::playingReport(songOf(phrases)));
    PR_CHECK(j["bounds"]["rest_from_beats"].asDouble() == 1.0 && j["bounds"]["kind"].asString() == "convention, not measured");
    PR_CHECK(j["about"].asString().find("add up to 1") != std::string::npos);
    PR_CHECK(near(j["tracks"].asArray().at(0)["rest"].asDouble(), 0.5));
    PR_CHECK(analysis::playingReportText(analysis::playingReport(songOf(phrases))).find("GUITAR: sounds 50%, rests 50%, shortened notes 0%") == 0);
    return 0;
}

// MG-2999
int pedalGateAndOverlap() {
    const auto half = measured(songOf(everyBeat(kBeat / 2)));
    PR_CHECK(half.gate && near(half.gate->lowest, 0.5) && near(half.gate->middle, 0.5) && near(half.gate->highest, 0.5));
    PR_CHECK(half.shortGates == 0 && half.overlaps == 0 && half.pedalPresses == 0 && near(half.pedalShare, 0.0));
    PR_CHECK(measured(songOf(everyBeat(kBeat / 4))).shortGates == 31);  // the last note has no next one

    // Every note runs a quarter of a beat into the next one; the pitches differ, then they are all the same.
    const auto smeared = measured(songOf(everyBeat(kBeat + kBeat / 4)));
    PR_CHECK(smeared.overlaps == 31 && smeared.samePitchOverlaps == 0 && near(smeared.gate->middle, 1.25));
    auto samePitch = everyBeat(kBeat + kBeat / 4);
    for (auto& n : samePitch) n.pitch = 60;
    PR_CHECK(measured(songOf(samePitch)).samePitchOverlaps == 31);

    // A chord is no overlap, and its longest note makes the gate.
    auto chords = everyBeat(kBeat);
    for (int i = 0; i < 32; ++i) chords.push_back(noteAt(i * kBeat, kBeat / 2, 72));
    const auto chordal = measured(songOf(chords));
    PR_CHECK(chordal.overlaps == 0 && near(chordal.gate->lowest, 1.0) && near(chordal.gate->highest, 1.0));

    for (std::size_t i = 32; i < chords.size(); ++i) chords[i].start += 12;  // strummed: the upper note comes a little later
    const auto strummed = measured(songOf(chords));
    PR_CHECK(strummed.overlaps == 0 && near(strummed.gate->highest, 1.0));

    // Two presses of eight beats each; a repeated value is no new press.
    Composition pedalled = songOf(everyBeat(kBeat));
    const auto pedalAt = [&](Tick beat, int value) { pedalled.tracks[0].controls.push_back({beat * kBeat, ControlType::ControlChange, 64, value}); };
    pedalAt(0, 127);
    pedalAt(4, 100);
    pedalAt(8, 0);
    pedalAt(16, 64);
    pedalAt(24, 63);
    const auto pressed = measured(pedalled);
    PR_CHECK(pressed.pedalPresses == 2 && near(pressed.pedalShare, 0.5));
    pedalled.tracks[0].controls.pop_back();  // never released: down to the end
    PR_CHECK(near(measured(pedalled).pedalShare, 0.75));

    // Pressed before the range: the pedal is down in it and counts once.
    analysis::PlayingScope bar2;
    bar2.from = 4 * kBeat;
    bar2.to = 8 * kBeat;
    Composition early = songOf(everyBeat(kBeat / 2));
    early.tracks[0].controls = {{0, ControlType::ControlChange, 64, 127}, {6 * kBeat, ControlType::ControlChange, 64, 0}};
    const auto ranged = analysis::playingReport(early, bar2).tracks.at(0);
    PR_CHECK(ranged.pedalPresses == 1 && near(ranged.pedalShare, 0.5) && near(ranged.pedalHeld, 0.25) && wholeTime(ranged));

    PR_CHECK(!measured(songOf({noteAt(0, kBeat)})).gate);  // unknown, not 0
    const Json alone = analysis::playingReportToJson(analysis::playingReport(songOf({noteAt(0, kBeat)})));
    PR_CHECK(!alone["tracks"].asArray().at(0).contains("gate"));
    PR_CHECK(alone["bounds"]["short_gate_below"].asDouble() == 0.5 && alone["bounds"]["tied_gate"].asDouble() == 1.0);
    const std::string text = analysis::playingReportText(analysis::playingReport(pedalled));
    PR_CHECK(text.find("Pedal: 2 times, 75% of the time") != std::string::npos && text.find("controller value 64") != std::string::npos);
    return 0;
}

// MG-3378: one piano note of four beats, the pedal down from the start to beat 6, eight bars of 4/4 at 120 bpm.
Composition pedalledPiano() {
    Composition c = songOf({noteAt(0, 4 * kBeat)});
    c.timeMap.setTempo(0, 120.0);
    c.tracks[0].name = "PIANO";
    c.tracks[0].role = TrackRole::Piano;
    c.tracks[0].controls = {{0, ControlType::ControlChange, 64, 127}, {6 * kBeat, ControlType::ControlChange, 64, 0}};
    return c;
}

// The checker of the planted cases: the separate fields agree with the hand-counted values, the four times add up to
// the arrangement, and no field holds a sum of note and pedal time.
int durationDefects(const Json& report, double noteBeats, double pedalBeats, double arrangementBeats) {
    int defects = 0;
    const Json& t = report["tracks"].asArray().at(0);
    if (!near(t["note_beats"].asDouble(), noteBeats)) ++defects;
    if (!near(t["pedal_sustained_beats"].asDouble(), pedalBeats)) ++defects;
    if (!near(report["arrangement_beats"].asDouble(), arrangementBeats)) ++defects;
    if (t["note_beats"].asDouble() + t["pedal_sustained_beats"].asDouble() > report["arrangement_beats"].asDouble() + 1e-9) ++defects;
    for (const auto& [key, value] : t.asObject())
        if (value.isNumber() && key != "note_beats" && key != "pedal_sustained_beats" && noteBeats > 0 && pedalBeats > 0 &&
            near(value.asDouble(), noteBeats + pedalBeats))
            ++defects;  // a summed duration
    return defects;
}

// The same for the durations of the located hanging-note finding.
int hangingDefects(const Json& durations, double imported, double repaired, double pedal, double arrangement) {
    int defects = 0;
    if (!near(durations["imported_beats"].asDouble(), imported)) ++defects;
    if (!near(durations["repaired_beats"].asDouble(), repaired)) ++defects;
    if (!near(durations["pedal_sustained_beats"].asDouble(), pedal)) ++defects;
    if (!near(durations["arrangement_beats"].asDouble(), arrangement)) ++defects;
    return defects;
}

int separateDurations() {
    const Composition c = pedalledPiano();
    const auto report = analysis::playingReport(c);
    const auto& t = report.tracks.at(0);
    PR_CHECK(near(t.noteBeats, 4) && near(t.pedalSustainedBeats, 2) && near(report.arrangementBeats, 32));
    PR_CHECK(near(t.noteSeconds, 2) && near(t.pedalSustainedSeconds, 1) && near(report.arrangementSeconds, 16));
    PR_CHECK(t.noteBeats + t.pedalSustainedBeats <= report.arrangementBeats);  // SC-001
    PR_CHECK(near(t.sounding, 4.0 / 32) && near(t.pedalHeld, 2.0 / 32) && wholeTime(t));  // the shares are unchanged

    // The section ends after the last note: the arrangement runs to the section end, not to the last note end.
    PR_CHECK(near(analysis::playingReport(songOf({noteAt(0, kBeat)})).arrangementBeats, 32));

    // A tempo change: 120 bpm for four beats, then 60 bpm.
    Composition slower = pedalledPiano();
    slower.timeMap.setTempo(4 * kBeat, 60.0);
    const auto s = analysis::playingReport(slower);
    PR_CHECK(near(s.tracks.at(0).noteSeconds, 2) && near(s.tracks.at(0).pedalSustainedSeconds, 2) && near(s.arrangementSeconds, 2 + 28));

    // The pedal down before the first note holds nothing: 0, while the pedal_held share of MG-3056 counts it.
    Composition before = songOf({noteAt(2 * kBeat, 2 * kBeat)});
    before.tracks[0].controls = {{0, ControlType::ControlChange, 64, 127}, {kBeat, ControlType::ControlChange, 64, 0}};
    const auto b = analysis::playingReport(before).tracks.at(0);
    PR_CHECK(near(b.pedalSustainedBeats, 0) && near(b.pedalSustainedSeconds, 0) && near(b.noteBeats, 2) && near(b.pedalHeld, 1.0 / 32));

    // A scope: bars 2-3 only.
    analysis::PlayingScope bars;
    bars.from = 4 * kBeat;
    bars.to = 12 * kBeat;
    const auto scoped = analysis::playingReport(c, bars);
    PR_CHECK(near(scoped.arrangementBeats, 8) && near(scoped.tracks.at(0).noteBeats, 0) && near(scoped.tracks.at(0).pedalSustainedBeats, 2));

    const Json j = analysis::playingReportToJson(report);
    const Json& jt = j["tracks"].asArray().at(0);
    PR_CHECK(near(jt["note_beats"].asDouble(), 4) && near(jt["note_seconds"].asDouble(), 2));
    PR_CHECK(near(jt["pedal_sustained_beats"].asDouble(), 2) && near(jt["pedal_sustained_seconds"].asDouble(), 1));
    PR_CHECK(near(j["arrangement_beats"].asDouble(), 32) && near(j["arrangement_seconds"].asDouble(), 16));
    PR_CHECK(j["about"].asString().find("apart") != std::string::npos);
    PR_CHECK(j["about"].asString().find("how long the pedal, already down when the last note ended, still holds it") != std::string::npos);
    PR_CHECK(durationDefects(j, 4, 2, 32) == 0);
    const std::string text = analysis::playingReportText(report);
    PR_CHECK(text.find("PIANO: sounds ") == 0);  // the existing sentence keeps its start
    PR_CHECK(text.find("notes sound 4 beats, the pedal holds 2 more; the arrangement is 32 beats.") != std::string::npos);
    return 0;
}

// FR-008 D5 to D8: a pedal that holds nothing counts 0; the state at the start of a scope comes from the whole track. The
// last number of each case is what a wrong rule gives: pedal_held, one that looks only inside the scope, or one that wants the
// pedal down before the tick where the note ends. D7 gives 2 with pedal_held as well: it only guards against the look inside the scope,
// and D8 is its pair, where pedal_held gives 2.
int pedalThatHoldsNothing() {
    struct Case { const char* name; Tick noteFrom, noteTo, down, up, scopeFrom; double want, wrong; };
    const std::vector<Case> cases = {
        {"D5 pressed after the note ended", 0, 4, 5, 7, 0, 0, 2},
        {"D6 down before the first note", 4, 8, 0, 6, 0, 0, 4},
        {"D7 held into the scope", 0, 4, 0, 6, 4, 2, 0},
        {"pressed as the note ends", 0, 4, 4, 7, 0, 3, 0},
        {"the scope starts in the held part", 0, 4, 0, 6, 5, 1, 0},
        {"D8 pressed after the note, down when the scope starts", 0, 4, 5, 8, 6, 0, 2},
    };
    for (const Case& k : cases) {
        Composition c = songOf({noteAt(k.noteFrom * kBeat, (k.noteTo - k.noteFrom) * kBeat)});
        c.timeMap.setTempo(0, 120.0);
        c.tracks[0].controls = {{k.down * kBeat, ControlType::ControlChange, 64, 127}, {k.up * kBeat, ControlType::ControlChange, 64, 0}};
        analysis::PlayingScope scope;
        scope.from = k.scopeFrom * kBeat;
        const auto t = analysis::playingReport(c, scope).tracks.at(0);
        if (!near(t.pedalSustainedBeats, k.want) || !near(t.pedalSustainedSeconds, k.want / 2) || near(t.pedalSustainedBeats, k.wrong)) {
            std::printf("playing_report_check: FAIL %s: %g beats, want %g\n", k.name, t.pedalSustainedBeats, k.want);
            return 1;
        }
    }
    // The pedal lifted between two notes and pressed again holds only until the lift; the next note is held anew.
    Composition two = songOf({noteAt(0, 2 * kBeat), noteAt(8 * kBeat, 2 * kBeat)});
    two.tracks[0].controls = {{0, ControlType::ControlChange, 64, 127}, {3 * kBeat, ControlType::ControlChange, 64, 0},
                              {4 * kBeat, ControlType::ControlChange, 64, 127}, {11 * kBeat, ControlType::ControlChange, 64, 0}};
    PR_CHECK(near(measured(two).pedalSustainedBeats, 1 + 1));
    return 0;
}

int plantedDurations() {
    if (const int failed = pedalThatHoldsNothing()) return failed;
    const Json good = analysis::playingReportToJson(analysis::playingReport(pedalledPiano()));
    PR_CHECK(durationDefects(good, 4, 2, 32) == 0);
    int rejected = 0;
    Json d1 = good;  // D1: pedal time counted inside note time
    {
        JsonArray tracks = d1["tracks"].asArray();
        tracks[0]["note_beats"] = Json(6.0);
        d1["tracks"] = Json(tracks);
    }
    if (durationDefects(d1, 4, 2, 32) > 0) ++rejected;
    Json d2 = good;  // D2: the arrangement taken from the last note end
    d2["arrangement_beats"] = Json(4.0);
    if (durationDefects(d2, 4, 2, 32) > 0) ++rejected;
    Json d3 = good;  // D3: one summed field
    {
        JsonArray tracks = d3["tracks"].asArray();
        tracks[0]["held_beats"] = Json(6.0);
        d3["tracks"] = Json(tracks);
    }
    if (durationDefects(d3, 4, 2, 32) > 0) ++rejected;
    // D4: the imported length reported as the arrangement length. The import closed the piano's note at beat 4; the repair
    // ends it after one beat, the pedal holds five more (to beat 6) and the song is 32 beats long.
    midi::ImportReport import;
    import.danglingNoteOns = 1;
    midi::ImportWarning open;
    open.code = "import.dangling_note_on";
    open.tick = 0;
    import.warnings.push_back(open);
    Json hanging;
    for (const auto& f : shell::inspectorFindings(pedalledPiano(), &import))
        if (f.code == "note.hanging") hanging = f.extra["durations"];
    PR_CHECK(hanging.isObject() && hangingDefects(hanging, 4, 1, 5, 32) == 0);
    Json d4 = hanging;
    d4["arrangement_beats"] = hanging["imported_beats"];
    if (hangingDefects(d4, 4, 1, 5, 32) > 0) ++rejected;
    PR_CHECK(rejected == 4);
    std::printf("playing_report_check planted: 4 of 4 rejected\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(playing_report_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "playing_report") failed = restsAndShortenedNotes();
    if (wanted == "playing_articulation") failed = pedalGateAndOverlap();
    if (wanted == "durations") failed = separateDurations();  // MG-3378
    if (wanted == "planted") failed = plantedDurations();
    if (failed == 0) std::printf("playing_report_check %s: OK\n", wanted.c_str());
    return failed;
}
