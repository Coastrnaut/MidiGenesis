// MG-3497: additive groupings by role, hat density apart from the unit, hats rewritten alone.
// Parts (argument):
//   roles  (AC-1): one request under 3+2+2 and 2+2+3 in 7/8: for each grouping kick, snare, hats and a bass part
//          (accented with applyAdditiveAccents) are at their stated places; kick, snare and hats differ between the
//          two groupings; the report keeps the two groupings apart;
//   counts (AC-2): hatsPerUnit 2 doubles the hats and leaves kicks, kick accents and snares as with 1; counts are read
//          from the notes (a planted list gives its own counts); 3 divides the unit of 240 and is accepted, 5 is
//          refused (rhythm.bad_hats);
//   hats   (AC-3): rewriting the hats of a pattern with hatsPerUnit 2 keeps every kick, snare and tom note exactly
//          and notes outside the span; a locked hat stays, gets no new hat on top, and the report counts replaced,
//          open, pedal, locked and added hats. (Other tracks are never passed to the rewrite, so the bass cannot change.)
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: additive_groupings_check [part].
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/rhythm_guide.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

TimeMap sevenEight() {
    TimeMap tm(480);
    tm.setMeter(0, 7, 8);
    return tm;
}

std::vector<Note> bassPart() {  // one note on every eighth of bar 1, velocity 70
    std::vector<Note> v;
    for (int i = 0; i < 7; ++i) v.push_back(Note{0, static_cast<Tick>(i) * 240, 200, 36 + i, 70});
    return v;
}

int partRoles() {
    const TimeMap tm = sevenEight();
    AdditiveDrumSpec base;
    base.unit = 240;
    base.bars = 2;
    auto cmp = compareAdditiveGroupings(base, {3, 2, 2}, {2, 2, 3}, tm, {{"bass", bassPart()}});
    CHECK(cmp.ok());
    const auto& c = cmp.value();
    CHECK(c.a.size() == 4 && c.b.size() == 4);
    for (const auto* side : {&c.a, &c.b})
        for (const auto& r : *side) {
            if (!r.atStatedPlaces) std::fprintf(stderr, "%s not at its stated places\n", r.role.c_str());
            CHECK(r.atStatedPlaces);
        }
    CHECK((c.a[0].stated == std::vector<Tick>{0, 720, 1200}));  // 3+2+2
    CHECK((c.b[0].stated == std::vector<Tick>{0, 480, 960}));   // 2+2+3
    CHECK((c.a[1].placed == std::vector<Tick>{1200}) && (c.b[1].placed == std::vector<Tick>{960}));
    CHECK((c.a[3].placed == std::vector<Tick>{0, 720, 1200}) && (c.b[3].placed == std::vector<Tick>{0, 480, 960}));
    for (const char* role : {"kick", "snare", "hats", "bass"})
        CHECK(std::find(c.differ.begin(), c.differ.end(), role) != c.differ.end());
    CHECK((c.groupsA == std::vector<int>{3, 2, 2}) && (c.groupsB == std::vector<int>{2, 2, 3}));
    return 0;
}

