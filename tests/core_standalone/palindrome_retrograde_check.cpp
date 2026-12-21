// MG-3788 backlog.cap_0504.ac04_exact_retrograde_palindrome: with exact_retrograde 1 the palindrome engine's second
// half is the exact retrograde of its first half, notes and durations both (contract
// specs/3788-mg-3788-palindrome-exact-retrograde/contracts/exact-retrograde.md). Steps:
//   1. the parameter is listed: exact_retrograde, 0..1, default 0, whole number, opt-in; version stays 1;
//   2. no setting and 0 give the same notes (today's bar-order mirror);
//   3. on the catalogue fixture (8 bars) and on 3 bars, every note is a first-half note (2 s + d <= span) or the
//      mirror of one (start span - s - d, same length, pitch and velocity), and every first-half note has its mirror;
//      the first-half notes are exactly today's first-half notes;
//   4. planted lines: long-short opening becomes short-long ending; a note centred on the middle appears once;
//      a line that only reversed pitches (durations kept in place) is told apart from the true retrograde;
//   5. refusals: 2 and -1 (registry.param_range), 0.5 (params.integer from the shared parameter check).
// Usage: palindrome_retrograde_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/reaction_automata.h"

using namespace mg;
using namespace mg::gen;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

using Key = std::tuple<Tick, Tick, int, int>;  // start, duration, pitch, velocity
std::vector<Key> keys(const std::vector<Note>& v) {
    std::vector<Key> k;
    for (const auto& n : v) k.emplace_back(n.start, n.duration, n.pitch, n.velocity);
    std::sort(k.begin(), k.end());
    return k;
}

// True when `notes` is exactly a first half plus its mirror (the definition of FR-003/FR-004).
bool isExactRetrograde(const std::vector<Note>& notes, Tick t0, Tick t1, int* firstHalf = nullptr) {
    const Tick span = t1 - t0;
    std::vector<Note> first;
    for (const auto& n : notes) if (2 * (n.start - t0) + n.duration <= span) first.push_back(n);
    std::vector<Note> expect = first;
    for (const auto& n : first) {
        const Tick s = n.start - t0;
        if (2 * s + n.duration < span) {
            Note m = n;
            m.start = t0 + span - s - n.duration;
            expect.push_back(m);
        }
    }
    if (firstHalf) *firstHalf = static_cast<int>(first.size());
    return keys(expect) == keys(notes);
}

Note note(Tick s, Tick d, int p, int v) {
    Note n;
    n.start = s;
    n.duration = d;
    n.pitch = p;
    n.velocity = v;
    return n;
}

}  // namespace

MG_TEST_MAIN(palindrome_retrograde_check) {
    const auto& reg = GeneratorRegistry::builtin();
    const std::string id = "ra_reversible_palindrome";
    auto info = reg.info(id);
    check(info.ok(), "ra_reversible_palindrome is registered");
    if (!info.ok()) return 1;
    const ParamSpec* spec = nullptr;
    for (const auto& p : info.value().params) if (p.name == "exact_retrograde") spec = &p;
    check(spec && spec->min == 0 && spec->max == 1 && spec->def == 0 && spec->integer && spec->optIn,
          "exact_retrograde 0..1, default 0, whole number, opt-in");
    check(info.value().version == 1, "engine version stays 1");
    if (!spec) return 1;

    for (int bars : {0, 3}) {  // 0 = the catalogue fixture's own bar count
        StrategyInput base = catalogFixtureInput(info.value());
        if (bars) base.bars = bars;
        const Tick t0 = base.ctx.barTick(base.startBar), t1 = base.ctx.barTick(base.startBar + base.bars);
        const std::string tag = " (" + std::to_string(base.bars) + " bars)";
        auto render = [&](int v) {
            StrategyInput in = base;
            if (v >= 0) in.params["exact_retrograde"] = v;
            auto r = reg.run(id, in, RandomStream(kCatalogFixtureSeed));
            check(r.ok(), "exact_retrograde " + std::to_string(v) + " renders" + tag);
            return r.ok() ? r.value() : std::vector<Note>{};
        };
        const auto none = render(-1), off = render(0), on = render(1);
        check(!on.empty(), "exact retrograde gives notes" + tag);
        check(keys(none) == keys(off), "no setting equals 0" + tag);
        int firstHalf = 0;
        check(isExactRetrograde(on, t0, t1, &firstHalf) && firstHalf > 0, "second half is the exact retrograde of the first" + tag);
        check(!isExactRetrograde(off, t0, t1), "the default bar-order mirror is not an exact retrograde" + tag);
        std::vector<Note> offFirst, onFirst;
        const Tick span = t1 - t0;
        for (const auto& n : off) if (2 * (n.start - t0) + n.duration <= span) offFirst.push_back(n);
        for (const auto& n : on) if (2 * (n.start - t0) + n.duration <= span) onFirst.push_back(n);
        check(keys(offFirst) == keys(onFirst), "the first half is today's first half" + tag);
    }

    // Planted: span 0..1920; long (480) then short (240) opening, a centred note, and a pitch-only reversal.
    const Tick t0 = 0, t1 = 1920;
    const std::vector<Note> line = {note(0, 480, 60, 90), note(480, 240, 64, 70)};
    const auto rg = ra::exactRetrograde(line, t0, t1);
    const std::vector<Note> want = {note(0, 480, 60, 90), note(480, 240, 64, 70), note(1200, 240, 64, 70), note(1440, 480, 60, 90)};
    check(keys(rg) == keys(want), "planted long-short opening ends short-long");
    check(isExactRetrograde(rg, t0, t1), "planted retrograde passes the definition");
    const std::vector<Note> pitchOnly = {note(0, 480, 60, 90), note(480, 240, 64, 70), note(960, 480, 64, 70), note(1440, 240, 60, 90)};
    check(!isExactRetrograde(pitchOnly, t0, t1), "a pitch-only reversal (durations not mirrored) is refused");
    const auto centred = ra::exactRetrograde({note(720, 480, 67, 80), note(1500, 100, 50, 60)}, t0, t1);
    check(keys(centred) == keys(std::vector<Note>{note(720, 480, 67, 80)}), "a note centred on the middle appears once; second-half notes are dropped");
    check(ra::exactRetrograde({}, t0, t1).empty(), "an empty first half gives an empty result");

    const StrategyInput base = catalogFixtureInput(info.value());
    for (double bad : {2.0, -1.0}) {
        StrategyInput in = base;
        in.params["exact_retrograde"] = bad;
        auto r = reg.run(id, in, RandomStream(kCatalogFixtureSeed));
        check(!r.ok() && r.error().code == "registry.param_range", "exact_retrograde " + std::to_string(bad) + " refused with registry.param_range");
    }
    auto frac = checkStrategyParam(info.value(), "exact_retrograde", 0.5);
    check(!frac.ok() && frac.error().code == "params.integer", "exact_retrograde 0.5 refused as not a whole number");

    if (failures) {
        std::printf("palindrome_retrograde_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("palindrome_retrograde_check: OK\n");
    return 0;
}
