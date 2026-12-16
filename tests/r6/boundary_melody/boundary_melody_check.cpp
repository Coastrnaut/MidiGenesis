// MG-760 (R6-200) core.r6_boundary_melody: the opt-in boundary-aware melody mode.
//   (a) planted songs, seeds 1-3, boundary-aware: in every section where a lead ENGINE track plays, its last note has a
//       closing pitch class (the targets of a cadence ending at the section end, else the tonic) and ends at the
//       section's last tick (US1-1, US1-2, SC-001);
//   (b) the same plan, seed and mode twice: byte-identical SMF (US1-3, SC-003);
//   (c) Default mode equals the compile without any mode option, on the planted songs and the 24 plan item 004 songs, seeds
//       1-3 (US1-4, FR-006, SC-002);
//   (d) narrow register and THEME lead: the lead is unchanged and the compile has no new diagnostic (US1-5, FR-008);
//   (e) every non-lead track is byte-identical to default (US1-6, FR-005), on the planted and the plan item 004 songs;
//   (f) direct cases of applyBoundaryClose: no notes, the tie rule, a duplicate collision, cadence targets, no candidate;
//   (g) engineModeName / engineModeFromName round trip; unknown values refused.
// The closing checks in (a) verify the mode's own rule (mechanism), not musical quality: for this arm the seam metrics
// seam.closing_tonic and seam.closing_long_note are true by construction and are never cited as evidence (FR-011).
// Usage: r6_boundary_melody_check <planted songs dir> <R6-004 songs dir>
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

struct Compiled {
    bool ok = false;
    Composition comp;
    std::string smfSha;
    std::vector<std::string> codes;  // diagnostic codes
};

Compiled compileWith(const std::string& source, std::uint64_t seed, std::optional<gen::EngineMode> mode) {
    Compiled r;
    auto loaded = mgl::loadPlanSource(source);
    if (!loaded.document) return r;
    mgl::CompileOptions o;
    o.seed = seed;
    if (mode) o.engineMode = *mode;
    auto c = mgl::compile(*loaded.document, o);
    for (const auto& d : c.diagnostics) r.codes.push_back(d.code);
    if (!c.composition) return r;
    r.comp = *c.composition;
    r.smfSha = sha256Hex(midi::writeSmf(midi::compositionToSmf(r.comp, midi::SmfExportVersion::V3)));
    r.ok = true;
    return r;
}

bool sameNotes(const Track& a, const Track& b) {
    if (a.notes.size() != b.notes.size()) return false;
    for (std::size_t i = 0; i < a.notes.size(); ++i) {
        const Note &x = a.notes[i], &y = b.notes[i];
        if (x.start != y.start || x.duration != y.duration || x.pitch != y.pitch || x.velocity != y.velocity) return false;
    }
    return true;
}

// Non-lead tracks equal; returns the number of lead tracks that differ.
int compareTracks(const Composition& def, const Composition& ba, const std::string& what) {
    int leadDiffs = 0;
    EXPECT(def.tracks.size() == ba.tracks.size(), what + ": same track count");
    for (std::size_t i = 0; i < std::min(def.tracks.size(), ba.tracks.size()); ++i) {
        const bool same = sameNotes(def.tracks[i], ba.tracks[i]);
        if (def.tracks[i].role == TrackRole::Lead) leadDiffs += same ? 0 : 1;
        else EXPECT(same, what + ": non-lead track " + def.tracks[i].name + " byte-identical to default");
    }
    return leadDiffs;
}

