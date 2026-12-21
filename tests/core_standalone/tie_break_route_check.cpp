// MG-2121 backlog.cap_0504.ac01_documented_tie_break_route: equal-cost routes are settled by the documented tie-break
// (the lowest line compared cell by cell; contract specs/2121-mg-2121-generation-engines-system-create/contracts/
// tie-break.md), never by the order of a cell's candidates or a random draw; moving an anchor note changes the phrase.
// Steps:
//   1. C4 | {Bb3, D4} | C4: both orders give Bb3 (two routes of cost 4).
//   2. a five-cell problem with several equal-cost lines, candidates ascending, descending and shuffled: the solver
//      returns the brute-force lowest minimum-cost line every time, and the same line for two seeds.
//   3. anchored melody, exact route (noise 0): two seeds give the same notes, the line an independent search names; the default equals an explicit 0.5.
//   4. moving the middle anchor's pitch (A4 up to D5, down to A3), then its time, changes at least one free note; every
//      anchor is kept. Documented limit: A4 to F4 keeps the joining notes (the smoothest line is the same up to the anchor).
// Usage: tie_break_route_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/melody_search.h"
#include "midigenesis/theory/theory.h"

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

search::MelodyProblem problem(const std::vector<std::vector<int>>& allowed, int maxLeap, bool repeats) {
    search::MelodyProblem p;
    p.maxLeap = maxLeap;
    p.allowRepeats = repeats;
    Tick t = 0;
    for (const auto& a : allowed) {
        search::SearchSlot s;
        s.start = t;
        s.duration = 240;
        s.allowed = a;
        p.cells.push_back(s);
        t += 240;
    }
    return p;
}

// Every satisfying line; the minimum cost; the lowest minimum-cost line compared cell by cell.
std::vector<int> bruteForceRule(const search::MelodyProblem& p, int& minCost, int& ties) {
    std::vector<std::vector<int>> sorted;
    for (const auto& c : p.cells) {
        auto a = c.allowed;
        std::sort(a.begin(), a.end());
        sorted.push_back(a);
    }
    std::vector<int> best;
    minCost = -1;
    ties = 0;
    std::vector<std::size_t> idx(sorted.size(), 0);
    for (;;) {
        std::vector<int> line;
        for (std::size_t i = 0; i < sorted.size(); ++i) line.push_back(sorted[i][idx[i]]);
        if (search::satisfies(p, line)) {
            int cost = 0;
            for (std::size_t i = 1; i < line.size(); ++i) cost += std::abs(line[i] - line[i - 1]);
            if (minCost < 0 || cost < minCost) { minCost = cost; best = line; ties = 1; }
            else if (cost == minCost) { ++ties; if (line < best) best = line; }
        }
        std::size_t k = 0;
        while (k < idx.size() && ++idx[k] == sorted[k].size()) idx[k++] = 0;
        if (k == idx.size()) break;
    }
    return best;
}

bool sameNotes(const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].start != b[i].start || a[i].duration != b[i].duration || a[i].pitch != b[i].pitch || a[i].velocity != b[i].velocity)
            return false;
    return true;
}

bool keepsAnchors(const std::vector<Note>& v, const std::vector<search::MelodyAnchor>& anchors) {
    for (const auto& a : anchors) {
        bool found = false;
        for (const auto& n : v) found = found || (n.start == a.start && n.duration == a.duration && n.pitch == a.pitch && n.velocity == a.velocity);
        if (!found) return false;
    }
    return true;
}

// Free notes (not anchors) of v that differ from base (by start and pitch).
bool freeNotesDiffer(const std::vector<Note>& v, const std::vector<Note>& base, const std::vector<search::MelodyAnchor>& anchors) {
    auto isAnchor = [&](const Note& n) {
        return std::any_of(anchors.begin(), anchors.end(), [&](const search::MelodyAnchor& a) { return a.start == n.start && a.pitch == n.pitch; });
    };
    for (const auto& n : v) {
        if (isAnchor(n)) continue;
        bool same = std::any_of(base.begin(), base.end(), [&](const Note& b) { return b.start == n.start && b.duration == n.duration && b.pitch == n.pitch; });
        if (!same) return true;
    }
    return false;
}

void stepPlantedTie() {
    for (bool ascending : {true, false}) {
        auto p = problem({{60}, ascending ? std::vector<int>{58, 62} : std::vector<int>{62, 58}, {60}}, 12, false);
        RandomStream rng(1);
        auto r = search::solveMinCost(p, rng, 0.0);
        check(r.ok() && r.value() == std::vector<int>({60, 58, 60}), std::string("C4 | {Bb3, D4} | C4 picks Bb3, ") + (ascending ? "ascending" : "descending"));
    }
}

void stepLongerTie() {
    const std::vector<std::vector<int>> base = {{60, 62, 64}, {57, 59, 61, 63, 65}, {60, 62, 64}, {58, 60, 62, 66}, {62}};
    for (int order = 0; order < 3; ++order) {
        auto cells = base;
        for (std::size_t i = 0; i < cells.size(); ++i) {
            if (order == 1) std::reverse(cells[i].begin(), cells[i].end());
            if (order == 2) std::rotate(cells[i].begin(), cells[i].begin() + static_cast<std::ptrdiff_t>((i + 1) % cells[i].size()), cells[i].end());
        }
        auto p = problem(cells, 7, false);
        int minCost = 0, ties = 0;
        const auto expected = bruteForceRule(p, minCost, ties);
        check(ties >= 2, "the planted problem has several equal-cost lines (" + std::to_string(ties) + ")");
        for (std::uint64_t seed : {3ULL, 99ULL}) {
            RandomStream rng(seed);
            auto r = search::solveMinCost(p, rng, 0.0);
            check(r.ok() && r.value() == expected, "order " + std::to_string(order) + " seed " + std::to_string(seed) + ": the documented lowest equal-cost line");
        }
    }
}

