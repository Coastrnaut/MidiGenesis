// MG-237 integer sequence strategies (see integer_sequences.h). Original implementation from the definitions.
#include "midigenesis/generators/integer_sequences.h"
#include "midigenesis/core/portable_math.h"  // MG-1246

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "../strategy_support.h"

namespace mg::gen::intseq {

// ---------------- sequences ----------------
std::vector<int> primeGaps(int count) {
    std::vector<int> primes;
    for (int limit = 64;; limit *= 2) {
        std::vector<bool> composite(static_cast<std::size_t>(limit + 1), false);
        primes.clear();
        for (int i = 2; i <= limit; ++i) {
            if (composite[static_cast<std::size_t>(i)]) continue;
            primes.push_back(i);
            for (long long j = static_cast<long long>(i) * i; j <= limit; j += i) composite[static_cast<std::size_t>(j)] = true;
        }
        if (static_cast<int>(primes.size()) > count) break;
    }
    std::vector<int> gaps;
    for (int k = 0; k < count; ++k) gaps.push_back(primes[static_cast<std::size_t>(k + 1)] - primes[static_cast<std::size_t>(k)]);
    return gaps;
}

int golomb(int n) {
    if (n < 1) return 0;
    std::vector<int> a = {0, 1};  // no shared state: strategies may run concurrently
    while (static_cast<int>(a.size()) <= n) {
        int m = static_cast<int>(a.size());
        a.push_back(1 + a[static_cast<std::size_t>(m - a[static_cast<std::size_t>(a[static_cast<std::size_t>(m - 1)])])]);
    }
    return a[static_cast<std::size_t>(n)];
}

std::pair<std::int64_t, std::int64_t> vanDerCorput(std::int64_t n, int base) {
    std::int64_t num = 0, den = 1;
    for (; n > 0; n /= base) { num = num * base + n % base; den *= base; }
    return {num, den};
}

namespace {
std::int64_t isqrt(std::int64_t x) {
    std::int64_t r = static_cast<std::int64_t>(pmath::sqrt(static_cast<double>(x)));
    while (r * r > x) --r;
    while ((r + 1) * (r + 1) <= x) ++r;
    return r;
}
}  // namespace

std::int64_t beattySqrt2(std::int64_t n) { return isqrt(2 * n * n); }
std::int64_t beattyPhi(std::int64_t n) { return (n + isqrt(5 * n * n)) / 2; }

std::int64_t sternDiatomic(std::int64_t n) {
    std::int64_t a = 1, b = 0;  // invariant: result = a * s(n) + b * s(n + 1)
    while (n > 0) {
        if (n % 2 == 0) a += b;
        else b += a;
        n /= 2;
    }
    return b;
}

int rudinShapiro(std::int64_t n) {
    int pairs = 0;
    for (; n > 0; n >>= 1) if ((n & 3) == 3) ++pairs;
    return pairs % 2 ? -1 : 1;
}

// ---------------- strategies ----------------
namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;

struct Grid {
    const StrategyInput& in;
    Tick h = 0, t0 = 0, t1 = 0, bar = 0;
    int N = 0, steps = 0, mid = 0;
    Tick at(int k) const { return t0 + k * h; }
};

Result<Grid> makeGrid(const StrategyInput& in) {
    using R = Result<Grid>;
    if (in.bars < kMinBars) return R::fail("integer_sequence.infeasible", "integer sequence strategies need at least two bars");
    if (in.high - in.low < kMinSpan) return R::fail("integer_sequence.infeasible", "integer sequence strategies need a register of at least 12 semitones");
    Grid g{in};
    g.h = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2;
    g.t0 = spanStart(in);
    g.t1 = spanEnd(in);
    g.bar = in.ctx.barTick(in.startBar + 1) - g.t0;
    g.N = static_cast<int>(g.bar / g.h);
    g.steps = g.N * in.bars;
    g.mid = in.low + (in.high - in.low) / 2;
    return g;
}
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
std::vector<int> tonesIn(const StrategyInput& in, Tick t, int lo, int hi) {
    auto pcs = chordPcs(in, t);
    std::vector<int> v;
    for (int p = lo; p <= hi; ++p) if (hasPc(pcs, p)) v.push_back(p);
    return v;
}
// Chord tones in [lo, hi]; if none (e.g. a diminished triad in a 6-semitone zone), the register's chord tone nearest
// the zone centre, so the strategy never indexes an empty list.
std::vector<int> zoneTones(const StrategyInput& in, Tick t, int lo, int hi) {
    auto v = tonesIn(in, t, lo, hi);
    if (v.empty()) v.push_back(byDistance(tonesIn(in, t, in.low, in.high), (lo + hi) / 2).front());
    return v;
}
Note mk(Tick t, Tick d, int p, int v) { return {0, t, d, p, std::clamp(v, 1, 127)}; }

// IOIs from prime gaps (capped at 8 half beats); pitches cycle upward through the current chord tones.
V primeGapRhythm(const Grid& g, RandomStream& rng) {
    int i0 = pick(rng, 32);
    auto gaps = primeGaps(i0 + g.steps + 1);
    V out;
    Tick t = g.t0;
    for (int k = 0, idx = 0; t < g.t1; ++k, ++idx) {
        Tick d = std::min(gaps[static_cast<std::size_t>(i0 + k)], 8) * g.h;
        auto ct = tonesIn(g.in, t, g.in.low, g.in.high);
        out.push_back(mk(t, std::min(d, g.t1 - t), ct[static_cast<std::size_t>(idx) % ct.size()], (t - g.t0) % g.bar == 0 ? 96 : 80));
        t += d;
    }
    return out;
}

// Golomb staircase: scale pitch index (a(n) - 1) mod |scale pitches in register|, eighth notes.
V golombStaircase(const Grid& g, RandomStream& rng) {
    int n0 = 1 + pick(rng, 16);
    auto sp = scalePitches(g.in);
    V out;
    for (int k = 0; k < g.steps; ++k)
        out.push_back(mk(g.at(k), g.h, sp[static_cast<std::size_t>(golomb(n0 + k) - 1) % sp.size()], k % g.N == 0 ? 96 : 78));
    return out;
}

// Van der Corput fill: bar b sounds the first K_b distinct grid positions floor(v_n * N), K_b = min(N, 2 + r b);
// each pitch is the chord tone at index floor(v_n * |chord tones in register|).
V vdcFill(const Grid& g, RandomStream& rng) {
    int base = 2 + pick(rng, 2), r = 1 + pick(rng, 2);
    V out;
    for (int b = 0; b < g.in.bars; ++b) {
        int K = std::min(g.N, 2 + r * b);
        std::map<int, std::pair<std::int64_t, std::int64_t>> chosen;  // position -> fraction
        for (std::int64_t n = 0; static_cast<int>(chosen.size()) < K && n < 4096; ++n) {
            auto [num, den] = vanDerCorput(n, base);
            int pos = static_cast<int>(num * g.N / den);
            chosen.emplace(pos, std::make_pair(num, den));
        }
        for (const auto& [pos, f] : chosen) {
            Tick t = g.at(b * g.N + pos);
            auto ct = tonesIn(g.in, t, g.in.low, g.in.high);
            out.push_back(mk(t, g.h, ct[static_cast<std::size_t>(f.first * static_cast<std::int64_t>(ct.size()) / f.second)], pos == 0 ? 92 : 78));
        }
    }
    return out;
}

// Beatty hocket: step k (1-based) belongs to the lower voice iff k = floor(n alpha) for some n (alpha = sqrt 2 or phi);
// the complementary Beatty sequence takes the upper voice. Lower voice ascends, upper descends through chord tones.
V beattyHocket(const Grid& g, RandomStream& rng) {
    bool phi = rng.chance(0.5);
    std::set<std::int64_t> lowSteps;
    for (std::int64_t n = 1;; ++n) {
        std::int64_t v = phi ? beattyPhi(n) : beattySqrt2(n);
        if (v > g.steps) break;
        lowSteps.insert(v);
    }
    int ra = pick(rng, 3), rb = pick(rng, 3);
    V out;
    for (int k = 1; k <= g.steps; ++k) {
        Tick t = g.at(k - 1);
        if (lowSteps.count(k)) {
            auto lo = zoneTones(g.in, t, g.in.low, g.mid - 1);
            out.push_back(mk(t, g.h, lo[static_cast<std::size_t>(ra++) % lo.size()], 88));
        } else {
            auto hi = zoneTones(g.in, t, g.mid, g.in.high);
            int idx = static_cast<int>(hi.size()) - 1 - (rb++ % static_cast<int>(hi.size()));
            out.push_back(mk(t, g.h, hi[static_cast<std::size_t>(idx)], 76));
        }
    }
    return out;
}

// Stern-Brocot polyrhythm: bar b plays the b-th Calkin-Wilf pair (s(n), s(n + 1)) with both terms <= 6 from a seeded
// n0: s(n) evenly spaced lower-voice onsets against s(n + 1) upper-voice onsets.
V sternBrocotPolyrhythm(const Grid& g, RandomStream& rng) {
    // Every Calkin-Wilf pair (s(n), s(n + 1)) with both terms <= 6 occurs for some n < 64 (depth <= 6 in the tree);
    // bars walk these pairs cyclically from a seeded start, so the walk is bounded and never exhausts.
    std::vector<std::pair<std::int64_t, std::int64_t>> pairs;
    for (std::int64_t n = 1; n < 64; ++n)
        if (sternDiatomic(n) <= 6 && sternDiatomic(n + 1) <= 6) pairs.push_back({sternDiatomic(n), sternDiatomic(n + 1)});
    std::size_t start = static_cast<std::size_t>(pick(rng, pairs.size()));
    V out;
    for (int b = 0; b < g.in.bars; ++b) {
        auto [p, q] = pairs[(start + static_cast<std::size_t>(b)) % pairs.size()];
        Tick bs = g.at(b * g.N);
        for (std::int64_t i = 0; i < p; ++i) {
            Tick t = bs + g.bar * i / p;
            auto lo = zoneTones(g.in, t, g.in.low, g.mid - 1);
            out.push_back(mk(t, g.bar / (2 * p), lo[static_cast<std::size_t>(i) % lo.size()], i == 0 ? 94 : 82));
        }
        for (std::int64_t i = 0; i < q; ++i) {
            Tick t = bs + g.bar * i / q;
            auto hi = zoneTones(g.in, t, g.mid, g.in.high);
            out.push_back(mk(t, g.bar / (2 * q), hi[hi.size() - 1 - static_cast<std::size_t>(i) % hi.size()], 74));
        }
    }
    return out;
}

// Rudin-Shapiro walk: scale index moves +1 or -1 (mod the number of scale pitches in register) by r(n0 + k).
V rudinShapiroWalk(const Grid& g, RandomStream& rng) {
    std::int64_t n0 = pick(rng, 64);
    auto sp = scalePitches(g.in);
    int S = static_cast<int>(sp.size()), idx = S / 2;
    V out;
    for (int k = 0; k < g.steps; ++k) {
        if (k > 0) idx = ((idx + rudinShapiro(n0 + k)) % S + S) % S;
        out.push_back(mk(g.at(k), g.h, sp[static_cast<std::size_t>(idx)], k % g.N == 0 ? 94 : 80));
    }
    return out;
}

using Fn = V (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"is_prime_gap_rhythm", primeGapRhythm}, {"is_golomb_staircase", golombStaircase}, {"is_vdc_fill", vdcFill},
        {"is_beatty_hocket", beattyHocket},      {"is_stern_brocot_polyrhythm", sternBrocotPolyrhythm},
        {"is_rudin_shapiro_walk", rudinShapiroWalk},
    };
    return m;
}
}  // namespace

