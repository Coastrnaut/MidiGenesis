// MG-1539 backlog.cap_0180.ac05_every_lead_engine_follows_chords: every built-in lead engine (roles include Lead), run in
// chord-following mode on the catalogue fixture (D minor, i-VI-III-VII), puts chord tones on the strong beats under each
// chord (specs/1539-mg-1539-generation-engines-musician-create-part-1-of-2-part-5).
// The check is computed here, independently of the snap: a strong-beat note (beat 1, beat 3 in 4/4, beat 4 in 6/x,
// onset exactly on the beat) under a chord must have a chord pitch class, unless no chord tone lies within 5 semitones
// of it inside the register. Checks:
//   1. every lead engine that accepts the fixture passes in chord-following mode;
//   2. a planted off-chord line fails the check (the test can catch an engine that ignores chords);
//   3. engines without chord_snap keep their plain timing, velocity and count (only pitches on strong beats may move);
//   4. an engine refusing the fixture refuses with the same code in both modes;
//   5. chord-following runs twice give the same notes.
// Prints how many lead engines ignore the chords in the plain mode (information, not a pass rule).
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: lead_chord_follow_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

int pcOf(int p) { return ((p % 12) + 12) % 12; }

bool strongBeat(const Context& ctx, Tick t) {
    const int bar = ctx.timeMap.tickToBar(t).bar;
    const Tick pos = t - ctx.barTick(bar), beat = ctx.beatTicks(bar);
    if (pos < 0 || beat <= 0 || pos % beat != 0) return false;
    const Tick k = pos / beat;
    const int num = ctx.timeMap.meterAtBar(bar).numerator;
    return k == 0 || (num == 4 && k == 2) || (num == 6 && k == 3);
}

bool tone(const ChordEvent& ch, int pitch) {
    return std::any_of(ch.pitchClasses.begin(), ch.pitchClasses.end(), [&](int c) { return pcOf(c) == pcOf(pitch); });
}

// Strong-beat notes off the chord that could have reached a chord tone within a fourth inside [low, high].
int offChord(const std::vector<Note>& notes, const Context& ctx, int low, int high) {
    int bad = 0;
    for (const auto& n : notes) {
        if (!strongBeat(ctx, n.start)) continue;
        const ChordEvent* ch = ctx.chordAt(n.start);
        if (!ch || ch->pitchClasses.empty() || tone(*ch, n.pitch)) continue;
        bool reachable = false;
        for (int d = -5; d <= 5; ++d) {
            const int q = n.pitch + d;
            if (d != 0 && q >= std::max(0, low) && q <= std::min(127, high) && tone(*ch, q)) reachable = true;
        }
        if (reachable) ++bad;
    }
    return bad;
}

bool sameTiming(const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].start != b[i].start || a[i].duration != b[i].duration || a[i].velocity != b[i].velocity) return false;
    return true;
}

bool samePitches(const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].pitch != b[i].pitch || a[i].start != b[i].start) return false;
    return true;
}

}  // namespace

MG_TEST_MAIN(lead_chord_follow_check) {
    const GeneratorRegistry& reg = GeneratorRegistry::builtin();
    const RandomStream seed(kCatalogFixtureSeed);

    // 2. planted off-chord line: E on beat 1 of bar 1 under D minor (D F A) fails; D there passes.
    const Context fx = catalogFixtureContext();
    const ChordEvent* first = fx.chordAt(fx.barTick(0));
    CHECK(first && !first->pitchClasses.empty());
    CHECK(offChord({{0, fx.barTick(0), 240, 64, 90}}, fx, 55, 84) == 1);
    CHECK(offChord({{0, fx.barTick(0), 240, 62, 90}}, fx, 55, 84) == 0);

    int leads = 0, accepted = 0, plainIgnoring = 0;
    for (const auto& s : reg.list()) {
        if (!isLeadEngine(s)) continue;
        ++leads;
        const StrategyInput in = catalogFixtureInput(s);
        auto plain = reg.run(s.id, in, seed);
        auto follow = runFollowingChords(reg, s.id, in, seed);
        // 4. refusals unchanged.
        if (!plain) {
            if (follow) std::fprintf(stderr, "%s: refuses plain (%s) but not following\n", s.id.c_str(), plain.error().code.c_str());
            CHECK(!follow && follow.error().code == plain.error().code);
            continue;
        }
        if (!follow) std::fprintf(stderr, "%s: following refused: %s\n", s.id.c_str(), follow.error().code.c_str());
        CHECK(follow.ok());
        ++accepted;
        if (offChord(plain.value(), in.ctx, in.low, in.high) > 0) ++plainIgnoring;
        // 1. chord tones on strong beats.
        const int bad = offChord(follow.value(), in.ctx, in.low, in.high);
        if (bad > 0) std::fprintf(stderr, "%s: %d strong-beat notes off the chord\n", s.id.c_str(), bad);
        CHECK(bad == 0);
        // 3. without chord_snap only strong-beat pitches may move.
        const bool declares = std::any_of(s.params.begin(), s.params.end(), [](const ParamSpec& p) { return p.name == "chord_snap"; });
        if (!declares) {
            CHECK(sameTiming(plain.value(), follow.value()));
            for (std::size_t i = 0; i < plain.value().size(); ++i)
                if (!strongBeat(in.ctx, plain.value()[i].start)) CHECK(plain.value()[i].pitch == follow.value()[i].pitch);
        }
        // 5. deterministic.
        auto again = runFollowingChords(reg, s.id, in, seed);
        CHECK(again.ok() && samePitches(again.value(), follow.value()));
    }
    CHECK(leads > 0 && accepted > 0);
    std::printf("plain mode: %d of %d lead engines ignore chords on some strong beat (%d lead engines, %d refuse the fixture)\n",
                plainIgnoring, accepted, leads, leads - accepted);
    std::printf("lead_chord_follow_check: OK\n");
    return 0;
}
