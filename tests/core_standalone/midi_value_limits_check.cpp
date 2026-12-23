// MG-4193 core.midi_value_limits: the MIDI writer limits every value to its range and names it; valid songs unchanged.
//   controls  volume 200, program 130, pitch bend 9000, channel pressure 300, controller number 200, poly pressure 300
//             give 127, 127, 8191, 127, 127, 127 with one record each (PF-1: the seven-bit cut of today gives 72);
//   velocity  velocity 200, 0, -5 give 127, 1, 1; release 300 gives 127, release -3 gives 64, both named; release 0
//             gives 64 without a record; 150 values give 100 lines and "50 more values limited";
//   valid     every kind at both ends of its range: no record, events as given, the same with and without a report;
//   keys      a key of 130 and of -4 and a track program 130 give 127, 0 and 127, each named (PF-1 gives 2);
//   production  the song file without its muted tracks keeps the limited values of the written tracks (PF-3: the report
//             as built before, without them).
// Qt-free (mg_core only), offline. specs/4193-mg-4193-export-names-changed-controllers.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

Composition song() {
    Composition c;
    Track kit;
    kit.id = c.allocateId();
    kit.name = "KIT";
    kit.role = TrackRole::Drums;
    kit.channel = 9;
    c.tracks.push_back(kit);
    Track g;
    g.id = c.allocateId();
    g.name = "GTR";
    g.role = TrackRole::Guitar;
    g.channel = 0;
    g.program = 30;
    Note n;
    n.id = c.allocateId();
    n.pitch = 52;
    n.start = 0;
    n.duration = 960;
    n.velocity = 90;
    g.notes.push_back(n);
    c.tracks.push_back(g);
    return c;
}
void control(Composition& c, Tick tick, ControlType type, int a, int b) { c.tracks[1].controls.push_back({tick, type, a, b}); }

// The written channel events of score track `ti` (file track ti + 1) of a given kind (0xB0, 0xC0, ...).
std::vector<std::vector<int>> events(const midi::SmfFile& f, std::size_t ti, int kind) {
    std::vector<std::vector<int>> out;
    for (const auto& e : f.tracks[ti + 1].events)
        if (!e.isMeta() && !e.isSysEx() && e.kind() == kind) {
            std::vector<int> v{static_cast<int>(e.tick)};
            for (auto d : e.data) v.push_back(d);
            out.push_back(v);
        }
    return out;
}
bool sameEvents(const midi::SmfFile& a, const midi::SmfFile& b) { return midi::writeSmf(a) == midi::writeSmf(b); }
bool hasLine(const std::vector<std::string>& lines, const std::string& s) {
    for (const auto& l : lines)
        if (l == s) return true;
    return false;
}
// PF-1: the writer before MG-4193 cut controller values to seven bits.
int sevenBitCut(int v) { return v & 0x7F; }

int caseControls() {
    Composition c = song();
    control(c, 0, ControlType::ControlChange, 7, 200);
    control(c, 0, ControlType::ControlChange, 10, 64);
    control(c, 240, ControlType::ProgramChange, 130, 0);
    control(c, 480, ControlType::PitchBend, 0, 9000);
    control(c, 480, ControlType::ChannelPressure, 0, 300);
    midi::SmfExportReport rep;
    const auto f = midi::compositionToSmf(c, midi::SmfExportVersion::V3, &rep);
    const auto cc = events(f, 1, 0xB0);
    CHECK(cc.size() == 2 && cc[0] == (std::vector<int>{0, 7, 127}) && cc[1] == (std::vector<int>{0, 10, 64}));
    CHECK(sevenBitCut(200) == 72 && cc[0][2] != sevenBitCut(200));  // PF-1 rejected
    const auto pc = events(f, 1, 0xC0);
    CHECK(!pc.empty() && pc.back() == (std::vector<int>{240, 127}));
    const auto pb = events(f, 1, 0xE0);
    CHECK(pb.size() == 1 && pb[0][1] + (pb[0][2] << 7) - 8192 == 8191);
    const auto cp = events(f, 1, 0xD0);
    CHECK(cp.size() == 1 && cp[0] == (std::vector<int>{480, 127}));
    CHECK(rep.limited.size() == 4);
    const auto lines = rep.limitLines();
    CHECK(hasLine(lines, "track 2 'GTR': controller 7 200 at tick 0 (1.1.0) written as 127"));
    CHECK(hasLine(lines, "track 2 'GTR': program 130 at tick 240 (1.1.240) written as 127"));
    CHECK(hasLine(lines, "track 2 'GTR': pitch bend 9000 at tick 480 (1.2.0) written as 8191"));
    CHECK(hasLine(lines, "track 2 'GTR': channel pressure 300 at tick 480 (1.2.0) written as 127"));
    // The export report shows them, counts them and lists them in the drop report.
    const auto text = exporter::midiExportReportText("bad.mid", rep);
    CHECK(!text.empty() && text[0] == "export_report: bad.mid items=4");
    CHECK(hasLine(text, "midi_value_limited: track 2 'GTR': controller 7 200 at tick 0 (1.1.0) written as 127"));
    CHECK(hasLine(text, "export_drop: value_limited=4"));
    const auto drops = exporter::makeExportDropReport(nullptr, {{"bad.mid", rep}}, nullptr);
    int limitedItems = 0;
    for (const auto& d : drops.items) limitedItems += d.kind == "value_limited" && d.disposition == "changed" && d.track == 1 ? 1 : 0;
    CHECK(limitedItems == 4);
    // The same events without a report.
    CHECK(sameEvents(f, midi::compositionToSmf(c, midi::SmfExportVersion::V3, nullptr)));
    // A controller number and poly pressure out of range.
    Composition d = song();
    control(d, 0, ControlType::ControlChange, 200, 5);
    control(d, 0, ControlType::PolyPressure, 52, 300);
    midi::SmfExportReport r2;
    const auto f2 = midi::compositionToSmf(d, midi::SmfExportVersion::V3, &r2);
    CHECK(events(f2, 1, 0xB0).size() == 1 && events(f2, 1, 0xB0)[0] == (std::vector<int>{0, 127, 5}));
    CHECK(events(f2, 1, 0xA0).size() == 1 && events(f2, 1, 0xA0)[0] == (std::vector<int>{0, 52, 127}));
    CHECK(hasLine(r2.limitLines(), "track 2 'GTR': controller number 200 at tick 0 (1.1.0) written as 127"));
    CHECK(hasLine(r2.limitLines(), "track 2 'GTR': poly pressure 52 300 at tick 0 (1.1.0) written as 127"));
    std::printf("midi_value_limits_check controls: OK\n");
    return 0;
}

