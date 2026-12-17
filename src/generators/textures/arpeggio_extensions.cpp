// MG-236 arpeggio extensions (see arpeggio_extensions.h). Original implementation.
#include "midigenesis/generators/arpeggio_extensions.h"

#include <algorithm>
#include <map>
#include <numeric>

#include "../strategy_support.h"

namespace mg::gen::arpx {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;

struct Grid {
    const StrategyInput& in;
    Tick s = 0, t0 = 0, t1 = 0;
    int N = 0, steps = 0;  // steps per bar, total steps
    Tick at(int k) const { return t0 + k * s; }
    int barOf(int k) const { return k / N; }
};

Result<Grid> makeGrid(const StrategyInput& in) {
    using R = Result<Grid>;
    if (in.bars < kMinBars) return R::fail("arpeggio_ext.infeasible", "arpeggio extensions need at least two bars");
    if (in.high - in.low < kMinSpan) return R::fail("arpeggio_ext.infeasible", "arpeggio extensions need a register of at least 24 semitones");
    Grid g{in};
    auto m = in.ctx.timeMap.meterAtBar(in.startBar);
    Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    bool compound = m.denominator == 8 && (m.numerator == 6 || m.numerator == 9 || m.numerator == 12);
    g.s = compound ? beat / 2 : beat / 4;
    g.t0 = spanStart(in);
    g.t1 = spanEnd(in);
    g.N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - g.t0) / g.s);
    g.steps = g.N * in.bars;
    return g;
}

int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
int rootPc(const StrategyInput& in, Tick t) {
    const ChordEvent* c = in.ctx.chordAt(t);
    return pc(c ? c->root : in.ctx.key.tonic);
}
std::vector<int> tonesIn(const StrategyInput& in, Tick t, int lo, int hi) {
    auto pcs = chordPcs(in, t);
    std::vector<int> v;
    for (int p = lo; p <= hi; ++p) if (hasPc(pcs, p)) v.push_back(p);
    return v;
}
// Ladder: chord tones in [low, low + 23] (two octaves); zones: low [low, low + 11], high [low + 12, low + 23].
std::vector<int> ladder(const Grid& g, Tick t) { return tonesIn(g.in, t, g.in.low, g.in.low + 23); }
std::vector<int> lowZone(const Grid& g, Tick t) { return tonesIn(g.in, t, g.in.low, g.in.low + 11); }
std::vector<int> highZone(const Grid& g, Tick t) { return tonesIn(g.in, t, g.in.low + 12, g.in.low + 23); }
Note mk(Tick t, Tick d, int p, int v) { return {0, t, d, p, std::clamp(v, 1, 127)}; }
int vel(const Grid& g, int k) { return k % g.N == 0 ? 96 : (k % 4 == 0 ? 84 : 74); }

// ---------------- pendulum with alternately skipped endpoints ----------------
V pendulumSkip(const Grid& g, RandomStream& rng) {
    int n0 = static_cast<int>(ladder(g, g.t0).size());
    int i = 1 + pick(rng, static_cast<std::size_t>(std::max(1, n0 - 3)));
    int dir = rng.chance(0.5) ? 1 : -1;
    bool topSkip = rng.chance(0.5), botSkip = rng.chance(0.5);
    V out;
    for (int k = 0; k < g.steps; ++k) {
        auto L = ladder(g, g.at(k));
        int n = static_cast<int>(L.size());
        i = std::clamp(i, 0, n - 1);
        out.push_back(mk(g.at(k), 3 * g.s / 4, L[static_cast<std::size_t>(i)], vel(g, k)));
        int top = topSkip ? n - 2 : n - 1, bottom = botSkip ? 1 : 0;
        if (dir > 0 && i >= top) { dir = -1; topSkip = !topSkip; }
        else if (dir < 0 && i <= bottom) { dir = 1; botSkip = !botSkip; }
        i += dir;
    }
    return out;
}

