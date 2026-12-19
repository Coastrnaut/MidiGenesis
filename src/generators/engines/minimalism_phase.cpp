// MG-243 minimalism and phase strategies (see minimalism_phase.h). Original implementation of generic process
// techniques on seeded, original cells.
#include "midigenesis/generators/minimalism_phase.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <set>

#include "../strategy_support.h"

namespace mg::gen::mph {

int phaseOffset(int bar, int n, int step) { return (bar / std::max(1, step)) % n; }
int phaseCycleBars(int n, int step) { return std::max(1, step) * n; }
int phaseStepBars(const StrategyInput& in) {
    const double v = in.param("step_bars");  // MG-1498; absent (direct calls) = the default
    return v >= 1.0 ? static_cast<int>(v) : kDefaultPhaseStepBars;
}

std::vector<int> nextPermutation(std::vector<int> v) {
    // Lexicographic successor: rightmost ascent i, swap with the rightmost element greater than v[i], reverse the
    // suffix; the last permutation wraps to the sorted first one.
    int n = static_cast<int>(v.size()), i = n - 2;
    while (i >= 0 && v[static_cast<std::size_t>(i)] >= v[static_cast<std::size_t>(i + 1)]) --i;
    if (i < 0) { std::reverse(v.begin(), v.end()); return v; }
    int j = n - 1;
    while (v[static_cast<std::size_t>(j)] <= v[static_cast<std::size_t>(i)]) --j;
    std::swap(v[static_cast<std::size_t>(i)], v[static_cast<std::size_t>(j)]);
    std::reverse(v.begin() + i + 1, v.end());
    return v;
}

long long permutationCycleLength(const std::vector<int>& multiset) {
    // Multinomial n! / prod(count!) computed incrementally (exact for the bounded sizes used here).
    std::map<int, int> c;
    for (int x : multiset) c[x]++;
    long long r = 1;
    int k = 0;
    for (const auto& [x, m] : c)
        for (int i = 1; i <= m; ++i) { ++k; r = r * k / i; }
    return r;
}

std::vector<int> durationParts(int n, RandomStream& rng) {
    std::vector<int> parts = {1, 2};
    int rest = n - 3;
    while (rest > 0) {
        int p = 1 + static_cast<int>(rng.below(static_cast<std::uint64_t>(std::min(3, rest))));
        parts.push_back(p);
        rest -= p;
    }
    std::sort(parts.begin(), parts.end());
    return parts;
}

// ---------------- strategies ----------------
namespace {
using namespace mg::gen::detail;
using Notes = std::vector<Note>;
using RV = Result<Notes>;
using Row = std::vector<int>;

struct Grid {
    const StrategyInput& in;
    Tick h = 0, t0 = 0, t1 = 0;
    int N = 0, steps = 0;
    Row sp;
    Tick at(int k) const { return t0 + k * h; }
    Tick bar(int b) const { return in.ctx.barTick(in.startBar + b); }
};
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
Note mk(Tick t, Tick d, int p, int v) { return {0, t, d, p, std::clamp(v, 1, 127)}; }
int P(const Grid& g) { return static_cast<int>(g.sp.size()); }
int pitch(const Grid& g, int r) { return g.sp[static_cast<std::size_t>(r)]; }
// Seeded cell of n scale ranks in [lo, hi].
Row cellIn(RandomStream& rng, int n, int lo, int hi) {
    Row c;
    for (int i = 0; i < n; ++i) c.push_back(lo + pick(rng, static_cast<std::size_t>(hi - lo + 1)));
    return c;
}

// Stages k = 1..L each played kAdditiveRepeats times (cell prefix of length k), then the full cell repeats.
RV additive(const Grid& g, RandomStream& rng) {
    int L = 4 + pick(rng, 3), mid = (P(g) - 1) / 2;
    Row cell = cellIn(rng, L, std::max(0, mid - 3), std::min(P(g) - 1, mid + 3));
    Row seq;
    std::vector<bool> accent;
    for (int k = 1; k <= L && static_cast<int>(seq.size()) < g.steps; ++k)
        for (int rep = 0; rep < kAdditiveRepeats; ++rep)
            for (int i = 0; i < k; ++i) { seq.push_back(cell[static_cast<std::size_t>(i)]); accent.push_back(i == 0); }
    while (static_cast<int>(seq.size()) < g.steps)
        for (int i = 0; i < L; ++i) { seq.push_back(cell[static_cast<std::size_t>(i)]); accent.push_back(i == 0); }
    Notes out;
    for (int k = 0; k < g.steps; ++k) out.push_back(mk(g.at(k), g.h, pitch(g, seq[static_cast<std::size_t>(k)]), accent[static_cast<std::size_t>(k)] ? 92 : 76));
    return out;
}

// A fixed cell of N slots; bar b sounds N - (b mod N) of them, removing one slot per bar in a seeded order.
RV subtractive(const Grid& g, RandomStream& rng) {
    int mid = (P(g) - 1) / 2;
    Row cell = cellIn(rng, g.N, std::max(0, mid - 3), std::min(P(g) - 1, mid + 3));
    Row order(static_cast<std::size_t>(g.N));
    for (int i = 0; i < g.N; ++i) order[static_cast<std::size_t>(i)] = i;
    rng.shuffle(order);
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        std::set<int> removed(order.begin(), order.begin() + b % g.N);
        for (int j = 0; j < g.N; ++j)
            if (!removed.count(j)) out.push_back(mk(g.bar(b) + j * g.h, g.h, pitch(g, cell[static_cast<std::size_t>(j)]), 80));
    }
    return out;
}

// Voice A plays the cell on even ranks; voice B plays it one rank higher at offset d = floor(b / L) mod N (L = step_bars,
// MG-1498), locked in every bar of a step group except its last, over which it gains one slot (N + 1 evenly spaced
// notes in the bar). L = 2 (the default) is the original rule: locked even bars, drift odd bars.
RV phaseShift(const Grid& g, RandomStream& rng) {
    const int L = phaseStepBars(g.in);
    Row cell;
    for (int i = 0; i < g.N; ++i) cell.push_back(2 * pick(rng, static_cast<std::size_t>(P(g) / 2)));
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        Tick bar = g.bar(b), len = g.bar(b + 1) - bar;
        for (int j = 0; j < g.N; ++j) out.push_back(mk(bar + j * g.h, g.h, pitch(g, cell[static_cast<std::size_t>(j)]), 88));
        int d = phaseOffset(b, g.N, L);
        if (b % L != L - 1) {
            for (int j = 0; j < g.N; ++j)
                out.push_back(mk(bar + j * g.h, g.h, pitch(g, cell[static_cast<std::size_t>((j + d) % g.N)] + 1), 70));
        } else {
            for (int j = 0; j <= g.N; ++j) {
                Tick on = bar + (j * len) / (g.N + 1), next = j < g.N ? bar + ((j + 1) * len) / (g.N + 1) : bar + len;
                out.push_back(mk(on, next - on, pitch(g, cell[static_cast<std::size_t>((j + d) % g.N)] + 1), 70));
            }
        }
    }
    return out;
}

