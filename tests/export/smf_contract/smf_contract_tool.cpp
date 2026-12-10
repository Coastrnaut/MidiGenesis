// MG-1038 (Round 8 F11-2) product side of the SMF contract (CTest export.smf_contract, driver SmfExportContract.cmake).
// Builds the overlap and channel cases in code, exports them with the current export version, imports files and reads
// malformed files with the product reader. The independent oracle (mg_oracle_smf, MG-1037) is run by the driver as a
// separate program; this file never includes oracle code.
//   mg_core_tests smf_contract_tool export <case> OUT.mid   report lines or "no rewrites" (stored notes as "stored ...")
//   mg_core_tests smf_contract_tool import FILE.mid         sorted note lines at 480 PPQ, then warning lines
//   mg_core_tests smf_contract_tool roundtrip <case>        export then import in memory, per track name
//   mg_core_tests smf_contract_tool read FILE.mid           "ok" or "refused: <code>: <message>"
// Exit 0 success, 1 refused file or failure, 2 usage.
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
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
    } else {
        return false;
    }
    c.nextId = 100;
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
    std::fprintf(stderr, "usage: smf_contract_tool export CASE OUT.mid | import FILE | roundtrip CASE | read FILE\n");
    return 2;
}
