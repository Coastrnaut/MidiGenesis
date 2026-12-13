// MG-1038 (Round 8 F11-2) product side of the SMF contract (CTest export.smf_contract, driver SmfExportContract.cmake).
// Builds the overlap and channel cases in code, exports them with the current export version, imports files and reads
// malformed files with the product reader. The independent oracle (mg_oracle_smf, MG-1037) is run by the driver as a
// separate program; this file never includes oracle code.
//   mg_core_tests smf_contract_tool export <case> OUT.mid   report lines or "no rewrites" (stored notes as "stored ...")
//   mg_core_tests smf_contract_tool import FILE.mid         sorted note lines at 480 PPQ, then warning lines
//   mg_core_tests smf_contract_tool roundtrip <case>        export then import in memory, per track name
//   mg_core_tests smf_contract_tool read FILE.mid           "ok" or "refused: <code>: <message>"
//   mg_core_tests smf_contract_tool pack <case> DIR         MG-1039: production MIDI folder DIR/<case>/
//   mg_core_tests smf_contract_tool pack-clips <case> DIR NAME:START:BARS|NAME:@section ...   MG-1040: with clips
// Exit 0 success, 1 refused file or failure, 2 usage.
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "mg_test_main.h"

namespace {
using namespace mg;

Note note(StableId id, Tick start, Tick duration, int pitch, int velocity) {
    Note n;
    n.id = id;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}

Track track(StableId id, const std::string& name, TrackRole role, int channel, int program) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    t.channel = channel;
    t.program = program;
    return t;
}

