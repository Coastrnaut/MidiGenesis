// MG-1440 cli.style_profile.from_own_midi (core part, Qt-free): the style profile is simple statistics of the given
// songs. Planted: a.mid 90 BPM E major (piano, program 0), b.mid 100 BPM E major (piano + bass, program 33), c.mid
// 110 BPM C major (piano) plus a drum track (channel 10, program 5, never counted). Expected: tempo 90..110, median
// 100, key E:major, programs [0, 33], three sources in name order, the declaration, and no field beyond the listed
// statistics. With a WORK argument the three songs are written as WORK/own/{a,b,c}.mid for the CLI script.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/style_profile.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBar = 1920;

Track chordTrack(Composition& c, const char* name, int program, int channel, const std::vector<int>& pitches, int bars) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.program = program;
    t.channel = channel;
    for (int b = 0; b < bars; ++b)
        for (int p : pitches) t.notes.push_back({c.allocateId(), Tick(b) * kBar, kBar / 2, p, 90});
    return t;
}

Composition song(double bpm, const std::vector<int>& triad, bool bass, bool drums) {
    Composition c;
    c.timeMap.setTempos({TempoChange{0, static_cast<std::uint32_t>(60'000'000.0 / bpm + 0.5)}});
    c.tracks.push_back(chordTrack(c, "piano", 0, 0, triad, 4));
    if (bass) c.tracks.push_back(chordTrack(c, "bass", 33, 1, {triad[0] - 24, triad[0] - 24, triad[0] - 24, triad[0] - 24}, 4));
    if (drums) c.tracks.push_back(chordTrack(c, "drums", 5, 9, {36, 38, 42, 42, 42, 42, 42, 42, 42, 42}, 4));
    return c;
}

}  // namespace

MG_TEST_MAIN_ARGS(style_profile_check, int argc, char** argv) {
    const std::vector<int> eMajor = {64, 68, 71, 76}, cMajor = {60, 64, 67, 72};
    const Composition a = song(90, eMajor, false, false), b = song(100, eMajor, true, false), c = song(110, cMajor, false, true);
    const auto p = deriveStyleProfile({{"a.mid", "aa", &a}, {"b.mid", "bb", &b}, {"c.mid", "cc", &c}});
    CHECK(p.tempoMin == 90 && p.tempoMax == 110 && p.tempo == 100);
    CHECK(p.key && *p.key == "E:major");
    CHECK(p.programs == std::vector<int>({0, 33}));  // piano 48 notes, bass 16; drums (channel 10) excluded
    CHECK(p.sources.size() == 3 && p.sources[0].first == "a.mid" && p.sources[2].second == "cc");
    CHECK(p.notesPerBar == 8.0);  // a 4, b 8, c 14 notes per bar (drum notes count as notes); median 8

    // Only the listed statistics: top-level and defaults keys are exactly these (no weights or other data).
    const Json j = styleProfileJson(p);
    std::set<std::string> top, defs;
    for (const auto& [k, v] : j.asObject()) top.insert(k);
    for (const auto& [k, v] : j["defaults"].asObject()) defs.insert(k);
    CHECK(top == std::set<std::string>({"schema", "declaration", "sources", "defaults", "method"}));
    CHECK(defs == std::set<std::string>({"tempo_min", "tempo_max", "tempo", "key", "notes_per_bar", "programs"}));
    CHECK(j["declaration"].asString() == kStyleDeclaration);
    CHECK(j["method"].asString().find("No model is trained and no weights are stored") != std::string::npos);
    auto d = styleProfileDefaults(j);
    CHECK(d && d.value().tempo == 100 && d.value().key && *d.value().key == "E:major");

    // Even count: lower middle tempo; key tie: the key met first in name order.
    const auto two = deriveStyleProfile({{"c.mid", "cc", &c}, {"a.mid", "aa", &a}});
    CHECK(two.tempo == 90 && two.key && *two.key == "C:major");

    // A file without pitched notes counts for tempo, not for key; with none, the key is absent.
    Composition drumsOnly;
    drumsOnly.tracks.push_back(chordTrack(drumsOnly, "drums", 0, 9, {36, 38}, 2));
    const auto noKey = deriveStyleProfile({{"d.mid", "dd", &drumsOnly}});
    CHECK(!noKey.key && noKey.programs.empty() && noKey.tempo == 120);
    CHECK(!styleProfileJson(noKey)["defaults"].contains("key"));

    // A profile without the declaration, or of another schema, is refused.
    Json noDecl = j;
    noDecl["declaration"] = Json("");
    CHECK(!styleProfileDefaults(noDecl) && styleProfileDefaults(noDecl).error().code == "style.profile.declaration");
    Json other = j;
    other["schema"] = Json("x");
    CHECK(styleProfileDefaults(other).error().code == "style.profile.schema");

    if (argc > 1) {
        const std::filesystem::path own = std::filesystem::path(argv[1]) / "own";
        std::filesystem::create_directories(own);
        const Composition* songs[] = {&a, &b, &c};
        const char* names[] = {"a.mid", "b.mid", "c.mid"};
        for (int i = 0; i < 3; ++i) CHECK(midi::writeFileAtomic((own / names[i]).string(), midi::writeSmf(midi::compositionToSmf(*songs[i]))).ok());
    }
    std::printf("style_profile_check: OK\n");
    return 0;
}