// Same pitches every bar; durations take the next lexicographic permutation each bar (bar 0 sorted).
RV rhythmicPermutation(const Grid& g, RandomStream& rng) {
    Row d = durationParts(g.N, rng);
    int mid = (P(g) - 1) / 2;
    Row cell = cellIn(rng, static_cast<int>(d.size()), std::max(0, mid - 3), std::min(P(g) - 1, mid + 3));
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        if (b > 0) d = nextPermutation(d);
        Tick t = g.bar(b);
        for (std::size_t i = 0; i < d.size(); ++i) {
            out.push_back(mk(t, d[i] * g.h, pitch(g, cell[i]), i == 0 ? 90 : 74));
            t += d[i] * g.h;
        }
    }
    return out;
}

// A fixed line; bar b stacks min(1 + b, J + 1) copies of it two scale ranks apart.
RV registerAccumulation(const Grid& g, RandomStream& rng) {
    int J = accumulationLayers(P(g)), w = P(g) - 1 - 2 * J;
    Row cell = cellIn(rng, g.N, 0, w);
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        int nb = std::min(1 + b, J + 1);
        for (int j = 0; j < g.N; ++j)
            for (int i = 0; i < nb; ++i)
                out.push_back(mk(g.bar(b) + j * g.h, g.h, pitch(g, cell[static_cast<std::size_t>(j)] + 2 * i), i == 0 ? 84 : 66));
    }
    return out;
}

