// MG-239 reaction-diffusion and automata strategies (see reaction_automata.h). Original implementation from the
// published rule definitions.
#include "midigenesis/generators/reaction_automata.h"

#include <algorithm>
#include <cstdint>
#include <map>

#include "../strategy_support.h"

namespace mg::gen::ra {

namespace {
using Row = std::vector<int>;
std::int64_t floorDiv(std::int64_t a, std::int64_t b) {  // b > 0
    std::int64_t q = a / b;
    return (a % b != 0 && a < 0) ? q - 1 : q;
}
int ring(const Row& x, int i) {
    int L = static_cast<int>(x.size());
    return x[static_cast<std::size_t>(((i % L) + L) % L)];
}
}  // namespace

GsState grayScottUpdate(const GsState& s) {
    const std::int64_t S = kGsScale;
    int L = static_cast<int>(s.u.size());
    GsState n{Row(s.u.size()), Row(s.v.size())};
    for (int i = 0; i < L; ++i) {
        std::int64_t u = ring(s.u, i), v = ring(s.v, i);
        std::int64_t lu = ring(s.u, i - 1) + ring(s.u, i + 1) - 2 * u, lv = ring(s.v, i - 1) + ring(s.v, i + 1) - 2 * v;
        std::int64_t r = u * v * v / (S * S);
        std::int64_t a = u + floorDiv(lu, 5) - r + floorDiv(3 * (S - u), 100);
        std::int64_t b = v + floorDiv(lv, 10) + r - floorDiv(9 * v, 100);
        n.u[static_cast<std::size_t>(i)] = static_cast<int>(std::clamp<std::int64_t>(a, 0, S));
        n.v[static_cast<std::size_t>(i)] = static_cast<int>(std::clamp<std::int64_t>(b, 0, S));
    }
    return n;
}

std::vector<Row> grayScottBars(int cells, int c0, int bars) {
    GsState s{Row(static_cast<std::size_t>(cells), kGsScale), Row(static_cast<std::size_t>(cells), 0)};
    auto seed = [&](int c) {
        for (int d = 0; d < 2; ++d) {
            auto i = static_cast<std::size_t>((c + d) % cells);
            s.u[i] = kGsScale / 2;
            s.v[i] = kGsScale / 4;
        }
    };
    seed(c0);
    std::vector<Row> rows;
    for (int b = 0; b < bars; ++b) {
        for (int k = 0; k < kGsUpdatesPerBar; ++k) s = grayScottUpdate(s);
        rows.push_back(s.v);
        if (*std::max_element(s.v.begin(), s.v.end()) < kGsReseedBelow) seed(c0 + 3 * (b + 1));
    }
    return rows;
}

Row excitableUpdate(const Row& s) {
    int L = static_cast<int>(s.size());
    Row n(s.size());
    for (int i = 0; i < L; ++i) {
        int x = s[static_cast<std::size_t>(i)];
        if (x == 0) n[static_cast<std::size_t>(i)] = (ring(s, i - 1) == 1 || ring(s, i + 1) == 1) ? 1 : 0;
        else n[static_cast<std::size_t>(i)] = x == 4 ? 0 : x + 1;
    }
    return n;
}

std::vector<Row> excitableRun(int cells, int pacemaker, int period, int steps) {
    Row s(static_cast<std::size_t>(cells), 0);
    std::vector<Row> out;
    for (int k = 0; k < steps; ++k) {
        if (k % period == 0 && s[static_cast<std::size_t>(pacemaker)] == 0) s[static_cast<std::size_t>(pacemaker)] = 1;
        out.push_back(s);
        s = excitableUpdate(s);
    }
    return out;
}

Row ecaUpdate(const Row& x, int rule) {
    int L = static_cast<int>(x.size());
    Row n(x.size());
    for (int i = 0; i < L; ++i) n[static_cast<std::size_t>(i)] = (rule >> (4 * ring(x, i - 1) + 2 * ring(x, i) + ring(x, i + 1))) & 1;
    return n;
}

Row reversibleNext(const Row& prev, const Row& cur, int rule) {
    Row n = ecaUpdate(cur, rule);
    for (std::size_t i = 0; i < n.size(); ++i) n[i] ^= prev[i];
    return n;
}

Row cyclicUpdate(const Row& s, int n) {
    int L = static_cast<int>(s.size());
    Row r(s.size());
    for (int i = 0; i < L; ++i) {
        int x = s[static_cast<std::size_t>(i)], nx = (x + 1) % n;
        r[static_cast<std::size_t>(i)] = (ring(s, i - 1) == nx || ring(s, i + 1) == nx) ? nx : x;
    }
    return r;
}

std::vector<Row> coupledRun(Row ph, int period, int coupling, int steps) {
    std::vector<Row> out;
    for (int k = 0; k < steps; ++k) {
        for (int& p : ph) ++p;
        std::vector<bool> fired(ph.size(), false);
        Row f;
        for (std::size_t round = 0; round < ph.size(); ++round) {  // each oscillator fires at most once per step
            Row now;
            for (std::size_t j = 0; j < ph.size(); ++j) if (!fired[j] && ph[j] >= period) now.push_back(static_cast<int>(j));
            if (now.empty()) break;
            for (int j : now) { fired[static_cast<std::size_t>(j)] = true; ph[static_cast<std::size_t>(j)] = 0; f.push_back(j); }
            for (std::size_t j = 0; j < ph.size(); ++j) if (!fired[j]) ph[j] += coupling * static_cast<int>(now.size());
        }
        std::sort(f.begin(), f.end());
        out.push_back(f);
    }
    return out;
}

std::vector<Note> exactRetrograde(const std::vector<Note>& notes, Tick spanStart, Tick spanEnd) {
    const Tick span = spanEnd - spanStart;
    std::vector<Note> out;
    for (const Note& n : notes) {
        const Tick s = n.start - spanStart;
        if (2 * s + n.duration > span) continue;  // second half: replaced by the mirrors below
        out.push_back(n);
        if (2 * s + n.duration < span) {
            Note m = n;
            m.start = spanStart + span - s - n.duration;
            out.push_back(m);
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

// ---------------- strategies ----------------
namespace {
using namespace mg::gen::detail;
using Notes = std::vector<Note>;
using RV = Result<Notes>;

struct Grid {
    const StrategyInput& in;
    Tick h = 0, t0 = 0;
    int N = 0, steps = 0;
    Tick at(int k) const { return t0 + k * h; }
};

Row scaleIn(const StrategyInput& in, int lo, int hi) {
    Row v;
    for (int p : scalePitches(in)) if (p >= lo && p <= hi) v.push_back(p);
    return v;
}
Row tonesAt(const StrategyInput& in, Tick t) {
    auto pcs = chordPcs(in, t);
    Row v;
    for (int p = in.low; p <= in.high; ++p) if (hasPc(pcs, p)) v.push_back(p);
    return v;
}
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
Note mk(Tick t, Tick d, int p, int v) { return {0, t, d, p, std::clamp(v, 1, 127)}; }
template <class T> const T& at(const std::vector<T>& v, int i) { return v[static_cast<std::size_t>(i)]; }

// Bar b sounds the cells with v >= 512 at the chord tone of rank (v - 512) |chord tones| / 3585.
Notes grayScottRhythm(const Grid& g, RandomStream& rng) {
    auto rows = grayScottBars(g.N, pick(rng, static_cast<std::size_t>(g.N)), g.in.bars);
    Notes out;
    for (int b = 0; b < g.in.bars; ++b)
        for (int c = 0; c < g.N; ++c) {
            int v = at(at(rows, b), c);
            if (v < kGsThreshold) continue;
            Tick t = g.at(b * g.N + c);
            auto ct = tonesAt(g.in, t);
            out.push_back(mk(t, g.h, at(ct, (v - kGsThreshold) * static_cast<int>(ct.size()) / (kGsScale - kGsThreshold + 1)), 70 + v / 160));
        }
    return out;
}

// Cells = the register's scale pitches on a ring; excited cells sound each step.
Notes excitableRing(const Grid& g, RandomStream& rng) {
    auto sp = scalePitches(g.in);
    int P = static_cast<int>(sp.size());
    int c0 = pick(rng, sp.size()), period = (P + 1) / 2 + pick(rng, 3);
    auto states = excitableRun(P, c0, period, g.steps);
    Notes out;
    for (int k = 0; k < g.steps; ++k)
        for (int c = 0; c < P; ++c)
            if (at(at(states, k), c) == 1) out.push_back(mk(g.at(k), g.h, at(sp, c), c == c0 ? 96 : 80));
    return out;
}

// Palindrome of generations: forward x(t+1) = f(x(t)) XOR x(t-1) for the first half, the second half recomputed by the
// backward rule x(t-1) = f(x(t)) XOR x(t+1). Live cell c sounds the chord tone of rank c mod |chord tones|.
Notes reversiblePalindrome(const Grid& g, RandomStream& rng) {
    static const int rules[] = {30, 90, 110, 150};
    int rule = rules[pick(rng, 4)];
    Row x0(static_cast<std::size_t>(g.N));
    for (auto& b : x0) b = pick(rng, 2);
    if (std::count(x0.begin(), x0.end(), 1) == 0) x0[0] = 1;
    int B = g.in.bars, H = (B + 1) / 2;
    std::vector<Row> fwd = {x0};
    Row prev(static_cast<std::size_t>(g.N), 0);
    for (int t = 1; t <= H; ++t) {
        Row nx = reversibleNext(prev, fwd.back(), rule);
        prev = fwd.back();
        fwd.push_back(nx);
    }
    std::vector<Row> back(fwd.size());
    back[static_cast<std::size_t>(H)] = fwd[static_cast<std::size_t>(H)];
    back[static_cast<std::size_t>(H - 1)] = fwd[static_cast<std::size_t>(H - 1)];
    for (int t = H - 1; t >= 1; --t) back[static_cast<std::size_t>(t - 1)] = reversibleNext(back[static_cast<std::size_t>(t + 1)], back[static_cast<std::size_t>(t)], rule);
    Notes out;
    for (int b = 0; b < B; ++b) {
        int gen = std::min(b, B - 1 - b);
        const Row& row = b < H ? at(fwd, gen) : at(back, gen);
        for (int c = 0; c < g.N; ++c) {
            if (!at(row, c)) continue;
            Tick t = g.at(b * g.N + c);
            auto ct = tonesAt(g.in, t);
            out.push_back(mk(t, g.h, ct[static_cast<std::size_t>(c) % ct.size()], c == 0 ? 96 : 82));
        }
    }
    return out;
}

// Bar 0 sounds every cell at the pitch of its state; later bars sound the cells that advanced.
Notes cyclicWaves(const Grid& g, RandomStream& rng) {
    int n = 3 + pick(rng, 3);
    auto sp = scalePitches(g.in);
    int P = static_cast<int>(sp.size());
    auto pitchOf = [&](int s) { return at(sp, s * (P - 1) / (n - 1)); };
    Row s(static_cast<std::size_t>(g.N));
    for (auto& x : s) x = pick(rng, static_cast<std::size_t>(n));
    Notes out;
    for (int c = 0; c < g.N; ++c) out.push_back(mk(g.at(c), g.h, pitchOf(at(s, c)), 84));
    for (int b = 1; b < g.in.bars; ++b) {
        Row nx = cyclicUpdate(s, n);
        for (int c = 0; c < g.N; ++c)
            if (at(nx, c) != at(s, c)) out.push_back(mk(g.at(b * g.N + c), g.h, pitchOf(at(nx, c)), 84));
        s = nx;
    }
    return out;
}

// Three oscillators with period N; voice j sounds in register third j at scale rank (firing count) mod zone size.
Notes coupledCells(const Grid& g, RandomStream& rng) {
    int e = 1 + pick(rng, 2);
    Row ph(3);
    for (auto& p : ph) p = pick(rng, static_cast<std::size_t>(g.N));
    int span1 = g.in.high - g.in.low + 1, b1 = g.in.low + span1 / 3, b2 = g.in.low + 2 * span1 / 3;
    const Row zones[3] = {scaleIn(g.in, g.in.low, b1 - 1), scaleIn(g.in, b1, b2 - 1), scaleIn(g.in, b2, g.in.high)};
    auto fired = coupledRun(ph, g.N, e, g.steps);
    int count[3] = {0, 0, 0};
    Notes out;
    for (int k = 0; k < g.steps; ++k)
        for (int j : at(fired, k)) {
            const Row& z = zones[j];
            out.push_back(mk(g.at(k), g.h, z[static_cast<std::size_t>(count[j]++) % z.size()], 78 + 6 * j));
        }
    return out;
}

using Fn = Notes (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"ra_gray_scott_rhythm", grayScottRhythm}, {"ra_excitable_ring", excitableRing},
        {"ra_reversible_palindrome", reversiblePalindrome}, {"ra_cyclic_waves", cyclicWaves},
        {"ra_coupled_cells", coupledCells},
    };
    return m;
}
}  // namespace

RV automataStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("automata.unknown_strategy", "no reaction-diffusion or automaton strategy '" + id + "'");
    if (in.bars < kMinBars) return RV::fail("automata.infeasible", "automaton strategies need at least two bars");
    if (in.high - in.low < kMinSpan) return RV::fail("automata.infeasible", "automaton strategies need a register of at least 12 semitones");
    Grid g{in};
    g.h = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2;
    g.t0 = spanStart(in);
    Tick total = spanEnd(in) - g.t0;
    if (total / g.h > kMaxSteps) return RV::fail("automata.budget", "automaton strategies render at most 8192 half-beat steps");
    g.N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - g.t0) / g.h);
    g.steps = static_cast<int>(total / g.h);
    Notes out = it->second(g, rng);
    if (id == "ra_reversible_palindrome" && in.param("exact_retrograde") >= 1.0) out = exactRetrograde(out, g.t0, spanEnd(in));  // MG-3788
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerReactionAutomataStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; const char* desc; const char* src; };
    const Def defs[] = {
        {"ra_gray_scott_rhythm", "Gray-Scott rhythm",
         "A fixed-point Gray-Scott-inspired ring, one cell per half beat: the pattern grows, fills the bar, decays and is reseeded.",
         "Gray-Scott kinetics (Gray and Scott 1984; Pearson 1993), integer fixed-point ring"},
        {"ra_excitable_ring", "Excitable ring",
         "Greenberg-Hastings excitable medium on a ring of scale pitches: waves spread both ways from a pacemaker note.",
         "Greenberg and Hastings (1978) excitable medium"},
        {"ra_reversible_palindrome", "Reversible palindrome",
         "Second-order reversible elementary automaton: bar rhythms run forward, then the rule is run backward, so the same bars return in reverse order.",
         "Fredkin second-order reversible automata (Toffoli and Margolus 1990)"},
        {"ra_cyclic_waves", "Cyclic waves",
         "Cyclic cellular automaton across the bar: the first bar states every cell, later bars sound only the cells that advance.",
         "cyclic cellular automaton (Bramson and Griffeath 1989; Fisch, Gravner and Griffeath 1991)"},
        {"ra_coupled_cells", "Coupled cells",
         "Three pulse-coupled integer oscillators in three registers; a firing voice nudges the others, sometimes firing them at once.",
         "pulse-coupled oscillators (after Mirollo and Strogatz 1990)"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        std::vector<ParamSpec> params;
        if (id == "ra_reversible_palindrome")  // MG-3788: opt-in; 0 keeps the bar-order mirror byte-identical
            params.push_back({"exact_retrograde", 0, 1, 0,
                              "1 = the second half is the exact note retrograde of the first half (each note mirrored "
                              "about the middle with its pitch, length and velocity); 0 = generations mirrored by bar order (the default)",
                              true, true});
        addStrategy(r, makeInfo(d.id, d.name, "automata", {TrackRole::Lead}, d.desc, std::string(d.src) + "; original implementation",
                                std::move(params)),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return automataStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::ra
