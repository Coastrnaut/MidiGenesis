// MG-2287 (extends MG-036): constrained melody conflict set and tied repeat pattern.
//   ac01 backlog.r8_014.ac01 an infeasible request names a minimal conflict set; each named one is needed.
//   ac02 backlog.r8_014.ac02 the solver keeps a repeat pattern on the melody track; ties extend the earlier note.
//   ac03 backlog.r8_014.ac03 the refusal names the set, or says a line exists when only the beam lost it.
// Qt-free, offline; seeded RandomStream only.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/generators.h"

using namespace mg;
using namespace mg::gen;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                         \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", what, __FILE__, __LINE__); \
            ++g_failures;                                                          \
        }                                                                          \
    } while (0)

Context cmajor(bool chords) {
    Context c;
    c.timeMap.setMeter(0, 4, 4);
    if (chords)
        for (int b = 0; b < 4; ++b) c.chords.push_back(ChordEvent{b * 1920, 1920, "C", "I", 0, {0, 4, 7}, -1, false});
    return c;
}

SearchConstraints infeasible() {
    SearchConstraints s;
    s.bars = 1;
    s.low = 60;
    s.high = 64;
    s.maxLeap = 1;
    s.endPitchClass = 7;  // G, outside C4..E4
    return s;
}

std::string status(const SearchConstraints& s, const Context& ctx) {
    auto r = explainMelodyConflict(s, ctx);
    return r.ok() ? r.value().status : "error:" + r.error().code;
}

void ac01() {
    const auto ctx = cmajor(false);
    auto r = explainMelodyConflict(infeasible(), ctx);
    EXPECT(r.ok() && r.value().status == "infeasible", "infeasible request");
    if (r.ok()) {
        const std::vector<std::string> want = {"range", "end_pitch"};
        EXPECT(r.value().conflict == want, "minimal conflict: range, end_pitch");
    }
    auto noRange = infeasible();
    noRange.low = 0;
    noRange.high = 127;
    EXPECT(status(noRange, ctx) == "feasible", "loosening range makes it satisfiable");
    auto noEnd = infeasible();
    noEnd.endPitchClass = -1;  // the tonic, inside the range
    EXPECT(status(noEnd, ctx) == "feasible", "loosening end_pitch makes it satisfiable");
    auto wideLeap = infeasible();
    wideLeap.maxLeap = 127;
    EXPECT(status(wideLeap, ctx) == "infeasible", "max_leap alone is not needed (not named)");
    EXPECT(status(SearchConstraints{}, cmajor(true)) == "feasible", "feasible request");
    auto ok = explainMelodyConflict(SearchConstraints{}, cmajor(true));
    EXPECT(ok.ok() && ok.value().conflict.empty(), "feasible: empty set");
}

void ac02() {
    const auto ctx = cmajor(true);
    SearchConstraints s;
    s.bars = 2;
    s.repeatOf = {-1, -1, -1, -1, 0, 1, 2, 3};
    RandomStream rng(5);
    auto m = constrainedMelody(s, ctx, rng);
    EXPECT(m.ok() && m.value().size() == 8, "eight notes");
    if (m.ok() && m.value().size() == 8)
        for (int k = 0; k < 4; ++k) EXPECT(m.value()[static_cast<std::size_t>(k + 4)].pitch == m.value()[static_cast<std::size_t>(k)].pitch, "bar 2 repeats bar 1");
    SearchConstraints t;
    t.bars = 2;
    t.repeatOf = {-1, 0};
    t.tieRepeats = true;
    RandomStream r2(5);
    auto tied = constrainedMelody(t, ctx, r2);
    EXPECT(tied.ok() && tied.value().size() == 7, "a tie removes one strike");
    if (tied.ok() && !tied.value().empty()) EXPECT(tied.value()[0].duration == 2 * 480 && tied.value()[1].start == 960, "the first note holds two beats");
    SearchConstraints d;
    RandomStream a(9), b(9);
    auto d1 = constrainedMelody(d, ctx, a);
    SearchConstraints e = d;
    e.repeatOf.clear();
    e.tieRepeats = false;
    auto d2 = constrainedMelody(e, ctx, b);
    EXPECT(d1.ok() && d2.ok() && d1.value() == d2.value(), "no pattern: the MG-036 line for the same seed");
    for (const std::vector<int>& bad : {std::vector<int>{0}, std::vector<int>{-1, 5}, std::vector<int>(9, -1)}) {
        SearchConstraints x;
        x.repeatOf = bad;
        RandomStream rr(1);
        auto res = constrainedMelody(x, ctx, rr);
        EXPECT(!res.ok() && res.error().code == "search.bad_spec", "bad repeat entry refused");
    }
}

void ac03() {
    const auto ctx = cmajor(false);
    RandomStream rng(3);
    auto r = constrainedMelody(infeasible(), ctx, rng);
    EXPECT(!r.ok() && r.error().code == "search.infeasible", "refused");
    if (!r.ok()) EXPECT(r.error().message.find("; minimal conflict: range, end_pitch") != std::string::npos, "refusal names the set");
    SearchConstraints s;
    s.bars = 1;
    s.notesPerBeat = 1;
    s.low = 60;
    s.high = 72;
    s.maxLeap = 2;
    s.endPitchClass = 11;  // B: reachable only from a high start
    s.beamWidth = 1;
    s.chordTonesOnStrongBeats = false;
    EXPECT(status(s, ctx) == "feasible", "a line exists");
    bool lost = false;
    for (std::uint64_t seed = 1; seed <= 40 && !lost; ++seed) {
        RandomStream rr(seed);
        auto m = constrainedMelody(s, ctx, rr);
        if (!m.ok()) {
            EXPECT(m.error().code == "search.infeasible", "beam refusal code");
            lost = m.error().message.find("; a line exists, widen the beam (beamWidth 1)") != std::string::npos;
        }
    }
    EXPECT(lost, "a beam that lost the line says so");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2287_melody_conflict_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2287_melody_conflict_check <ac01|ac02|ac03>\n");
        return 2;
    }
    const std::string ac = argv[1];
    if (ac == "ac01") ac01();
    else if (ac == "ac02") ac02();
    else if (ac == "ac03") ac03();
    else {
        std::fprintf(stderr, "unknown case %s\n", ac.c_str());
        return 2;
    }
    if (g_failures) return 1;
    std::printf("mg2287_melody_conflict_check %s: OK\n", ac.c_str());
    return 0;
}