int caseVelocity() {
    Composition c = song();
    auto& notes = c.tracks[1].notes;
    notes[0].velocity = 200;
    Note z = notes[0];
    z.id = c.allocateId();
    z.start = 960;
    z.velocity = 0;
    z.releaseVelocity = 300;
    notes.push_back(z);
    Note m = notes[0];
    m.id = c.allocateId();
    m.start = 1920;
    m.velocity = -5;
    m.releaseVelocity = -3;
    notes.push_back(m);
    midi::SmfExportReport rep;
    const auto f = midi::compositionToSmf(c, midi::SmfExportVersion::V3, &rep);
    const auto on = events(f, 1, 0x90), off = events(f, 1, 0x80);
    CHECK(on.size() == 3 && on[0][2] == 127 && on[1][2] == 1 && on[2][2] == 1);
    CHECK(off.size() == 3 && off[0][2] == 64 && off[1][2] == 127 && off[2][2] == 64);
    const auto lines = rep.limitLines();
    CHECK(rep.limited.size() == 5);
    CHECK(hasLine(lines, "track 2 'GTR': note " + std::to_string(notes[0].id) + " key 52 velocity 200 at tick 0 (1.1.0) written as 127"));
    CHECK(hasLine(lines, "track 2 'GTR': note " + std::to_string(z.id) + " key 52 velocity 0 at tick 960 (1.3.0) written as 1"));
    CHECK(hasLine(lines, "track 2 'GTR': note " + std::to_string(z.id) + " key 52 release velocity 300 at tick 1920 (2.1.0) written as 127"));
    CHECK(hasLine(lines, "track 2 'GTR': note " + std::to_string(m.id) + " key 52 release velocity -3 at tick 2880 (2.3.0) written as 64"));
    // Release 0 (not set): 64 without a record (the first note).
    for (const auto& l : rep.limited) CHECK(!(l.kind == "release velocity" && l.noteId == notes[0].id));
    // Cap: 150 values give 100 lines and one count line.
    Composition many = song();
    for (int i = 0; i < 150; ++i) control(many, i * 10, ControlType::ControlChange, 7, 128 + i);
    midi::SmfExportReport r3;
    (void)midi::compositionToSmf(many, midi::SmfExportVersion::V3, &r3);
    const auto capped = r3.limitLines();
    CHECK(r3.limited.size() == 150 && capped.size() == 101 && capped.back() == "50 more values limited");
    std::printf("midi_value_limits_check velocity: OK\n");
    return 0;
}

