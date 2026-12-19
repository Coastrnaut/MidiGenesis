// MG-3712 Qt-free check: every General MIDI guitar (24..31) and bass (32..39) program has its own range. For each new
// entry the lowest and highest notes pass the range gate and one semitone beyond fails; the PROGRAM 34 and 30 messages
// name the new instruments and their PROGRAM; the 20 entries of instruments() are unchanged and do not include the new
// ones (generation and the editor are not offered them).
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/theory/theory.h"

namespace {
int failures = 0;
int checks = 0;
void check(bool ok, const std::string& what) {
    ++checks;
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;
using namespace mg::analysis;

Composition oneNote(TrackRole role, int program, int pitch) {
    Composition c;
    c.timeMap.setTempo(0, 100);
    c.sections = {{"verse", "verse", 0, 2, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "PART";
    t.role = role;
    t.program = program;
    t.channel = 1;
    t.notes.push_back({c.allocateId(), 0, 400, pitch, 90});
    c.tracks.push_back(t);
    return c;
}
std::string rangeText(const GateResult& g) {
    for (const auto& d : g.diagnostics)
        if (d.code == "gate.range") return d.message;
    return {};
}
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
}  // namespace

MG_TEST_MAIN(catalogue_ranges_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    struct Want { int program; TrackRole role; const char* name; int low, high; };
    const std::vector<Want> want = {
        {25, TrackRole::Guitar, "steel_guitar", 40, 84},      {26, TrackRole::Guitar, "jazz_guitar", 40, 86},
        {28, TrackRole::Guitar, "muted_guitar", 40, 88},      {29, TrackRole::Guitar, "overdriven_guitar", 40, 88},
        {30, TrackRole::Guitar, "distortion_guitar", 40, 88}, {31, TrackRole::Guitar, "guitar_harmonics", 40, 88},
        {32, TrackRole::Bass, "acoustic_bass", 28, 67},       {34, TrackRole::Bass, "picked_bass", 23, 67},
        {35, TrackRole::Bass, "fretless_bass", 28, 67},       {36, TrackRole::Bass, "slap_bass_1", 28, 67},
        {37, TrackRole::Bass, "slap_bass_2", 28, 67},         {39, TrackRole::Bass, "synth_bass_2", 28, 67},
    };
    for (const auto& w : want) {
        const std::string tag = std::string(w.name) + " (PROGRAM " + std::to_string(w.program) + ")";
        const auto ri = theory::instrumentForTrack(w.role, w.program);
        check(ri.profile && ri.profile->name == w.name && ri.source == theory::RangeSource::Program, tag + " resolves from its PROGRAM");
        check(ri.profile && ri.profile->low == w.low && ri.profile->high == w.high, tag + " range");
        check(theory::findInstrument(w.name).ok(), tag + " found by name");
        check(hardGate(oneNote(w.role, w.program, w.low), GateConfig{}).passed, tag + " lowest note passes");
        check(hardGate(oneNote(w.role, w.program, w.high), GateConfig{}).passed, tag + " highest note passes");
        const auto below = hardGate(oneNote(w.role, w.program, w.low - 1), GateConfig{});
        check(!below.passed && has(rangeText(below), w.name), tag + " one semitone below fails naming the instrument");
        const auto above = hardGate(oneNote(w.role, w.program, w.high + 1), GateConfig{});
        check(!above.passed && has(rangeText(above), w.name), tag + " one semitone above fails naming the instrument");
    }
    // The two programs of the Music finding: the message names the instrument, its range and its PROGRAM.
    {
        const std::string m = rangeText(hardGate(oneNote(TrackRole::Bass, 34, 22), GateConfig{}));
        check(has(m, "picked_bass range B0..G4 (23..67, from PROGRAM 34)"), "PROGRAM 34 message: " + m);
        const std::string g = rangeText(hardGate(oneNote(TrackRole::Guitar, 30, 89), GateConfig{}));
        check(has(g, "distortion_guitar range E2..E6 (40..88, from PROGRAM 30)"), "PROGRAM 30 message: " + g);
        check(hardGate(oneNote(TrackRole::Bass, 34, 26), GateConfig{}).passed, "the D1 (26) picked bass of the finding passes");
    }
    // A program of another family on a role keeps the role default (unchanged behaviour).
    {
        const auto ri = theory::instrumentForTrack(TrackRole::Lead, 30);
        check(ri.source == theory::RangeSource::RoleDefault && ri.profile && ri.profile->name == "synth_lead", "Lead + PROGRAM 30 keeps the role default");
    }
    // instruments() is unchanged: 20 entries, names, programs and ranges as before; none of the new names in it.
    {
        struct Old { const char* name; int program, low, high; };
        const std::vector<Old> old = {
            {"acoustic_piano", 0, 21, 108}, {"electric_piano", 4, 28, 103}, {"synth_lead", 81, 36, 96}, {"square_lead", 80, 36, 96},
            {"synth_pad", 89, 36, 96},      {"strings", 48, 28, 103},       {"violin", 40, 55, 103},     {"cello", 42, 36, 76},
            {"synth_bass", 38, 28, 67},     {"electric_bass", 33, 28, 67},  {"arp_synth", 81, 48, 96},   {"nylon_guitar", 24, 40, 83},
            {"clean_guitar", 27, 40, 86},   {"flute", 73, 60, 96},          {"clarinet", 71, 50, 91},    {"trumpet", 56, 54, 82},
            {"french_horn", 60, 34, 77},    {"brass_section", 61, 34, 84},  {"drum_kit", 0, 27, 87},     {"choir", 52, 48, 81},
        };
        const auto& list = theory::instruments();
        check(list.size() == old.size(), "instruments() keeps 20 entries");
        for (std::size_t i = 0; i < old.size() && i < list.size(); ++i)
            check(list[i].name == old[i].name && list[i].program == old[i].program && list[i].low == old[i].low && list[i].high == old[i].high,
                  std::string("unchanged entry ") + old[i].name);
        for (const auto& w : want)
            for (const auto& i : list) check(i.name != w.name, std::string("not offered by instruments(): ") + w.name);
    }
    if (failures) {
        std::printf("catalogue-ranges: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("catalogue_ranges_check: OK checks=%d\n", checks);
    return 0;
}