RV integerSequenceStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("integer_sequence.unknown_strategy", "no integer sequence strategy '" + id + "'");
    auto g = makeGrid(in);
    if (!g) return g.error();
    V out = it->second(g.value(), rng);
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerIntegerSequenceStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; const char* desc; const char* src; };
    const Def defs[] = {
        {"is_prime_gap_rhythm", "Prime-gap rhythm",
         "Inter-onset times from consecutive prime gaps (capped at four beats) carrying an upward chord-tone cycle.", "prime gaps (OEIS A001223)"},
        {"is_golomb_staircase", "Golomb staircase",
         "Eighth notes whose scale position follows Golomb's self-describing sequence: a staircase of growing runs.", "Golomb's sequence (OEIS A001462)"},
        {"is_vdc_fill", "Van der Corput bar fill",
         "Each bar adds onsets in van der Corput order (base 2 or 3), filling the bar evenly as density grows.", "van der Corput radical inverse (1935)"},
        {"is_beatty_hocket", "Beatty hocket",
         "Two voices split the eighth-note grid exactly by a Beatty sequence and its complement (sqrt 2 or phi).", "Beatty sequences, Rayleigh's theorem (OEIS A001951, A000201)"},
        {"is_stern_brocot_polyrhythm", "Stern-Brocot polyrhythm",
         "Each bar is a p:q cross-rhythm taken from successive Calkin-Wilf pairs of Stern's diatomic sequence.", "Stern's diatomic sequence / Calkin-Wilf tree (OEIS A002487)"},
        {"is_rudin_shapiro_walk", "Rudin-Shapiro walk",
         "Scale walk stepping up or down by the Rudin-Shapiro sign, wrapping within the register.", "Rudin-Shapiro sequence (OEIS A020985)"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "sequence", {TrackRole::Lead}, d.desc,
                                std::string(d.src) + "; computed from the definition, no OEIS data bundled; original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return integerSequenceStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::intseq