bool buildCase(const std::string& name, Composition& c) {
    c = Composition{};
    c.title = name;
    if (name == "overlap_basic") {
        Track t = track(10, "Lead", TrackRole::Lead, 0, 80);
        t.notes = {note(1, 0, 480, 60, 90), note(2, 240, 480, 60, 90)};
        c.tracks.push_back(t);
    } else if (name == "overlap_unison") {
        Track t = track(10, "Lead", TrackRole::Lead, 0, 80);
        t.notes = {note(1, 0, 480, 60, 90), note(2, 0, 240, 60, 90)};
        c.tracks.push_back(t);
    } else if (name == "overlap_none") {
        Track t = track(10, "Lead", TrackRole::Lead, 0, 80);
        t.notes = {note(1, 0, 240, 60, 90), note(2, 240, 240, 60, 90)};
        c.tracks.push_back(t);
    } else if (name == "overlap_chain") {
        Track t = track(10, "Lead", TrackRole::Lead, 0, 80);
        t.notes = {note(1, 0, 960, 60, 90), note(2, 240, 960, 60, 90), note(3, 480, 480, 60, 90)};
        c.tracks.push_back(t);
    } else if (name == "overlap_cross_track") {
        Track a = track(10, "Lead", TrackRole::Lead, 0, 80);
        a.notes = {note(1, 0, 480, 60, 90)};
        Track b = track(11, "Pad", TrackRole::Pad, 1, 88);
        b.notes = {note(2, 240, 480, 60, 90)};
        c.tracks.push_back(a);
        c.tracks.push_back(b);
    } else if (name == "channels") {
        Track d = track(10, "Drums", TrackRole::Drums, kPercussionChannel, 0);
        d.notes = {note(1, 0, 240, 36, 100), note(2, 480, 240, 38, 100)};
        Track b = track(11, "Bass", TrackRole::Bass, 1, 33);
        b.notes = {note(3, 0, 960, 40, 90)};
        b.controls = {{0, ControlType::ControlChange, 64, 127}, {1920, ControlType::ControlChange, 64, 0}};
        Track k = track(12, "Keys", TrackRole::Piano, 0, 0);
        k.notes = {note(4, 0, 1920, 60, 80)};
        k.controls = {{0, ControlType::PitchBend, 0, 8191},
                      {480, ControlType::PitchBend, 0, -8192},
                      {960, ControlType::PitchBend, 0, 0},
                      {1920, ControlType::ProgramChange, 5, 0}};
        c.tracks.push_back(d);
        c.tracks.push_back(b);
        c.tracks.push_back(k);
    } else if (name == "timebase_ac04" || name == "timebase_ac03") {
        // MG-1039 (R8F11-AC04, R8F12-AC01): 7/8 bars 1-2 then 4/4 from bar 3; 120 BPM then 90 BPM at bar 3 (tick 3360).
        const bool ac03 = name == "timebase_ac03";
        c.timeMap = TimeMap(480);
        c.timeMap.setMeter(0, 7, 8);
        c.timeMap.setMeter(2, 4, 4);
        c.timeMap.setTempoMicros(0, 500000);
        c.timeMap.setTempoMicros(3360, 666667);
        if (ac03) {  // three tempos and three meters over six bars (spec Clarifications answer 5)
            c.timeMap.setMeter(4, 5, 4);
            c.timeMap.setTempoMicros(7200, 428571);
            Track l = track(10, "Lead", TrackRole::Lead, 0, 80);
            l.notes = {note(1, 0, 12000, 72, 90)};
            c.tracks.push_back(l);
        } else {
            c.keyChanges.push_back(KeyChange{2, KeySignature{}});  // conductor key event at bar 3
            Section verse;
            verse.label = "verse";
            verse.type = "verse";
            verse.startBar = 2;
            verse.bars = 3;
            c.sections.push_back(verse);  // conductor marker at bar 3
            Track d = track(10, "Drums", TrackRole::Drums, kPercussionChannel, 0);
            d.notes = {note(1, 3360, 480, 36, 100), note(2, 5280, 480, 36, 100), note(3, 7200, 480, 36, 100)};
            Track b = track(11, "Bass", TrackRole::Bass, 1, 33);
            b.notes = {note(4, 0, 1680, 40, 90), note(5, 1680, 1680, 40, 90), note(6, 3360, 1920, 43, 90)};
            Track k = track(12, "Keys", TrackRole::Piano, 2, 0);
            k.notes = {note(7, 0, 480, 60, 80), note(8, 2400, 240, 64, 80), note(9, 3360, 1920, 67, 80), note(10, 5280, 1920, 67, 80)};
            Track l = track(13, "Lead", TrackRole::Lead, 3, 80);
            l.notes = {note(11, 0, 1680, 72, 90), note(12, 1680, 1680, 74, 90), note(13, 3360, 3840, 76, 90), note(14, 7200, 1920, 76, 90)};
            c.tracks.push_back(d);
            c.tracks.push_back(b);
            c.tracks.push_back(k);
            c.tracks.push_back(l);
        }
    } else if (name == "clips_basic") {
        // MG-1040 (R8F12-AC02): 16 bars of 4/4 at 480 PPQ, sections intro (bars 1-8) and chorus (bars 9-16 = ticks
        // 15360..30720). Keys: a note ending exactly at the clip start, a pickup from 14880, a note at the start, a note
        // ending exactly at the end, a tail from 29760 to 31680, a note at the clip end; sustain down across both edges;
        // CC11 100 before the clip and 80 inside. Bass: nothing in the clip. Drums: two hits inside.
        c.timeMap = TimeMap(480);
        Section intro;
        intro.label = "intro";
        intro.type = "intro";
        intro.startBar = 0;
        intro.bars = 8;
        Section chorus;
        chorus.label = "chorus";
        chorus.type = "chorus";
        chorus.startBar = 8;
        chorus.bars = 8;
        c.sections = {intro, chorus};
        Track k = track(10, "Keys", TrackRole::Piano, 0, 0);
        k.notes = {note(1, 14400, 960, 62, 80), note(2, 14880, 960, 60, 80), note(3, 15360, 480, 64, 80),
                   note(4, 28800, 1920, 65, 80), note(5, 29760, 1920, 67, 80), note(6, 30720, 480, 72, 80)};
        k.controls = {{0, ControlType::ControlChange, 11, 100},     {13440, ControlType::ControlChange, 64, 127},
                      {17280, ControlType::ControlChange, 64, 0},   {20000, ControlType::ControlChange, 11, 80},
                      {28800, ControlType::ControlChange, 64, 127}, {31200, ControlType::ControlChange, 64, 0}};
        Track b = track(11, "Bass", TrackRole::Bass, 1, 33);
        b.notes = {note(7, 0, 1920, 40, 90)};
        Track d = track(12, "Drums", TrackRole::Drums, kPercussionChannel, 0);
        d.notes = {note(8, 15360, 240, 36, 100), note(9, 23040, 240, 38, 100)};
        c.tracks = {k, b, d};
    } else if (name == "clips_timebase") {
        // MG-1040 US3: 4/4 bars 1-5 then 3/4 from bar 6 (tick 9600); 120 BPM, 90 BPM from bar 3 (tick 3840); 7 bars.
        c.timeMap = TimeMap(480);
        c.timeMap.setMeter(0, 4, 4);
        c.timeMap.setMeter(5, 3, 4);
        c.timeMap.setTempoMicros(0, 500000);
        c.timeMap.setTempoMicros(3840, 666667);
        Track l = track(10, "Lead", TrackRole::Lead, 0, 80);
        l.notes = {note(1, 0, 7680, 60, 90), note(2, 7680, 1920, 62, 90), note(3, 9600, 1440, 64, 90), note(4, 11040, 1440, 65, 90)};
        c.tracks = {l};
    } else if (name == "clips_bend") {
        // MG-3481: 4 bars, the clip is the chorus in bars 3-4 (ticks 3840..7680). Gtr: bend +200, pressure 64 and CC11 90 are
        // in force at the clip start. Bass: its bend went back to 0 before. Lead: bend 300 before, -100 on the first tick.
        c.timeMap = TimeMap(480);
        Section intro;
        intro.label = "intro";
        intro.type = "intro";
        intro.startBar = 0;
        intro.bars = 2;
        Section chorus = intro;
        chorus.label = "chorus";
        chorus.type = "chorus";
        chorus.startBar = 2;
        c.sections = {intro, chorus};
        Track g = track(10, "Gtr", TrackRole::Guitar, 0, 30);
        g.notes = {note(1, 0, 960, 40, 90), note(2, 3840, 480, 43, 90)};
        g.controls = {{0, ControlType::ControlChange, 11, 90}, {0, ControlType::PitchBend, 0, 0},
                      {1920, ControlType::PitchBend, 0, 200},  {2400, ControlType::ChannelPressure, 0, 64}};
        Track b = track(11, "Bass", TrackRole::Bass, 1, 33);
        b.notes = {note(3, 3840, 960, 28, 90)};
        b.controls = {{960, ControlType::PitchBend, 0, 500}, {1440, ControlType::PitchBend, 0, 0}};
        Track l = track(12, "Lead", TrackRole::Lead, 2, 80);
        l.notes = {note(4, 4320, 480, 64, 90)};
        l.controls = {{1920, ControlType::PitchBend, 0, 300}, {3840, ControlType::PitchBend, 0, -100}, {4800, ControlType::PitchBend, 0, 0}};
        c.tracks = {g, b, l};
    } else {
        return false;
    }
    c.nextId = 100;
    return true;
}

