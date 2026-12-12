// MG-1271 Qt-free check core.mgl_rename_stable: with position-keyed cell streams, renaming a track or a section of an
// MGL plan leaves every realised note unchanged (canonical SMF bytes identical for the same seed); with today's
// name-keyed streams the same rename changes the notes; and a real edit of one cell changes only that cell.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

constexpr std::uint64_t kSeed = 7;
constexpr Tick kSectionTicks = 4 * 384;  // PPQ 96, 4/4, 4 bars

std::string plan(const std::string& lead, const std::string& sectionB, const std::string& leadOverride = {}) {
    return "MGL 1\nCOMPOSITION \"Rename\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION " + sectionB +
           " 4 BARS\nHARMONY { C | Am | F | G | C | F | G | C }\nTRACK " + lead +
           " { ENGINE contour_arch; ROLE lead; REGISTER C5..C6; VARIATION 0.5" + leadOverride +
           " }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass; VARIATION 0.5 }\n";
}

std::optional<Composition> compiled(const std::string& text, mgl::CellSeedKeys keys) {
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) {
        for (const auto& d : parsed.diagnostics) std::fprintf(stderr, "parse: %s %s\n", d.code.c_str(), d.message.c_str());
        return std::nullopt;
    }
    mgl::CompileOptions o;
    o.seed = kSeed;
    o.cellSeedKeys = keys;
    auto r = mgl::compile(*parsed.document, o);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "compile: %s %s\n", d.code.c_str(), d.message.c_str());
        return std::nullopt;
    }
    return r.composition;
}

// The standard MIDI file with names, section labels and metadata replaced by fixed placeholders.
std::vector<std::uint8_t> canonicalMidi(Composition c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i) c.tracks[i].name = "T" + std::to_string(i);
    for (std::size_t i = 0; i < c.sections.size(); ++i) c.sections[i].label = "S" + std::to_string(i);
    c.metadata.clear();
    return midi::writeSmf(midi::compositionToSmf(c));
}

std::vector<Note> notesIn(const Composition& c, std::size_t track, Tick from, Tick to) {
    std::vector<Note> out;
    for (Note n : c.tracks[track].notes)
        if (n.start >= from && n.start < to) {
            n.id = 0;
            out.push_back(n);
        }
    return out;
}

int run() {
    using K = mgl::CellSeedKeys;
    CHECK(std::string(mgl::cellSeedKeysName(K::Name)) == "name" && std::string(mgl::cellSeedKeysName(K::Position)) == "position");
    const auto base = compiled(plan("LEAD", "B"), K::Position);
    const auto trackRenamed = compiled(plan("MELODY", "B"), K::Position);
    const auto sectionRenamed = compiled(plan("LEAD", "CHORUS"), K::Position);
    CHECK(base && trackRenamed && sectionRenamed);
    CHECK(base->tracks.size() == 2 && !base->tracks[0].notes.empty() && !base->tracks[1].notes.empty());
    CHECK(trackRenamed->tracks[0].name != base->tracks[0].name);  // the rename reached the song
    CHECK(canonicalMidi(*trackRenamed) == canonicalMidi(*base));
    CHECK(canonicalMidi(*sectionRenamed) == canonicalMidi(*base));

    // Today's name keys: the same rename draws new notes for the renamed track.
    const auto nameBase = compiled(plan("LEAD", "B"), K::Name);
    const auto nameRenamed = compiled(plan("MELODY", "B"), K::Name);
    CHECK(nameBase && nameRenamed);
    CHECK(canonicalMidi(*nameRenamed) != canonicalMidi(*nameBase));

    // A real edit of one cell (LEAD in section B) changes only that cell, in both modes.
    for (K k : {K::Position, K::Name}) {
        const auto before = compiled(plan("LEAD", "B"), k);
        const auto after = compiled(plan("LEAD", "B", "; IN B { VARIATION 1 }"), k);
        CHECK(before && after);
        CHECK(notesIn(*after, 0, 0, kSectionTicks) == notesIn(*before, 0, 0, kSectionTicks));
        CHECK(notesIn(*after, 0, kSectionTicks, 2 * kSectionTicks) != notesIn(*before, 0, kSectionTicks, 2 * kSectionTicks));
        CHECK(notesIn(*after, 1, 0, 2 * kSectionTicks) == notesIn(*before, 1, 0, 2 * kSectionTicks));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(mgl_rename_stable_check) {
    if (run() != 0) return 1;
    std::puts("mgl_rename_stable_check: OK");
    return 0;
}
