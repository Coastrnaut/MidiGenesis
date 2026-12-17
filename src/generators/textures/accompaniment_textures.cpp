// MG-235 accompaniment textures (see accompaniment_textures.h). Original implementation.
#include "midigenesis/generators/accompaniment_textures.h"

#include <algorithm>
#include <map>

#include "../strategy_support.h"

namespace mg::gen::accomp {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;

struct Grid {
    const StrategyInput& in;
    Tick P = 0, H = 0, bar = 0;
    int np = 0, mid = 0;
    Tick barStart(int b) const { return in.ctx.barTick(in.startBar + b); }
};

Result<Grid> makeGrid(const StrategyInput& in) {
    using R = Result<Grid>;
    if (in.bars < kMinBars) return R::fail("accompaniment.infeasible", "accompaniment textures need at least two bars");
    if (in.high - in.low < kMinSpan) return R::fail("accompaniment.infeasible", "accompaniment textures need a register of at least 24 semitones");
    Grid g{in};
    auto m = in.ctx.timeMap.meterAtBar(in.startBar);
    Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    bool compound = m.denominator == 8 && (m.numerator == 6 || m.numerator == 9 || m.numerator == 12);
    g.P = compound ? 3 * beat : beat;
    g.H = g.P / 2;
    g.bar = in.ctx.barTick(in.startBar + 1) - in.ctx.barTick(in.startBar);
    g.np = static_cast<int>(g.bar / g.P);
    g.mid = in.low + (in.high - in.low) / 2;
    return g;
}

int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
int rootPc(const StrategyInput& in, Tick t) {
    const ChordEvent* c = in.ctx.chordAt(t);
    return pc(c ? c->root : in.ctx.key.tonic);
}
// Chord pitch class 7 semitones above the root, else 6, else 8, else the root.
int fifthPc(const StrategyInput& in, Tick t) {
    int r = rootPc(in, t);
    auto pcs = chordPcs(in, t);
    for (int iv : {7, 6, 8}) for (int p : pcs) if (pc(p - r) == iv) return pc(p);
    return r;
}
std::vector<int> tonesIn(const StrategyInput& in, Tick t, int lo, int hi) {
    auto pcs = chordPcs(in, t);
    std::vector<int> v;
    for (int p = std::max(0, lo); p <= std::min(127, hi); ++p) if (hasPc(pcs, p)) v.push_back(p);
    return v;
}
std::vector<int> lowTones(const Grid& g, Tick t) { return tonesIn(g.in, t, g.in.low, g.mid - 1); }
std::vector<int> highTones(const Grid& g, Tick t) { return tonesIn(g.in, t, g.mid, g.in.high); }
std::vector<int> withPcIn(int pcl, int lo, int hi) {
    std::vector<int> v;
    for (int p = lo; p <= hi; ++p) if (pc(p) == pc(pcl)) v.push_back(p);
    return v;
}
// Three (optionally four) consecutive high-zone chord tones, window chosen by seed.
std::vector<int> voicing(const Grid& g, Tick t, RandomStream& rng, bool allowFour) {
    auto hi = highTones(g, t);
    // MG-3612: fewer than three high-zone tones (a power chord or one pitch class in a narrow zone) sounds them all,
    // without a draw; pick(rng, 0) threw and a single tone wrapped the size. Three or more tones are unchanged.
    if (hi.size() < 3) return hi;
    std::size_t w = static_cast<std::size_t>(pick(rng, hi.size() - 2));
    std::size_t n = (allowFour && w + 3 < hi.size() && rng.chance(0.5)) ? 4 : 3;
    return std::vector<int>(hi.begin() + static_cast<std::ptrdiff_t>(w), hi.begin() + static_cast<std::ptrdiff_t>(w + n));
}
void emit(V& out, Tick t, Tick d, const std::vector<int>& ps, int vel) { for (int p : ps) out.push_back({0, t, d, p, std::clamp(vel, 1, 127)}); }

// ---------------- stride ----------------
V stride(const Grid& g, RandomStream& rng) {
    V out;
    for (int b = 0; b < g.in.bars; ++b)
        for (int i = 0; i < g.np; ++i) {
            Tick t = g.barStart(b) + i * g.P;
            if (i % 2 == 0) {
                int pcl = i == 0 ? rootPc(g.in, t) : (rng.chance(0.5) ? rootPc(g.in, t) : fifthPc(g.in, t));
                int p = withPcIn(pcl, g.in.low, g.mid - 1).front();
                emit(out, t, g.H, {p, p + 12}, 96);
            } else {
                emit(out, t, g.H, voicing(g, t, rng, true), 74);
            }
        }
    return out;
}

// ---------------- ragtime-style alternating bass ----------------
V ragtime(const Grid& g, RandomStream& rng) {
    V out;
    int k = 0;
    for (int b = 0; b < g.in.bars; ++b)
        for (int i = 0; i < g.np; ++i) {
            Tick t = g.barStart(b) + i * g.P;
            if (i % 2 == 0) {
                auto c = withPcIn(k++ % 2 == 0 ? rootPc(g.in, t) : fifthPc(g.in, t), g.in.low, g.mid - 1);
                emit(out, t, g.H, {c[static_cast<std::size_t>(pick(rng, c.size()))]}, 94);
            } else {
                emit(out, t, g.H, voicing(g, t, rng, false), 72);
            }
        }
    return out;
}

// ---------------- waltz ----------------
V waltz(const Grid& g, RandomStream& rng) {
    V out;
    for (int b = 0; b < g.in.bars; ++b) {
        Tick bs = g.barStart(b);
        auto c = withPcIn(rootPc(g.in, bs), g.in.low, g.mid - 1);
        emit(out, bs, g.bar, {c[static_cast<std::size_t>(pick(rng, c.size()))]}, 92);
        for (int i = 1; i < g.np; ++i) emit(out, bs + i * g.P, g.H, voicing(g, bs + i * g.P, rng, true), i == 1 ? 76 : 70);
    }
    return out;
}

// ---------------- ostinato development ----------------
V ostinato(const Grid& g, RandomStream& rng) {
    int S = static_cast<int>(g.bar / g.H);
    int base = std::min(3 + pick(rng, 2), S - 1);
    std::vector<int> others;
    for (int s = 1; s < S; ++s) others.push_back(s);
    rng.shuffle(others);
    std::vector<int> figure = {0};
    figure.insert(figure.end(), others.begin(), others.begin() + (base - 1));
    std::vector<int> growth(others.begin() + (base - 1), others.end());
    std::vector<int> index(static_cast<std::size_t>(S));
    for (auto& x : index) x = pick(rng, 4);
    V out;
    for (int b = 0; b < g.in.bars; ++b) {
        std::vector<int> active = figure;
        int add = std::min<int>(b / 2, static_cast<int>(growth.size()));
        active.insert(active.end(), growth.begin(), growth.begin() + add);
        std::sort(active.begin(), active.end());
        for (int s : active) {
            Tick t = g.barStart(b) + s * g.H;
            auto hi = highTones(g, t);
            emit(out, t, g.H, {hi[static_cast<std::size_t>(index[static_cast<std::size_t>(s)]) % hi.size()]}, s == 0 ? 84 : 72);
        }
    }
    return out;
}

// ---------------- broken chords in contrary motion ----------------
int startTone(const std::vector<int>& tones, int lo, int hi, RandomStream& rng) {
    int q1 = lo + (hi - lo) / 4, q3 = lo + 3 * (hi - lo) / 4;
    std::vector<int> c;
    for (int p : tones) if (p >= q1 && p <= q3) c.push_back(p);
    if (!c.empty()) return c[static_cast<std::size_t>(pick(rng, c.size()))];
    return byDistance(tones, (lo + hi) / 2).front();
}
int stepFrom(const std::vector<int>& tones, int from, int dir) {
    int best = -1;
    for (int p : tones)
        if ((p - from) * dir > 0 && (best < 0 || std::abs(p - from) < std::abs(best - from))) best = p;
    return best;
}
V brokenContrary(const Grid& g, RandomStream& rng) {
    V out;
    for (int b = 0; b < g.in.bars; ++b) {
        Tick bs = g.barStart(b);
        int up = startTone(highTones(g, bs), g.mid, g.in.high, rng), lo = startTone(lowTones(g, bs), g.in.low, g.mid - 1, rng);
        int dir = 1;
        emit(out, bs, g.P, {lo, up}, 80);
        for (int i = 1; i < g.np; ++i) {
            Tick t = bs + i * g.P;
            auto ht = highTones(g, t), lt = lowTones(g, t);
            int nu = stepFrom(ht, up, dir), nl = stepFrom(lt, lo, -dir);
            if (nu < 0 || nl < 0) {
                dir = -dir;
                nu = stepFrom(ht, up, dir);
                nl = stepFrom(lt, lo, -dir);
            }
            if (nu < 0) nu = byDistance(ht, up).front();
            if (nl < 0) nl = byDistance(lt, lo).front();
            up = nu;
            lo = nl;
            emit(out, t, g.P, {lo, up}, 72);
        }
    }
    return out;
}

// ---------------- sparse comping response ----------------
V sparseComping(const Grid& g, RandomStream& rng) {
    std::vector<Tick> freeSlots;
    for (Tick k = 1; k * g.H < g.bar; k += 2) if (2 * k * g.H >= g.bar) freeSlots.push_back(k * g.H);
    V out;
    for (int b = 0; b < g.in.bars; ++b) {
        std::vector<Tick> s = freeSlots;
        std::size_t count = 1 + static_cast<std::size_t>(pick(rng, std::min<std::size_t>(2, s.size())));
        rng.shuffle(s);
        s.resize(count);
        std::sort(s.begin(), s.end());
        for (Tick off : s) {
            Tick t = g.barStart(b) + off;
            // Two draws in one call have no defined order in C++; MSVC drew the velocity first, so it is drawn
            // first here on every compiler (Windows output unchanged; Clang drew the voicing first).
            const int vel = 66 + pick(rng, 12);
            emit(out, t, g.H, voicing(g, t, rng, true), vel);
        }
    }
    return out;
}

using Fn = V (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"at_stride", stride},           {"at_ragtime_alternating", ragtime},   {"at_waltz", waltz},
        {"at_ostinato_development", ostinato}, {"at_broken_contrary", brokenContrary}, {"at_sparse_comping_response", sparseComping},
    };
    return m;
}
}  // namespace