// MG-1040: NAME:START:BARS or NAME:@section.
bool parseClip(const std::string& spec, exporter::ClipRequest& q) {
    const auto a = spec.find(':');
    if (a == std::string::npos) return false;
    q.name = spec.substr(0, a);
    const std::string rest = spec.substr(a + 1);
    if (!rest.empty() && rest[0] == '@') { q.section = rest.substr(1); return true; }
    const auto b = rest.find(':');
    if (b == std::string::npos) return false;
    try {
        q.startBar = std::stoi(rest.substr(0, b));
        q.bars = std::stoi(rest.substr(b + 1));
    } catch (...) {
        return false;
    }
    return true;
}

std::string trackName(const Track& t) { return t.name.empty() ? roleName(t.role) : t.name; }

// Exact conversion to 480 PPQ; "ppq_not_integral" when the value is not a whole tick at 480.
std::string at480(Tick v, int ppq) {
    const long long num = static_cast<long long>(v) * 480;
    if (num % ppq != 0) return "ppq_not_integral";
    return std::to_string(num / ppq);
}

const char* controlName(ControlType t) {
    switch (t) {
        case ControlType::ProgramChange: return "program";
        case ControlType::ControlChange: return "cc";
        case ControlType::PitchBend: return "bend";
        case ControlType::ChannelPressure: return "pressure";
        case ControlType::PolyPressure: return "poly";
    }
    return "?";
}

void printSorted(std::vector<std::string> lines) {
    std::sort(lines.begin(), lines.end());
    for (const auto& l : lines) std::cout << l << "\n";
}

int modeExport(const std::string& name, const std::string& out) {
    Composition c;
    if (!buildCase(name, c)) { std::cerr << "unknown case " << name << "\n"; return 2; }
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            std::cout << "stored " << trackName(t) << " " << n.pitch << " " << n.start << " " << n.duration << " " << n.velocity << "\n";
    midi::SmfExportReport report;
    auto smf = midi::compositionToSmf(c, midi::SmfExportVersion::V3, &report);
    auto st = midi::writeFileAtomic(out, midi::writeSmf(smf));
    if (!st) { std::cerr << st.error().message << "\n"; return 1; }
    auto lines = report.describe();
    if (lines.empty()) std::cout << "report no rewrites\n";
    for (const auto& l : lines) std::cout << "report " << l << "\n";
    return 0;
}

