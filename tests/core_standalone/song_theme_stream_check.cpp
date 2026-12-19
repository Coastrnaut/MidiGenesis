// MG-1474: the song-level theme stream of MGL compile (CompileOptions::songTheme). With the option a lead track's
// engine runs draw from one stream for the whole song, so its sections open on the song's first phrase; the compile
// reports the lead's phrase structure. Without it every output is byte-identical to a compile with default options.
// Offline, Qt-free.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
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


// Independent oracle (the test's own reading of FR-005): sections after the first whose first two-bar phrase has the same
// onsets as the song's first phrase, or at least half of its top-voice intervals equal.
struct Shape {
    std::vector<Tick> onsets;
    std::vector<int> intervals;
};
Shape firstPhrase(const Track& t, Tick s0) {
    std::map<Tick, int> top;
    for (const auto& n : t.notes)
        if (n.start >= s0 && n.start < s0 + 2 * 1920) {
            auto [it, fresh] = top.emplace(n.start - s0, n.pitch);
            if (!fresh) it->second = std::max(it->second, n.pitch);
        }
    Shape s;
    int prev = -1;
    for (const auto& [t0, p] : top) {
        s.onsets.push_back(t0);
        if (prev >= 0) s.intervals.push_back(p - prev);
        prev = p;
    }
    return s;
}
bool similar(const Shape& a, const Shape& b) {
    if (a.onsets.empty() || b.onsets.empty()) return false;
    if (a.onsets == b.onsets) return true;
    const std::size_t n = std::min(a.intervals.size(), b.intervals.size());
    std::size_t eq = 0;
    for (std::size_t i = 0; i < n; ++i) eq += a.intervals[i] == b.intervals[i] ? 1 : 0;
    return eq >= 1 && 2 * eq >= n;
}
int oracleRecurrences(const Composition& c) {
    const Track* t = lead(c);
    if (!t) return -1;
    const Shape first = firstPhrase(*t, 0);
    int n = 0;
    for (int sec = 1; sec < 4; ++sec) n += similar(first, firstPhrase(*t, sec * 4 * 1920)) ? 1 : 0;
    return n;
}

const char* kEngine = "motif_repetition";

}  // namespace

MG_TEST_MAIN(song_theme_stream_check) {
    const std::vector<std::string> probe = {"motif_repetition", "motif_sequence_up", "phrase_sentence", "antecedent_consequent",
                                            "contour_arch", "chord_tone_weighted"};
    for (const auto& eng : probe) {  // informational: the recurrence of candidate engines, with and without the option
        auto loaded = mgl::loadPlanSource(plan(eng));
        if (!loaded.document) continue;
        mgl::CompileOptions on;
        on.songTheme = true;
        auto a = mgl::compile(*loaded.document, on);
        auto b = mgl::compile(*loaded.document);
        if (!a.ok() || !b.ok()) continue;
        std::printf("probe %s: on %d (report %d) off %d | %s\n", eng.c_str(), oracleRecurrences(*a.composition), recurrences(a.phraseStructure),
                    oracleRecurrences(*b.composition), labels(a.phraseStructure).c_str());
    }

    const std::string source = plan(kEngine);
    auto loaded = mgl::loadPlanSource(source);
    ST_CHECK(loaded.document.has_value());
    const mgl::Document& doc = *loaded.document;

    // SC-002: option off equals default options, byte for byte, and reports nothing.
    mgl::CompileOptions off;
    off.songTheme = false;
    auto d0 = mgl::compile(doc);
    auto d1 = mgl::compile(doc, off);
    ST_CHECK(d0.ok() && d1.ok());
    ST_CHECK(smfOf(*d0.composition) == smfOf(*d1.composition));
    ST_CHECK(d0.phraseStructure.empty() && !d0.composition->metadata.count("mgl.theme_stream"));

    // SC-001, SC-003: with the option the lead's later sections open on the song's first phrase.
    mgl::CompileOptions on;
    on.songTheme = true;
    auto s1 = mgl::compile(doc, on);
    ST_CHECK(s1.ok());
    std::printf("phrase structure: %s\n", labels(s1.phraseStructure).c_str());
    ST_CHECK(s1.phraseStructure.size() == 4);
    for (std::size_t i = 0; i < 4; ++i) {
        ST_CHECK(s1.phraseStructure[i].track == "LEAD" && s1.phraseStructure[i].sectionIndex == i);
        ST_CHECK(s1.phraseStructure[i].labels.size() == 2);  // two two-bar phrases in a four-bar section
    }
    ST_CHECK(s1.phraseStructure[0].labels[0] == "A");
    ST_CHECK(recurrences(s1.phraseStructure) >= 2);
    const int withOption = oracleRecurrences(*s1.composition), without = oracleRecurrences(*d0.composition);
    ST_CHECK(withOption >= 2 && without < withOption);
    ST_CHECK(s1.composition->metadata.count("mgl.theme_stream") && s1.composition->metadata.at("mgl.theme_stream") == "song");

    // FR-003: the bass track is unchanged by the option.
    {
        const Track* b0 = nullptr;
        const Track* b1 = nullptr;
        for (const auto& t : d0.composition->tracks)
            if (t.role == TrackRole::Bass) b0 = &t;
        for (const auto& t : s1.composition->tracks)
            if (t.role == TrackRole::Bass) b1 = &t;
        ST_CHECK(b0 && b1 && b0->notes.size() == b1->notes.size());
        for (std::size_t i = 0; i < b0->notes.size(); ++i)
            ST_CHECK(b0->notes[i].start == b1->notes[i].start && b0->notes[i].pitch == b1->notes[i].pitch && b0->notes[i].duration == b1->notes[i].duration);
    }

    // SC-004: deterministic.
    auto s2 = mgl::compile(doc, on);
    ST_CHECK(s2.ok() && smfOf(*s2.composition) == smfOf(*s1.composition) && labels(s2.phraseStructure) == labels(s1.phraseStructure));

    // Position keys give the song stream too.
    mgl::CompileOptions pos = on;
    pos.cellSeedKeys = mgl::CellSeedKeys::Position;
    auto sp = mgl::compile(doc, pos);
    ST_CHECK(sp.ok() && sp.phraseStructure.size() == 4);

    // Replay with the option reproduces the compile.
    {
        const mgl::Replay r = mgl::replayPlan(source, on.seed, gen::EngineMode::Default, gen::EngineFamily::Declared, false, 0, true);
        ST_CHECK(r.ok() && r.smf == smfOf(*s1.composition));
        const mgl::Replay plain = mgl::replayPlan(source, on.seed);
        ST_CHECK(plain.ok() && plain.smf == smfOf(*d0.composition));
    }
    std::printf("song_theme_stream_check: OK\n");
    return 0;
}
