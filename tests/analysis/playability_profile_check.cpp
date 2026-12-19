// MG-1486: playability profile. A planted 8-bar 4/4 song: a flute (one note at a time) plays a two-note chord in bar 3 and a
// note over a held note in bar 4; a violin (two notes) plays a three-note chord in bar 5 and a two-note chord in bar 6
// (within its limit); a piano plays C2/C4/C6 in bar 2 (three hand groups) and C3 E3 G3 C5 E5 in bar 7 (two hands); a
// synth bass touches notes end to start; a drum kit plays a three-note hit (never checked).
// Test: core.analysis.playability_profile
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/analysis/playability_profile.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

Track track(const std::string& name, TrackRole role, int channel, int program) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = channel;
    t.program = program;
    return t;
}

void add(Track& t, const Composition& c, int bar, int beat, Tick len, int pitch) {
    t.notes.push_back({0, c.timeMap.barToTick(bar) + beat * c.timeMap.ticksPerBeat(bar), len, pitch, 90});
}

Composition planted() {
    Composition c;
    const Tick beat = c.timeMap.ticksPerBeat(0);
    Track flute = track("Flute", TrackRole::Winds, 0, 73), violin = track("Violin", TrackRole::Strings, 1, 40),
          piano = track("Piano", TrackRole::Piano, 2, 0), bass = track("Bass", TrackRole::Bass, 3, 38),
          kit = track("Kit", TrackRole::Drums, kPercussionChannel, 0);
    add(flute, c, 2, 0, beat, 72);
    add(flute, c, 2, 0, beat, 76);          // bar 3 beat 1: two notes on a one-note instrument
    add(flute, c, 3, 0, 2 * beat, 74);      // held over beat 2
    add(flute, c, 3, 1, beat, 77);          // bar 4 beat 2: sounds with the held note
    add(violin, c, 4, 0, beat, 67);
    add(violin, c, 4, 0, beat, 71);
    add(violin, c, 4, 0, beat, 74);         // bar 5 beat 1: three notes, limit 2
    add(violin, c, 5, 0, beat, 67);
    add(violin, c, 5, 0, beat, 74);         // bar 6: two notes, within the limit
    add(piano, c, 1, 0, beat, 36);
    add(piano, c, 1, 0, beat, 60);
    add(piano, c, 1, 0, beat, 84);          // bar 2 beat 1: C2, C4, C6 need three hands
    for (int p : {48, 52, 55, 72, 76}) add(piano, c, 6, 0, beat, p);  // bar 7: two hands, no finding
    add(bass, c, 0, 0, beat, 40);
    add(bass, c, 0, 1, beat, 43);           // touching: never two notes sounding
    add(bass, c, 0, 2, 0, 45);              // zero length: ignored
    for (int p : {36, 38, 42}) add(kit, c, 0, 0, beat, p);  // drums: not checked
    c.tracks = {flute, violin, piano, bass, kit};
    return c;
}

int run() {
    const Composition song = planted();
    const Composition before = song;
    const PlayabilityReport r = playabilityProfile(song);
    CHECK(song.tracks == before.tracks);  // read-only
    // polyphony: flute 72 and 76 (bar 3), flute 77 (bar 4 beat 2), violin 67 71 74 (bar 5); hand span: piano 36 60 84 (bar 2)
    CHECK(r.polyphonyFindings == 6 && r.handSpanFindings == 3 && r.findings.size() == 9);
    const PlayabilityFinding& h = r.findings[0];
    CHECK(h.kind == PlayabilityKind::HandSpan && h.part == "Piano" && h.bar == 2 && h.beat == 1 && h.pitch == 36 && h.pitchName == "C2");
    CHECK(h.measured == 3 && h.limit == 2 && h.span == 14 && h.instrument == "acoustic_piano");
    CHECK(r.findings[1].pitchName == "C4" && r.findings[2].pitchName == "C6" && r.findings[2].kind == PlayabilityKind::HandSpan);
    const PlayabilityFinding& f = r.findings[3];
    CHECK(f.kind == PlayabilityKind::Polyphony && f.part == "Flute" && f.bar == 3 && f.beat == 1 && f.pitch == 72 && f.measured == 2);
    CHECK(f.limit == 1 && f.instrument == "flute" && f.span == 0);
    CHECK(r.findings[4].part == "Flute" && r.findings[4].pitch == 76);
    const PlayabilityFinding& held = r.findings[5];
    CHECK(held.part == "Flute" && held.bar == 4 && held.beat == 2 && held.pitch == 77 && held.measured == 2);
    for (int i = 6; i < 9; ++i)
        CHECK(r.findings[i].part == "Violin" && r.findings[i].bar == 5 && r.findings[i].measured == 3 && r.findings[i].limit == 2 &&
              r.findings[i].instrument == "violin");
    // every finding is located (SC-001)
    for (const auto& x : r.findings) CHECK(x.bar >= 1 && x.beat >= 1 && !x.pitchName.empty() && !x.part.empty());
    // parts: pitched only, in track order; hand span checked only for the piano
    CHECK(r.parts.size() == 4 && r.parts[0].part == "Flute" && r.parts[3].part == "Bass");
    CHECK(r.parts[0].polyphonyFindings == 3 && !r.parts[0].handSpanChecked && r.parts[0].source == "program");
    CHECK(r.parts[1].polyphonyFindings == 3 && r.parts[2].handSpanChecked && r.parts[2].handSpanFindings == 3 && r.parts[2].polyphonyFindings == 0);
    CHECK(r.parts[3].polyphonyFindings == 0 && r.parts[3].instrument == "synth_bass");
    // text form
    const std::string text = playabilityText(r);
    CHECK(text.find("hand span bar 2 beat 1: Piano C2 (needs 3 hands of 14 semitones, acoustic_piano has 2)\n") == 0);
    CHECK(text.find("polyphony bar 3 beat 1: Flute C5 (2 notes sounding, flute plays 1)\n") != std::string::npos);
    CHECK(text.find("polyphony bar 4 beat 2: Flute F5 (2 notes sounding, flute plays 1)\n") != std::string::npos);
    CHECK(text.find("polyphony bar 5 beat 1: Violin G4 (3 notes sounding, violin plays 2)\n") != std::string::npos);
    CHECK(text.find("Flute: flute (program), polyphony 3, hand span not checked\n") != std::string::npos);
    CHECK(text.find("Piano: acoustic_piano (program), polyphony 0, hand span 3\n") != std::string::npos);
    CHECK(text.find("polyphony findings: 6, hand-span findings: 3\n") != std::string::npos);
    // a program with no catalogued instrument uses the role default
    Composition other = planted();
    other.tracks[0].program = 120;
    const PlayabilityReport ro = playabilityProfile(other);
    CHECK(ro.parts[0].source == "role default" && ro.parts[0].instrument == "flute");
    // hand-span table
    CHECK(handSpanFor("electric_piano").has_value() && !handSpanFor("violin").has_value());
    // deterministic
    CHECK(playabilityProfile(planted()).findings == r.findings);
    // empty song
    const PlayabilityReport re = playabilityProfile(Composition{});
    CHECK(re.findings.empty() && re.parts.empty() && playabilityText(re) == "polyphony findings: 0, hand-span findings: 0\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(playability_profile_check, int, char**) {
    if (run() != 0) return 1;
    std::printf("playability_profile_check: OK\n");
    return 0;
}