// ---------------- alternating inversion ----------------
V alternatingInversion(const Grid& g, RandomStream& rng) {
    int oddInv = 1 + pick(rng, 2);  // 1 or 2 (first or second inversion) for odd cycles
    int octave = pick(rng, 2) * 12;  // cycles start in the lower or upper octave of the ladder (top <= low + 23 + 9)
    if (g.in.high - g.in.low < 33) octave = 0;
    V out;
    for (int b = 0; b < g.in.bars; ++b) {
        Tick bs = g.at(b * g.N);
        int r = rootPc(g.in, bs);
        auto pcs = chordPcs(g.in, bs);
        std::vector<int> fromRoot = pcs;  // chord pcs ordered upward from the root
        std::sort(fromRoot.begin(), fromRoot.end(), [&](int a, int c) { return pc(a - r) < pc(c - r); });
        int m = static_cast<int>(fromRoot.size());
        std::vector<int> cycle;
        for (int k = 0, j = 0; k < g.N; ++k) {
            if (k % m == 0) {
                int inv = (j++ % 2 == 0) ? 0 : oddInv % m;
                int bass = g.in.low + octave + pc(fromRoot[static_cast<std::size_t>(inv)] - g.in.low - octave);
                cycle = {bass};
                for (int x = 1; x < m; ++x) {
                    int target = fromRoot[static_cast<std::size_t>((inv + x) % m)];
                    cycle.push_back(cycle.back() + 1 + pc(target - cycle.back() - 1));
                }
            }
            out.push_back(mk(g.at(b * g.N + k), g.s, cycle[static_cast<std::size_t>(k % m)], vel(g, b * g.N + k)));
        }
    }
    return out;
}

// ---------------- rhythmic masking ----------------
V rhythmicMask(const Grid& g, RandomStream& rng) {
    std::vector<int> pos = {1, 2, 3, 4, 5, 6, 7};
    rng.shuffle(pos);
    int ones = 4 + pick(rng, 3);  // 4..6 sounding steps per 8
    std::vector<bool> mask(8, false);
    mask[0] = true;
    for (int j = 0; j < ones - 1; ++j) mask[static_cast<std::size_t>(pos[static_cast<std::size_t>(j)])] = true;
    std::vector<int> on;
    for (int k = 0; k < g.steps; ++k) if (mask[static_cast<std::size_t>(k % 8)]) on.push_back(k);
    int i = pick(rng, ladder(g, g.t0).size());
    V out;
    for (std::size_t j = 0; j < on.size(); ++j) {
        Tick t = g.at(on[j]), end = j + 1 < on.size() ? g.at(on[j + 1]) : g.t1;
        auto L = ladder(g, t);
        int n = static_cast<int>(L.size());
        i %= n;
        out.push_back(mk(t, end - t, L[static_cast<std::size_t>(i)], vel(g, on[j])));
        i = (i + 1) % n;
    }
    return out;
}

// ---------------- register exchange ----------------
V registerExchange(const Grid& g, RandomStream& rng) {
    V out;
    for (int k = 0; k + 3 < g.steps; k += 4) {
        Tick t = g.at(k);
        auto pcs = chordPcs(g.in, t);
        std::size_t a = static_cast<std::size_t>(pick(rng, pcs.size()));
        // MG-3612: a one-pitch-class chord exchanges the pitch with its own octave (pick(rng, 0) threw).
        std::size_t b = pcs.size() < 2 ? a : (a + 1 + static_cast<std::size_t>(pick(rng, pcs.size() - 1))) % pcs.size();
        int pa = pcs[a], pb = pcs[b];
        auto lowOf = [&](int p) { return g.in.low + pc(p - g.in.low); };
        const int seq[4] = {lowOf(pa), lowOf(pb) + 12, lowOf(pb), lowOf(pa) + 12};
        for (int j = 0; j < 4; ++j) out.push_back(mk(g.at(k + j), g.s, seq[j], vel(g, k + j)));
    }
    return out;
}