RV accompanimentTexture(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("accompaniment.unknown_strategy", "no accompaniment texture '" + id + "'");
    auto g = makeGrid(in);
    if (!g) return g.error();
    V out = it->second(g.value(), rng);
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerAccompanimentTextureStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; const char* desc; };
    const Def defs[] = {
        {"at_stride", "Accompaniment: stride",
         "Low octave bass strokes on even pulses (root first, then root or fifth) and high-zone chords on odd pulses."},
        {"at_ragtime_alternating", "Accompaniment: ragtime-style alternating bass",
         "Single low bass notes alternating root and fifth across the span, three-note high-zone chords between them."},
        {"at_waltz", "Accompaniment: waltz",
         "A root held through each bar in the low zone with high-zone chords on every following pulse."},
        {"at_ostinato_development", "Accompaniment: ostinato development",
         "A fixed one-bar chord-tone figure that keeps every onset and gains one new onset every two bars."},
        {"at_broken_contrary", "Accompaniment: broken chords in contrary motion",
         "Two broken-chord lines, one per register zone, moving in strictly opposite directions on every pulse."},
        {"at_sparse_comping_response", "Accompaniment: sparse comping response",
         "One or two short chords per bar on off-beat half pulses in the second half only, leaving the first half free."},
    };
    const std::vector<TrackRole> roles = {TrackRole::Piano, TrackRole::Chords};
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "accompaniment", roles, d.desc,
                                "Keyboard accompaniment idioms (general practice); register stratification (McAdams et al. 2022, S060); original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return accompanimentTexture(id, in, rng); });
    }
}

}  // namespace mg::gen::accomp
