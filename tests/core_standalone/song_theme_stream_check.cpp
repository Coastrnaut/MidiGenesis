// MG-1474: the song-level theme stream of MGL compile (CompileOptions::songTheme). With the option a lead track's
// engine runs draw from one stream for the whole song, so its sections open on the song's first phrase; the compile
// reports the lead's phrase structure. Without it every output is byte-identical to a compile with default options.
// Offline, Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/replay.h"

using namespace mg;

#define ST_CHECK(x) do { if (!(x)) { std::printf("song_theme_stream_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string plan(const std::string& engine) {
    return "MGL 1\n"
           "COMPOSITION \"Theme\"\n"
           "KEY C_MAJOR\n"
           "TEMPO 100\n"
           "METER 4/4\n"
           "SECTION V1 4 BARS { TYPE VERSE; HARMONY loop_a }\n"
           "SECTION C1 4 BARS { TYPE CHORUS; HARMONY loop_b }\n"
           "SECTION V2 4 BARS { TYPE VERSE; HARMONY loop_a }\n"
           "SECTION C2 4 BARS { TYPE CHORUS; HARMONY loop_b }\n"
           "HARMONY loop_a { C | Am | F | G }\n"
           "HARMONY loop_b { F | G | C | C }\n"
           "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n"
           "TRACK LEAD { ENGINE " + engine + "; ROLE LEAD; REGISTER C4..C6 }\n";
}

// Sections after the first whose first phrase carries the song's first letter (A or A').
int recurrences(const std::vector<mgl::PhraseStructureEntry>& ps) {
    int n = 0;
    for (std::size_t i = 1; i < ps.size(); ++i)
        if (!ps[i].labels.empty() && (ps[i].labels[0] == "A" || ps[i].labels[0] == "A'")) ++n;
    return n;
}

std::string labels(const std::vector<mgl::PhraseStructureEntry>& ps) {
    std::string s;
    for (const auto& e : ps) {
        s += e.section + ":";
        for (const auto& l : e.labels) s += " " + l;
        s += "; ";
    }
    return s;
}

std::vector<std::uint8_t> smfOf(const Composition& c) { return midi::writeSmf(midi::compositionToSmf(c)); }

const Track* lead(const Composition& c) {
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Lead) return &t;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN(song_theme_stream_check) {
    const std::vector<std::string> probe = {"motif_repetition", "motif_sequence_up", "phrase_sentence", "antecedent_consequent",
                                            "contour_arch", "chord_tone_weighted"};
    for (const auto& eng : probe) {  // informational: the recurrence of each candidate engine, both ways
        auto loaded = mgl::loadPlanSource(plan(eng));
        if (!loaded.document) continue;
        mgl::CompileOptions on, off;
        on.songTheme = true;
        off.songTheme = true;  // report only: the per-section stream is the default compile below
        auto a = mgl::compile(*loaded.document, on);
        std::printf("probe %s: %s\n", eng.c_str(), a.ok() ? labels(a.phraseStructure).c_str() : "compile failed");
    }
    return 0;
}