// (a): every section where the lead plays closes on `closing(sectionIndex)` and holds to the section end.
int checkClosing(const Composition& c, const std::vector<std::vector<int>>& closing, const std::string& what) {
    int checked = 0;
    for (const auto& t : c.tracks) {
        if (t.role != TrackRole::Lead) continue;
        for (std::size_t si = 0; si < c.sections.size(); ++si) {
            const Section& s = c.sections[si];
            const Tick s0 = c.timeMap.barToTick(s.startBar), s1 = c.timeMap.barToTick(s.startBar + s.bars);
            const Note* last = nullptr;
            for (const auto& n : t.notes)
                if (n.start >= s0 && n.start < s1 && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
            if (!last) continue;
            ++checked;
            const auto& set = closing[std::min(si, closing.size() - 1)];
            EXPECT(std::find(set.begin(), set.end(), last->pitch % 12) != set.end(),
                   what + " section " + s.label + ": last lead note pc " + std::to_string(last->pitch % 12) + " is a closing tone");
            EXPECT(last->end() == s1, what + " section " + s.label + ": last lead note held to the section end");
        }
    }
    return checked;
}

void directCases() {
    gen::Context ctx;
    ctx.key = KeySignature{0, "major"};
    gen::FormCue form;
    auto note = [](Tick start, Tick dur, int pitch) { Note n; n.start = start; n.duration = dur; n.pitch = pitch; return n; };
    {  // no notes
        std::vector<Note> v;
        gen::applyBoundaryClose(v, form, ctx, 1920, 60, 84);
        EXPECT(v.empty(), "direct: no notes stays empty");
    }
    {  // tonic closing, nearest in register, held; earlier notes untouched
        std::vector<Note> v = {note(0, 240, 64), note(960, 240, 67)};
        gen::applyBoundaryClose(v, form, ctx, 1920, 60, 84);
        EXPECT(v[0] == note(0, 240, 64), "direct: earlier note untouched");
        EXPECT(v[1].pitch == 72 && v[1].start == 960 && v[1].duration == 960, "direct: G4 -> C5 (nearest C), held to the cell end");
    }
    {  // tie rule: equal starts, the highest pitch is the last note; equal distance -> the lower candidate
        std::vector<Note> v = {note(960, 240, 66), note(960, 240, 62)};
        gen::applyBoundaryClose(v, form, ctx, 1920, 48, 84);
        EXPECT(v[0].pitch == 60 && v[1].pitch == 62, "direct: F#4 (highest at the last start) -> C4 (6 down beats C5 6 up: lower wins)");
    }
    {  // duplicate collision: the nearest C is taken by a note with the same start -> next nearest
        std::vector<Note> v = {note(960, 240, 72), note(960, 240, 74)};
        gen::applyBoundaryClose(v, form, ctx, 1920, 48, 84);
        EXPECT(v[0].pitch == 72 && v[1].pitch == 84, "direct: D5 -> C6 (next nearest) when C5 is already sounding at that start");
    }
    {  // cadence cue ending at the cell end gives the targets
        gen::FormCue f2;
        f2.cadences.push_back({1440, 1920, "half", 7, {7, 2}});
        f2.cadences.push_back({0, 480, "authentic", 0, {0}});  // ends elsewhere: ignored
        std::vector<Note> v = {note(1440, 120, 64)};
        gen::applyBoundaryClose(v, f2, ctx, 1920, 60, 84);
        EXPECT(v[0].pitch == 62 && v[0].duration == 480, "direct: E4 -> D4 (half cadence targets G, D), held");
    }
    {  // no candidate in register: unchanged
        std::vector<Note> v = {note(0, 240, 64)};
        gen::applyBoundaryClose(v, form, ctx, 1920, 62, 71);
        EXPECT(v[0] == note(0, 240, 64), "direct: register without a tonic leaves the note unchanged");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_boundary_melody_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: r6_boundary_melody_check <planted songs dir> <R6-004 songs dir>\n");
        return 2;
    }
    const fs::path planted = argv[1], r6004 = argv[2];
    const auto BA = gen::EngineMode::BoundaryAware;
    const auto DEF = gen::EngineMode::Default;

    // (g)
    EXPECT(gen::engineModeName(DEF) == "default" && gen::engineModeName(BA) == "boundary-aware", "mode names");
    EXPECT(gen::engineModeFromName("default") == DEF && gen::engineModeFromName("boundary-aware") == BA, "mode from name");
    EXPECT(!gen::engineModeFromName("loud") && !gen::engineModeFromName("") && !gen::engineModeFromName("Default"), "unknown modes refused");
    directCases();

    struct Planted { const char* file; std::vector<std::vector<int>> closing; bool leadChanges; };
    const std::vector<Planted> songs = {
        {"two_sections.mgl", {{0}}, true},
        {"cadence_end.mgl", {{7, 2}, {0}}, true},
        {"narrow_register.mgl", {}, false},
        {"theme_lead.mgl", {}, false},
    };
    int closings = 0, compiles = 0;
    for (const auto& p : songs) {
        const std::string src = readFile(planted / p.file);
        EXPECT(!src.empty(), std::string(p.file) + ": readable");
        bool anyLeadChange = false;
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            const std::string what = std::string(p.file) + " seed " + std::to_string(seed);
            const Compiled none = compileWith(src, seed, std::nullopt), def = compileWith(src, seed, DEF), ba = compileWith(src, seed, BA),
                           ba2 = compileWith(src, seed, BA);
            compiles += 4;
            EXPECT(none.ok && def.ok && ba.ok && ba2.ok, what + ": compiles in every mode");
            if (!(none.ok && def.ok && ba.ok && ba2.ok)) continue;
            EXPECT(none.smfSha == def.smfSha, what + ": default equals no option");
            EXPECT(ba.smfSha == ba2.smfSha, what + ": boundary-aware deterministic");
            EXPECT(ba.codes == def.codes, what + ": no new diagnostic");
            const int leadDiffs = compareTracks(def.comp, ba.comp, what);
            anyLeadChange = anyLeadChange || leadDiffs > 0;
            if (p.leadChanges) closings += checkClosing(ba.comp, p.closing, what);
            else EXPECT(leadDiffs == 0, what + ": lead unchanged (unplaceable or THEME)");
        }
        if (p.leadChanges) EXPECT(anyLeadChange, std::string(p.file) + ": boundary-aware changes the lead for at least one seed");
    }
    EXPECT(closings >= 12, "closing checked in at least 12 planted sections (got " + std::to_string(closings) + ")");

    // plan item 004 songs: default identity, determinism, non-lead identity.
    std::vector<fs::path> mains;
    for (const auto& e : fs::directory_iterator(r6004))
        if (e.path().extension() == ".mgl") mains.push_back(e.path());
    std::sort(mains.begin(), mains.end());
    EXPECT(mains.size() == 24, "24 R6-004 songs (got " + std::to_string(mains.size()) + ")");
    for (const auto& m : mains) {
        const std::string src = readFile(m);
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            const std::string what = m.filename().string() + " seed " + std::to_string(seed);
            const Compiled none = compileWith(src, seed, std::nullopt), def = compileWith(src, seed, DEF), ba = compileWith(src, seed, BA);
            compiles += 3;
            EXPECT(none.ok && def.ok && ba.ok, what + ": compiles");
            if (!(none.ok && def.ok && ba.ok)) continue;
            EXPECT(none.smfSha == def.smfSha, what + ": default equals no option");
            EXPECT(ba.codes == def.codes, what + ": no new diagnostic");
            compareTracks(def.comp, ba.comp, what);
            if (seed == 1) EXPECT(ba.smfSha == compileWith(src, seed, BA).smfSha, what + ": boundary-aware deterministic");
        }
    }

    if (failures) {
        std::printf("r6_boundary_melody_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_boundary_melody_check: OK (%d compiles, %d closed sections, %zu R6-004 songs)\n", compiles, closings, mains.size());
    return 0;
}