// The rule's line for one-beat anchors in 4/4, worked out here without the solver: every cell and pitch keeps its cheapest
// rest of the line as a whole, and equal costs are settled by comparing those whole lines.
std::vector<int> ruleRoute(const StrategyInput& in, const std::vector<search::MelodyAnchor>& anchors, int maxLeap) {
    const Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar), t0 = in.ctx.barTick(in.startBar);
    const auto scale = in.ctx.scale();
    std::vector<std::vector<int>> cells;
    for (int i = 0; i < in.bars * 4; ++i) {
        const Tick t = t0 + i * beat;
        std::vector<int> allowed;
        for (const auto& a : anchors) if (a.start == t) allowed = {a.pitch};
        const bool anchored = !allowed.empty();
        const ChordEvent* chord = in.ctx.chordAt(t);
        for (int p = in.low; !anchored && p <= in.high; ++p) {
            const bool tone = chord && std::find(chord->pitchClasses.begin(), chord->pitchClasses.end(), p % 12) != chord->pitchClasses.end();
            if (theory::inScale(p, in.ctx.key.tonic, scale) && (i % 2 != 0 || tone)) allowed.push_back(p);
        }
        cells.push_back(allowed);
    }
    using Rest = std::pair<int, std::vector<int>>;  // cost, then the line: std::min settles both
    std::vector<Rest> later;
    for (std::size_t i = cells.size(); i-- > 0;) {
        std::vector<Rest> here;
        for (int p : cells[i]) {
            Rest best{i + 1 == cells.size() ? 0 : 1 << 20, {}};
            for (const auto& r : later)
                if (std::abs(r.second.front() - p) <= maxLeap) best = best.second.empty() ? Rest{r.first + std::abs(r.second.front() - p), r.second}
                                                                                         : std::min(best, Rest{r.first + std::abs(r.second.front() - p), r.second});
            if (i + 1 < cells.size() && best.second.empty()) continue;  // no joining line from this pitch
            best.second.insert(best.second.begin(), p);
            here.push_back(best);
        }
        later = here;
    }
    return later.empty() ? std::vector<int>{} : std::min_element(later.begin(), later.end())->second;
}

std::vector<int> pitches(const std::vector<Note>& v) {
    std::vector<int> p;
    for (const auto& n : v) p.push_back(n.pitch);
    return p;
}

void stepAnchored() {
    StrategyInput in;
    in.ctx = catalogFixtureContext();
    in.role = TrackRole::Lead;
    in.startBar = 0;
    in.bars = 4;
    in.low = 55;
    in.high = 84;
    const Tick beat = in.ctx.timeMap.ticksPerBeat(0), t0 = in.ctx.barTick(0);
    const std::vector<search::MelodyAnchor> anchors = {{t0, beat, 62, 100}, {t0 + 6 * beat, beat, 69, 110}, {t0 + 15 * beat, beat, 62, 90}};

    RandomStream a(7), b(12345);
    auto x = search::anchoredMelody(in, anchors, 7, a, 0.0);
    auto y = search::anchoredMelody(in, anchors, 7, b, 0.0);
    check(x.ok() && y.ok() && sameNotes(x.value(), y.value()), "exact route: two seeds give the same melody");
    if (!x.ok()) return;
    check(keepsAnchors(x.value(), anchors), "exact route keeps every anchor");
    check(pitches(x.value()) == ruleRoute(in, anchors, 7), "exact route is the line the documented rule names");

    RandomStream d1(42), d2(42);
    auto def = search::anchoredMelody(in, anchors, 7, d1);
    auto half = search::anchoredMelody(in, anchors, 7, d2, 0.5);
    check(def.ok() && half.ok() && sameNotes(def.value(), half.value()), "default noise equals an explicit 0.5 (MG-1537 output unchanged)");

    for (const auto& [pitch, changes] : {std::pair{74, true}, std::pair{57, true}, std::pair{65, false}}) {
        auto pitchMoved = anchors;
        pitchMoved[1].pitch = pitch;
        RandomStream c(7);
        auto m = search::anchoredMelody(in, pitchMoved, 7, c, 0.0);
        const std::string tag = "pitch move to " + std::to_string(pitch);
        check(m.ok() && keepsAnchors(m.value(), pitchMoved), tag + ": every anchor kept");
        check(m.ok() && pitches(m.value()) == ruleRoute(in, pitchMoved, 7), tag + ": the line the documented rule names");
        check(m.ok() && freeNotesDiffer(m.value(), x.value(), pitchMoved) == changes,
              tag + (changes ? ": the joining phrase changes" : ": the joining notes stay (documented limit)"));
    }

    auto timeMoved = anchors;
    timeMoved[1].start = t0 + 9 * beat;
    RandomStream e(7);
    auto n = search::anchoredMelody(in, timeMoved, 7, e, 0.0);
    check(n.ok() && keepsAnchors(n.value(), timeMoved), "time move: every anchor kept");
    check(n.ok() && freeNotesDiffer(n.value(), x.value(), timeMoved), "time move: the joining phrase changes");
}

}  // namespace

MG_TEST_MAIN(tie_break_route_check) {
    stepPlantedTie();
    stepLongerTie();
    stepAnchored();
    if (failures) {
        std::printf("tie_break_route_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("tie_break_route_check: OK\n");
    return 0;
}