int caseValid() {
    Composition c = song();
    control(c, 0, ControlType::ControlChange, 0, 0);
    control(c, 0, ControlType::ControlChange, 127, 127);
    control(c, 10, ControlType::ProgramChange, 0, 0);
    control(c, 20, ControlType::ProgramChange, 127, 0);
    control(c, 30, ControlType::PitchBend, 0, -8192);
    control(c, 40, ControlType::PitchBend, 0, 8191);
    control(c, 50, ControlType::ChannelPressure, 0, 0);
    control(c, 60, ControlType::ChannelPressure, 0, 127);
    control(c, 70, ControlType::PolyPressure, 0, 0);
    control(c, 80, ControlType::PolyPressure, 127, 127);
    c.tracks[1].notes[0].velocity = 1;
    Note top = c.tracks[1].notes[0];
    top.id = c.allocateId();
    top.start = 960;
    top.velocity = 127;
    top.releaseVelocity = 127;
    c.tracks[1].notes.push_back(top);
    midi::SmfExportReport rep;
    const auto f = midi::compositionToSmf(c, midi::SmfExportVersion::V3, &rep);
    CHECK(rep.limited.empty() && rep.limitLines().empty());
    CHECK(exporter::midiExportReportText("good.mid", rep).empty());
    CHECK(sameEvents(f, midi::compositionToSmf(c, midi::SmfExportVersion::V3, nullptr)));
    // Every value written as given (the seven-bit cut is the identity here too).
    const auto cc = events(f, 1, 0xB0);
    CHECK(cc.size() == 2 && cc[0][2] == sevenBitCut(0) && cc[1][1] == 127 && cc[1][2] == sevenBitCut(127));
    const auto pb = events(f, 1, 0xE0);
    CHECK(pb.size() == 2 && pb[0][1] + (pb[0][2] << 7) == 0 && pb[1][1] + (pb[1][2] << 7) == 16383);
    const auto on = events(f, 1, 0x90), off = events(f, 1, 0x80);
    CHECK(on.size() == 2 && on[0][2] == 1 && on[1][2] == 127 && off[1][2] == 127 && off[0][2] == 64);
    std::printf("midi_value_limits_check valid: OK\n");
    return 0;
}
// A key and a track program outside 0..127 in a song built in memory (the known ways in check the range first): the key is
// limited on the note-on and the note-off alike and named; PF-1 (the seven-bit cut) would give key 2 and program 2.
int caseKeys() {
    Composition c = song();
    c.tracks[1].program = 130;
    c.tracks[1].notes[0].pitch = 130;
    Note low = c.tracks[1].notes[0];
    low.id = c.allocateId();
    low.start = 960;
    low.pitch = -4;
    c.tracks[1].notes.push_back(low);
    midi::SmfExportReport rep;
    const auto f = midi::compositionToSmf(c, midi::SmfExportVersion::V3, &rep);
    const auto on = events(f, 1, 0x90), off = events(f, 1, 0x80), pc = events(f, 1, 0xC0);
    CHECK(on.size() == 2 && on[0][1] == 127 && on[1][1] == 0 && off.size() == 2 && off[0][1] == 127 && off[1][1] == 0);
    CHECK(sevenBitCut(130) == 2 && on[0][1] != sevenBitCut(130));  // PF-1 rejected
    CHECK(!pc.empty() && pc.front() == (std::vector<int>{0, 127}));
    const auto lines = rep.limitLines();
    CHECK(rep.limited.size() == 3);
    CHECK(hasLine(lines, "track 2 'GTR': program 130 at tick 0 (1.1.0) written as 127"));
    CHECK(hasLine(lines, "track 2 'GTR': note " + std::to_string(c.tracks[1].notes[0].id) + " key 130 at tick 0 (1.1.0) written as 127"));
    CHECK(hasLine(lines, "track 2 'GTR': note " + std::to_string(low.id) + " key -4 at tick 960 (1.3.0) written as 0"));
    std::printf("midi_value_limits_check keys: OK\n");
    return 0;
}

// The song file of a production export without its muted tracks keeps the limited values of the written tracks, numbered
// as written (FR-003). PF-3: the report of that file as it was built before MG-4193 (rewrites, keys and tuning only).
int caseProduction() {
    Composition c = song();
    Note k = c.tracks[1].notes[0];
    k.id = c.allocateId();
    k.pitch = 36;
    c.tracks[0].notes.push_back(k);
    c.tracks[0].muted = true;
    c.tracks[0].controls.push_back({0, ControlType::ControlChange, 7, 300});
    control(c, 0, ControlType::ControlChange, 7, 200);
    exporter::ProductionOptions opt;
    opt.excludeMuted = true;
    const auto p = exporter::buildProductionSmf(c, opt);
    CHECK(p.ok() && p->midiReport.limited.size() == 2);
    const auto r = exporter::songFileReport(p.value(), opt);
    CHECK(r.limited.size() == 1 && r.limited[0].track == 0);
    CHECK(r.limitLines() == (std::vector<std::string>{"track 1 'GTR': controller 7 200 at tick 0 (1.1.0) written as 127"}));
    midi::SmfExportReport before;  // PF-3
    before.keyApprox = r.keyApprox;
    before.rewrites = r.rewrites;
    before.tuningGaps = r.tuningGaps;
    CHECK(before.limitLines().empty() && before.limitLines() != r.limitLines());
    exporter::ProductionOptions all;
    CHECK(exporter::songFileReport(p.value(), all).limited.size() == 2);
    std::printf("midi_value_limits_check production: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(midi_value_limits_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    int rc = 0;
    if (which == "all" || which == "controls") rc |= caseControls();
    if (which == "all" || which == "velocity") rc |= caseVelocity();
    if (which == "all" || which == "valid") rc |= caseValid();
    if (which == "all" || which == "keys") rc |= caseKeys();
    if (which == "all" || which == "production") rc |= caseProduction();
    if (rc == 0 && which == "all") std::printf("midi_value_limits_check: OK\n");
    return rc;
}