// ---------------- interleaved chord sets ----------------
V interleavedSets(const Grid& g, RandomStream& rng) {
    int ia = pick(rng, 3), ib = pick(rng, 3);
    V out;
    for (int k = 0; k < g.steps; ++k) {
        Tick t = g.at(k);
        int b = g.barOf(k);
        if (k % 2 == 0) {
            auto A = lowZone(g, t);
            out.push_back(mk(t, g.s, A[static_cast<std::size_t>(ia++) % A.size()], vel(g, k)));
        } else {
            Tick nextBar = g.at(((b + 1) % g.in.bars) * g.N);
            auto B = highZone(g, nextBar);
            out.push_back(mk(t, g.s, B[static_cast<std::size_t>(ib++) % B.size()], vel(g, k)));
        }
    }
    return out;
}

// ---------------- phase-shifted arpeggiation ----------------
V phaseShift(const Grid& g, RandomStream& rng) {
    int m = static_cast<int>(lowZone(g, g.t0).size());
    std::vector<int> P(static_cast<std::size_t>(m));
    std::iota(P.begin(), P.end(), 0);
    rng.shuffle(P);
    V out;
    for (int k = 0; k < g.steps; ++k) {
        Tick t = g.at(k);
        auto lo = lowZone(g, t), hi = highZone(g, t);
        int b = g.barOf(k);
        int rl = P[static_cast<std::size_t>(k % m)], rh = P[static_cast<std::size_t>((k + b) % m)];
        out.push_back(mk(t, g.s / 2, lo[static_cast<std::size_t>(rl) % lo.size()], vel(g, k)));
        out.push_back(mk(t, g.s / 2, hi[static_cast<std::size_t>(rh) % hi.size()], vel(g, k) - 8));
    }
    return out;
}

using Fn = V (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"ax_pendulum_skip", pendulumSkip},       {"ax_alternating_inversion", alternatingInversion},
        {"ax_rhythmic_mask", rhythmicMask},       {"ax_register_exchange", registerExchange},
        {"ax_interleaved_sets", interleavedSets}, {"ax_phase_shift", phaseShift},
    };
    return m;
}
}  // namespace

RV arpeggioExtension(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("arpeggio_ext.unknown_strategy", "no arpeggio extension '" + id + "'");
    auto g = makeGrid(in);
    if (!g) return g.error();
    V out = it->second(g.value(), rng);
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerArpeggioExtensionStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; const char* desc; };
    const Def defs[] = {
        {"ax_pendulum_skip", "Arpeggio: pendulum with skipped endpoints",
         "Stepwise pendulum over a two-octave chord ladder whose turns alternately reach and skip each endpoint."},
        {"ax_alternating_inversion", "Arpeggio: alternating inversion",
         "Close-position chord cycles from each bar start, alternating root position with one fixed inversion."},
        {"ax_rhythmic_mask", "Arpeggio: rhythmic masking",
         "An ascending ladder arpeggio heard only on the steps of a repeating eight-step mask, notes held across rests."},
        {"ax_register_exchange", "Arpeggio: register exchange",
         "Low/high alternation in which two chord pitch classes swap registers every two steps."},
        {"ax_interleaved_sets", "Arpeggio: interleaved chord sets",
         "Current-chord tones (low zone) interleaved step by step with the next chord's tones (high zone)."},
        {"ax_phase_shift", "Arpeggio: phase-shifted arpeggiation",
         "One chord-tone pattern in two registers, the upper copy shifted one more position in every bar."},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "arpeggio", {TrackRole::Arpeggio}, d.desc,
                                "Arpeggiation practice (general concepts); beat-class rotation (Cohn 1992, S058); original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return arpeggioExtension(id, in, rng); });
    }
}

}  // namespace mg::gen::arpx