int partCounts() {
    const TimeMap tm = sevenEight();
    AdditiveDrumSpec one;
    one.groups = {2, 2, 3};
    one.bars = 2;
    AdditiveDrumSpec two = one;
    two.hatsPerUnit = 2;
    auto p1 = additiveDrumPattern(one, tm);
    auto p2 = additiveDrumPattern(two, tm);
    CHECK(p1.ok() && p2.ok());
    auto c1 = countAdditiveHits(p1.value(), one.groups, one.unit, tm);
    auto c2 = countAdditiveHits(p2.value(), two.groups, two.unit, tm);
    CHECK(c1.ok() && c2.ok());
    CHECK(c1.value().kicks == 6 && c1.value().kickAccents == 6 && c1.value().snares == 2 && c1.value().hats == 14 && c1.value().hatAccents == 6);
    CHECK(c2.value().kicks == c1.value().kicks && c2.value().kickAccents == c1.value().kickAccents && c2.value().snares == c1.value().snares);
    CHECK(c2.value().hats == 28 && c2.value().hatAccents == 6);
    // counts come from the notes: a planted list
    const std::vector<Note> planted{{0, 0, 60, 36, 110}, {0, 240, 60, 36, 90}, {0, 480, 60, 42, 80}, {0, 960, 60, 38, 100}};
    auto cp = countAdditiveHits(planted, {2, 2, 3}, 240, tm);
    CHECK(cp.ok() && cp.value().kicks == 2 && cp.value().kickAccents == 1 && cp.value().hats == 1 && cp.value().hatAccents == 1 && cp.value().snares == 1);
    AdditiveDrumSpec bad = one;
    bad.hatsPerUnit = 5;
    auto pb = additiveDrumPattern(bad, tm);
    CHECK(!pb.ok() && pb.error().code == "rhythm.bad_hats");
    AdditiveDrumSpec three = one;
    three.hatsPerUnit = 3;
    CHECK(additiveDrumPattern(three, tm).ok());
    return 0;
}

int partHats() {
    const TimeMap tm = sevenEight();
    AdditiveDrumSpec spec;
    spec.groups = {3, 2, 2};
    spec.bars = 2;
    auto pat = additiveDrumPattern(spec, tm);
    CHECK(pat.ok());
    std::vector<Note> drums = pat.value();
    drums.push_back(Note{0, 1680 * 2 + 10, 60, 45, 80});  // a tom after the span (bar 3)
    AdditiveDrumSpec denser = spec;
    denser.hatsPerUnit = 2;
    auto out = rewriteAdditiveHats(drums, denser, tm);
    CHECK(out.ok());
    auto nonHats = [](const std::vector<Note>& v) {
        std::vector<std::pair<Tick, int>> r;
        for (const auto& n : v)
            if (n.pitch != 42 && n.pitch != 44 && n.pitch != 46) r.emplace_back(n.start, n.pitch * 1000 + n.velocity);
        std::sort(r.begin(), r.end());
        return r;
    };
    CHECK(nonHats(drums) == nonHats(out.value()));
    const auto hats = std::count_if(out.value().begin(), out.value().end(), [](const Note& n) { return n.pitch == 42; });
    CHECK(hats == 28);
    // lead 2026-12-12 23:48: locked hats stay, no new hat on top of one, and the report counts what was replaced.
    std::vector<Note> withLocks = drums;
    for (auto& n : withLocks)
        if (n.pitch == 42 && n.start == 240) n.locked = true;  // one locked closed hat (eighth 2 of bar 1)
    withLocks.push_back(Note{0, 480, 60, 46, 75});            // an unlocked open hat
    withLocks.push_back(Note{0, 1680 + 480, 60, 44, 60});     // an unlocked pedal hat in bar 2
    AdditiveHatRewrite rep;
    auto locked = rewriteAdditiveHats(withLocks, denser, tm, &rep);
    CHECK(locked.ok());
    CHECK(std::count_if(locked.value().begin(), locked.value().end(), [](const Note& n) { return n.locked && n.pitch == 42 && n.start == 240; }) == 1);
    CHECK(std::count_if(locked.value().begin(), locked.value().end(), [](const Note& n) { return n.start == 240 && n.pitch == 42; }) == 1);
    CHECK(rep.keptLocked == 1 && rep.openReplaced == 1 && rep.pedalReplaced == 1);
    CHECK(rep.replaced == 13 + 2 && rep.added == 27);  // 14 closed hats less the locked one, plus the open and the pedal hat
    CHECK(nonHats(withLocks) == nonHats(locked.value()));  // kicks, snares and the tom exactly as before
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(additive_groupings_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if ((which.empty() || which == "roles") && partRoles() != 0) return 1;
    if ((which.empty() || which == "counts") && partCounts() != 0) return 1;
    if ((which.empty() || which == "hats") && partHats() != 0) return 1;
    std::printf("additive_groupings_check: OK\n");
    return 0;
}
