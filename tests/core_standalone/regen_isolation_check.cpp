// MG-3051 (CX012-0012) regeneration stream isolation: a renamed track regenerates the same notes, an explicit reseed
// changes them, and a planted name-keyed regeneration is rejected by the same oracle. Qt-free, offline; links mg_core.
// Modes (each prints "regen_isolation_check: OK <mode>"):
//   rename   bass bars 5-8 with seed 7, compared with (a) the bass renamed "Low end", (b) also the section "Verse" renamed
//            "Verse 1", (c) case (a) with the context arm, (d) bass and drums swapping names, then the bass renamed
//            "low end" (case only); and a {bass, drums} request with only the bass renamed leaves both tracks unchanged
//   reseed   seeds 7 and 8 differ (the case is never vacuous), seed 7 again gives the first notes back, and in the basic
//            arm the bass of a {bass} request equals the bass of a {bass, drums} request
//   planted  a test-local regeneration whose seed is mixed with the track name changes its notes on a rename, so the
//            oracle renameStable() rejects it, and accepts the product route
// The bass engine is bass_walking, which draws from its stream (FR-002: the reseed case must not be vacuous).
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/edit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
constexpr Tick kBar = 1920;
constexpr int kFrom = 4, kTo = 8;  // bars 5-8

using Fresh = std::vector<std::tuple<Tick, Tick, int, int>>;  // start, duration, pitch, velocity

Composition song() {
    Composition c;
    c.title = "isolation";
    c.sections = {{"Intro", "intro", 0, 4, 0.5, 0.5, false}, {"Verse", "verse", 4, 8, 0.5, 0.5, false}, {"Outro", "outro", 12, 4, 0.5, 0.5, false}};
    for (int b = 0; b < 16; ++b) {
        ChordEvent ch;
        ch.start = b * kBar;
        ch.duration = kBar;
        const bool four = b % 2 == 1;
        ch.symbol = four ? "F" : "C";
        ch.roman = four ? "IV" : "I";
        ch.root = four ? 5 : 0;
        ch.pitchClasses = four ? std::vector<int>{5, 9, 0} : std::vector<int>{0, 4, 7};
        c.chords.push_back(ch);
    }
    Track chords; chords.id = c.allocateId(); chords.name = "Chords"; chords.role = TrackRole::Chords; chords.channel = 2;
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.engine = "bass_walking";
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.role = TrackRole::Drums; drums.channel = 9; drums.engine = "drums_rock";
    for (int b = 0; b < 16; ++b) {
        for (int p : {60, 64, 67}) chords.notes.push_back({c.allocateId(), b * kBar, kBar, p + (b % 2 ? 5 : 0), 70});
        bass.notes.push_back({c.allocateId(), b * kBar, 960, b % 2 ? 41 : 36, 100});
        for (int q = 0; q < 4; ++q) drums.notes.push_back({c.allocateId(), b * kBar + q * 480, 120, q % 2 ? 38 : 36, 100});
    }
    c.tracks = {chords, bass, drums};
    return c;
}

Fresh freshNotes(const Composition& c, StableId track) {
    Fresh out;
    const auto t = std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& x) { return x.id == track; });
    if (t == c.tracks.end()) return out;
    for (const Note& n : t->notes)
        if (n.start >= kFrom * kBar && n.start < kTo * kBar) out.emplace_back(n.start, n.duration, n.pitch, n.velocity);
    std::sort(out.begin(), out.end(), [](const auto& x, const auto& y) {
        return std::get<0>(x) != std::get<0>(y) ? std::get<0>(x) < std::get<0>(y) : std::tie(std::get<2>(x), std::get<1>(x), std::get<3>(x)) < std::tie(std::get<2>(y), std::get<1>(y), std::get<3>(y));
    });
    return out;
}

// The product route: edit::regenerateRegion on a copy, bars 5-8. A refusal ends the program with exit 1: the unregenerated
// copies of a song and its renamed twin are equal, so every rename case would pass without a single new note.
Composition regen(Composition c, const std::vector<StableId>& tracks, std::uint64_t seed, bool contextAware = false) {
    edit::RegenSpec s;
    s.tracks = tracks;
    s.startBar = kFrom;
    s.endBar = kTo;
    s.seed = seed;
    s.contextAware = contextAware;
    auto r = edit::regenerateRegion(c, s);
    if (!r) {
        std::fprintf(stderr, "CHECK failed: regeneration refused: [%s] %s\n", r.error().code.c_str(), r.error().message.c_str());
        std::exit(1);
    }
    return c;
}