using Fn = RV (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"mp_additive_process", additive},         {"mp_subtractive_process", subtractive},
        {"mp_phase_shift", phaseShift},            {"mp_rhythmic_permutation", rhythmicPermutation},
        {"mp_register_accumulation", registerAccumulation},
    };
    return m;
}
}  // namespace

int accumulationLayers(int scalePositions) { return std::min(3, (scalePositions - 1) / 2 - 1); }

RV minimalismPhaseStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("minimalism.unknown_strategy", "no minimalism or phase strategy '" + id + "'");
    if (in.bars < kMinBars) return RV::fail("minimalism.infeasible", "minimalism and phase strategies need at least two bars");
    if (in.high - in.low < kMinSpan) return RV::fail("minimalism.infeasible", "minimalism and phase strategies need a register of at least 12 semitones");
    Grid g{in};
    g.h = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2;
    g.t0 = spanStart(in);
    g.t1 = spanEnd(in);
    if ((g.t1 - g.t0) / g.h > kMaxSteps) return RV::fail("minimalism.budget", "minimalism and phase strategies render at most 8192 half-beat steps");
    g.N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - g.t0) / g.h);
    if (g.N < kMinSlots) return RV::fail("minimalism.infeasible", "minimalism and phase strategies need at least three half beats per bar");
    g.steps = static_cast<int>((g.t1 - g.t0) / g.h);
    g.sp = scalePitches(in);
    auto r = it->second(g, rng);
    if (!r) return r;
    Notes out = std::move(r.value());
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerMinimalismPhaseStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; const char* desc; const char* src; };
    const Def defs[] = {
        {"mp_additive_process", "Additive process (staged)",
         "A seeded cell of four to six notes grows one note per stage, each stage played twice, then repeats in full.",
         "additive process (generic process technique)"},
        {"mp_subtractive_process", "Subtractive process",
         "A one-bar cell loses one note per bar (replaced by a rest) in a seeded order, restarting full every N bars.",
         "subtractive process (generic process technique)"},
        {"mp_phase_shift", "Gradual phase shift",
         "Two copies of a one-bar cell; the upper copy alternates locked bars and drift bars in which it gains one slot, cycling through every offset.",
         "gradual phase shifting (generic process technique; beat-class view after Cohn 1992)"},
        {"mp_rhythmic_permutation", "Rhythmic permutation",
         "The same pitches every bar while the bar's durations step through their lexicographic permutations.",
         "permutation of durations (generic process technique)"},
        {"mp_register_accumulation", "Register accumulation",
         "A fixed one-bar line gains one parallel copy two scale steps higher per bar, up to four layers.",
         "accumulation of layers (generic process technique)"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        std::vector<ParamSpec> params;
        if (id == "mp_phase_shift")  // MG-1498: phase step length in bars
            params.push_back({"step_bars", 1, kMaxPhaseStepBars, kDefaultPhaseStepBars, "bars per phase step of the upper voice (the last bar of each step drifts)", true});
        addStrategy(r, makeInfo(d.id, d.name, "minimalism", {TrackRole::Lead}, d.desc, std::string(d.src) + "; original implementation", std::move(params)),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return minimalismPhaseStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::mph