int modeImport(const std::string& path) {
    auto bytes = midi::readFileBytes(path);
    if (!bytes) { std::cout << "refused: " << bytes.error().code << ": " << bytes.error().message << "\n"; return 1; }
    auto smf = midi::readSmf(bytes.value());
    if (!smf) { std::cout << "refused: " << smf.error().code << ": " << smf.error().message << "\n"; return 1; }
    midi::ImportReport rep;
    auto c = midi::smfToComposition(smf.value(), rep);
    if (!c) { std::cout << "refused: " << c.error().code << ": " << c.error().message << "\n"; return 1; }
    const int ppq = c.value().timeMap.ppq();
    std::vector<std::string> notes;
    for (const auto& t : c.value().tracks)
        for (const auto& n : t.notes)
            notes.push_back("note " + trackName(t) + " " + std::to_string(n.pitch) + " " + at480(n.start, ppq) + " " +
                            at480(n.duration, ppq) + " " + std::to_string(n.velocity));
    printSorted(notes);
    std::vector<std::string> warnings;
    for (const auto& w : rep.warnings) warnings.push_back("warning " + w.code + " tick " + at480(w.tick, ppq));
    printSorted(warnings);
    return 0;
}

int modeRoundtrip(const std::string& name) {
    Composition c;
    if (!buildCase(name, c)) { std::cerr << "unknown case " << name << "\n"; return 2; }
    auto bytes = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3));
    auto smf = midi::readSmf(bytes);
    if (!smf) { std::cout << "refused: " << smf.error().code << ": " << smf.error().message << "\n"; return 1; }
    midi::ImportReport rep;
    auto back = midi::smfToComposition(smf.value(), rep);
    if (!back) { std::cout << "refused: " << back.error().code << ": " << back.error().message << "\n"; return 1; }
    std::vector<const Track*> tracks;
    for (const auto& t : back.value().tracks) tracks.push_back(&t);
    std::sort(tracks.begin(), tracks.end(), [](const Track* a, const Track* b) { return trackName(*a) < trackName(*b); });
    for (const Track* t : tracks) {
        const std::string n = trackName(*t);
        std::cout << "track " << n << " channel " << t->channel << " program " << t->program << "\n";
        std::vector<std::string> lines;
        for (const auto& ce : t->controls)
            lines.push_back("control " + n + " " + controlName(ce.type) + " " + std::to_string(ce.tick) + " " + std::to_string(ce.a) + " " +
                            std::to_string(ce.b));
        printSorted(lines);
        lines.clear();
        for (const auto& no : t->notes)
            lines.push_back("note " + n + " " + std::to_string(no.pitch) + " " + std::to_string(no.start) + " " + std::to_string(no.duration) + " " +
                            std::to_string(no.velocity));
        printSorted(lines);
    }
    for (const auto& w : rep.warnings) std::cout << "warning " << w.code << " tick " << w.tick << "\n";
    return 0;
}

// MG-1039: the production MIDI folder of a case (song, stems, stems.json, checklist) under DIR/<case>.
// MG-1040: with clip requests (pack-clips); an empty list is the plain pack.
int modePack(const std::string& name, const std::string& dir, const std::vector<std::string>& clipSpecs = {}) {
    Composition c;
    if (!buildCase(name, c)) { std::cerr << "unknown case " << name << "\n"; return 2; }
    exporter::ProductionOptions opt;
    opt.name = name;
    for (const auto& s : clipSpecs) {
        exporter::ClipRequest q;
        if (!parseClip(s, q)) { std::cerr << "bad clip request " << s << "\n"; return 2; }
        opt.clips.push_back(q);
    }
    auto r = exporter::exportProductionMidi(c, dir, opt);
    if (!r) { std::cout << "refused: " << r.error().code << ": " << r.error().message << "\n"; return 1; }
    std::cout << "pack " << r.value().directory << "\n";
    return 0;
}

int modeRead(const std::string& path) {
    auto bytes = midi::readFileBytes(path);
    if (!bytes) { std::cout << "refused: " << bytes.error().code << ": " << bytes.error().message << "\n"; return 1; }
    auto smf = midi::readSmf(bytes.value());
    if (!smf) { std::cout << "refused: " << smf.error().code << ": " << smf.error().message << "\n"; return 1; }
    std::cout << "ok\n";
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(smf_contract_tool, int argc, char** argv) {
    const std::vector<std::string> a(argv + 1, argv + argc);
    if (a.size() == 3 && a[0] == "export") return modeExport(a[1], a[2]);
    if (a.size() == 2 && a[0] == "import") return modeImport(a[1]);
    if (a.size() == 2 && a[0] == "roundtrip") return modeRoundtrip(a[1]);
    if (a.size() == 2 && a[0] == "read") return modeRead(a[1]);
    if (a.size() == 3 && a[0] == "pack") return modePack(a[1], a[2]);
    if (a.size() >= 4 && a[0] == "pack-clips") return modePack(a[1], a[2], std::vector<std::string>(a.begin() + 3, a.end()));
    std::fprintf(stderr, "usage: smf_contract_tool export CASE OUT.mid | import FILE | roundtrip CASE | read FILE\n");
    return 2;
}