// The planted name-keyed regeneration (FR-004): the same route with the seed mixed with the track's name.
Composition regenNameKeyed(Composition c, StableId track, std::uint64_t seed) {
    const std::string name = c.findTrack(track)->name;
    return regen(std::move(c), {track}, seed ^ fnv1a64(name));
}

Composition renamed(Composition c, StableId track, const std::string& name) {
    c.findTrack(track)->name = name;
    return c;
}

// The oracle: the fresh notes of `track` are equal before and after renaming it "Low end".
bool renameStable(const std::function<Composition(const Composition&, StableId)>& route, const Composition& base, StableId track) {
    return freshNotes(route(base, track), track) == freshNotes(route(renamed(base, track, "Low end"), track), track);
}

int renameMode() {
    const Composition c = song();
    const StableId bass = c.tracks[1].id, drums = c.tracks[2].id;
    const Fresh first = freshNotes(regen(c, {bass}, 7), bass);
    CHECK(!first.empty());
    CHECK(first != freshNotes(c, bass));  // the bars were really written again
    CHECK(freshNotes(regen(renamed(c, bass, "Low end"), {bass}, 7), bass) == first);  // (a)
    Composition verse = renamed(c, bass, "Low end");
    verse.sections[1].label = "Verse 1";
    CHECK(freshNotes(regen(verse, {bass}, 7), bass) == first);  // (b)
    const Fresh context = freshNotes(regen(c, {bass}, 7, true), bass);  // (c)
    CHECK(!context.empty() && context != freshNotes(c, bass));
    CHECK(freshNotes(regen(renamed(c, bass, "Low end"), {bass}, 7, true), bass) == context);
    Composition swapped = renamed(renamed(c, bass, "Drums"), drums, "Bass");  // (d) the names swap, then a case-only rename
    CHECK(freshNotes(regen(swapped, {bass}, 7), bass) == first);
    CHECK(freshNotes(regen(renamed(swapped, bass, "drums"), {bass}, 7), bass) == first);
    // Two tracks in one request, only the bass renamed: both tracks keep their fresh notes.
    const Composition both = regen(c, {bass, drums}, 7), bothRenamed = regen(renamed(c, bass, "Low end"), {bass, drums}, 7);
    CHECK(freshNotes(both, bass) != freshNotes(c, bass) && !freshNotes(both, drums).empty() && freshNotes(both, drums) != freshNotes(c, drums));
    CHECK(freshNotes(both, bass) == freshNotes(bothRenamed, bass) && freshNotes(both, drums) == freshNotes(bothRenamed, drums));
    std::printf("rename: 5 of 5 rename cases give identical notes (%zu fresh bass notes)\n", first.size());
    std::printf("regen_isolation_check: OK rename\n");
    return 0;
}

int reseed() {
    const Composition c = song();
    const StableId bass = c.tracks[1].id, drums = c.tracks[2].id;
    const Fresh seven = freshNotes(regen(c, {bass}, 7), bass), eight = freshNotes(regen(c, {bass}, 8), bass);
    if (seven == eight) std::fprintf(stderr, "reseed case vacuous: seeds 7 and 8 gave equal notes\n");
    CHECK(seven != eight);
    CHECK(freshNotes(regen(c, {bass}, 7), bass) == seven);
    CHECK(freshNotes(regen(c, {bass, drums}, 7), bass) == seven);  // FR-003, basic arm
    std::printf("regen_isolation_check: OK reseed\n");
    return 0;
}

int planted() {
    const Composition c = song();
    const StableId bass = c.tracks[1].id;
    const auto product = [](const Composition& s, StableId t) { return regen(s, {t}, 7); };
    const auto nameKeyed = [](const Composition& s, StableId t) { return regenNameKeyed(s, t, 7); };
    CHECK(renameStable(product, c, bass));
    CHECK(!renameStable(nameKeyed, c, bass));  // the planted route is rejected
    std::printf("regen_isolation_check: OK planted\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(regen_isolation_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    return mode == "rename" ? renameMode() : mode == "reseed" ? reseed() : mode == "planted" ? planted() : 2;
}
