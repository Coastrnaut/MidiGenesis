// MG-231 rhythm grammar (see rhythm_grammar.h). Original implementation.
#include "midigenesis/generators/rhythm_grammar.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>
#include <set>

#include "strategy_support.h"

namespace mg::gen::rgram {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;
using E = std::vector<RhythmEvent>;

struct Grid {
    const StrategyInput& in;
    Tick t0 = 0, t1 = 0, bar = 0, beat = 0, pulse = 0;
    int N = 0, beats = 0, variant = 0;
    Tick barAt(int k) const { return in.ctx.barTick(in.startBar + k); }
};

Result<Grid> makeGrid(const StrategyInput& in) {
    using R = Result<Grid>;
    if (in.bars < kMinBars) return R::fail("rhythm.infeasible", "rhythm grammar needs at least two bars");
    if (in.high - in.low < kMinRegister) return R::fail("rhythm.infeasible", "the register is narrower than 24 semitones");
    Grid g{in};
    g.t0 = in.ctx.barTick(in.startBar);
    g.t1 = in.ctx.barTick(in.startBar + in.bars);
    g.bar = g.barAt(1) - g.barAt(0);
    g.beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    g.pulse = g.beat / 2;
    g.N = static_cast<int>(g.bar / g.pulse);
    g.beats = in.ctx.timeMap.meterAtBar(in.startBar).numerator;
    auto it = in.params.find("variant");
    g.variant = it == in.params.end() ? 0 : std::clamp(static_cast<int>(std::lround(it->second)), 0, 2);
    return g;
}

void sortEvents(E& e) {
    std::stable_sort(e.begin(), e.end(), [](const RhythmEvent& a, const RhythmEvent& b) { return a.start != b.start ? a.start < b.start : a.layer < b.layer; });
}

struct Built { E events; std::vector<int> pitch; };  // pitch empty: chord tones by layer

// ---------------- additive grouping ----------------
void compositions(int n, std::vector<int>& cur, std::vector<std::vector<int>>& out) {
    if (n == 0) {
        bool two = std::find(cur.begin(), cur.end(), 2) != cur.end(), three = std::find(cur.begin(), cur.end(), 3) != cur.end();
        if (two && three) out.push_back(cur);
        return;
    }
    for (int g : {2, 3}) if (g <= n) { cur.push_back(g); compositions(n - g, cur, out); cur.pop_back(); }
}
std::vector<int> threesFirst(int n) {
    for (int a = n / 3; a >= 1; --a) {
        int rest = n - 3 * a;
        if (rest >= 2 && rest % 2 == 0) { std::vector<int> v(static_cast<std::size_t>(a), 3); v.insert(v.end(), static_cast<std::size_t>(rest / 2), 2); return v; }
    }
    return {};
}
Built additive(const Grid& g, RandomStream& rng) {
    Tick u = g.N == 6 ? g.pulse / 2 : g.pulse;
    int n = static_cast<int>(g.bar / u);
    std::vector<std::vector<int>> perBar(static_cast<std::size_t>(g.in.bars));
    auto fixed = threesFirst(n);
    if (g.variant == 2) std::reverse(fixed.begin(), fixed.end());
    bool done = false;
    if (g.variant == 0) {
        std::vector<int> cur;
        std::vector<std::vector<int>> all;
        compositions(n, cur, all);
        for (int t = 0; t < kRedraws && !done; ++t) {
            std::set<std::vector<int>> distinct;
            for (auto& b : perBar) { b = all[static_cast<std::size_t>(rng.below(all.size()))]; distinct.insert(b); }
            done = distinct.size() >= 2;
        }
    }
    if (!done) for (auto& b : perBar) b = threesFirst(n);
    if (g.variant == 2) for (auto& b : perBar) b = fixed;
    Built out;
    for (int k = 0; k < g.in.bars; ++k) {
        Tick at = 0;
        for (int grp : perBar[static_cast<std::size_t>(k)]) {
            out.events.push_back({g.barAt(k) + at, grp * u, 0, at == 0 ? 2 : 1});
            at += grp * u;
        }
    }
    return out;
}

// ---------------- metric displacement ----------------
Built displacement(const Grid& g, RandomStream& rng) {
    std::vector<int> fig = {0, 2, g.N / 2 + 1};
    int k = g.variant == 2 ? 3 : 1;
    if (g.variant == 0) {
        int c = 3 + static_cast<int>(rng.below(static_cast<std::uint64_t>(g.N / 2 - 2)));
        std::vector<int> rest;
        for (int p = 1; p < g.N; ++p) rest.push_back(p);
        rng.shuffle(rest);
        fig = {0};
        fig.insert(fig.end(), rest.begin(), rest.begin() + (c - 1));
        k = 1 + 2 * static_cast<int>(rng.below(static_cast<std::uint64_t>(g.N / 2)));
    }
    int half = (g.in.bars + 1) / 2;
    Built out;
    for (int b = 0; b < g.in.bars; ++b) {
        int shift = b < half ? 0 : k;
        std::vector<std::pair<int, int>> ps;
        for (int p : fig) ps.push_back({(p + shift) % g.N, p == 0 ? 2 : 1});
        std::sort(ps.begin(), ps.end());
        for (std::size_t i = 0; i < ps.size(); ++i) {
            int next = i + 1 < ps.size() ? ps[i + 1].first : g.N;
            out.events.push_back({g.barAt(b) + ps[i].first * g.pulse, (next - ps[i].first) * g.pulse, 0, ps[i].second});
        }
    }
    return out;
}

// ---------------- complementary ----------------
bool hasAdjacent(const std::vector<char>& inA, char want) {
    for (std::size_t p = 0; p + 1 < inA.size(); ++p) if (inA[p] == want && inA[p + 1] == want) return true;
    return false;
}
Built complementary(const Grid& g, RandomStream& rng) {
    auto fromSet = [&](std::initializer_list<int> s) { std::vector<char> a(static_cast<std::size_t>(g.N), 0); for (int p : s) if (static_cast<std::size_t>(p) < a.size()) a[static_cast<std::size_t>(p)] = 1; return a; };
    std::vector<char> A = g.variant == 2 ? fromSet({0, 3, 4, g.N - 1}) : fromSet({0, 2, 3, g.N - 2});
    if (g.variant == 0) {
        int lo = (3 * g.N + 7) / 8, hi = 5 * g.N / 8;
        for (int t = 0; t < kRedraws; ++t) {
            int size = lo + static_cast<int>(rng.below(static_cast<std::uint64_t>(hi - lo + 1)));
            std::vector<int> rest;
            for (int p = 1; p < g.N; ++p) rest.push_back(p);
            rng.shuffle(rest);
            std::vector<char> a(static_cast<std::size_t>(g.N), 0);
            a[0] = 1;
            for (int i = 0; i + 1 < size; ++i) a[static_cast<std::size_t>(rest[static_cast<std::size_t>(i)])] = 1;
            if (hasAdjacent(a, 1) && hasAdjacent(a, 0)) { A = a; break; }
        }
    }
    int firstB = -1;
    for (int p = 0; p < g.N && firstB < 0; ++p) if (!A[static_cast<std::size_t>(p)]) firstB = p;
    Built out;
    for (int b = 0; b < g.in.bars; ++b)
        for (int p = 0; p < g.N; ++p) {
            bool a = A[static_cast<std::size_t>(p)] != 0;
            out.events.push_back({g.barAt(b) + p * g.pulse, g.pulse, a ? 0 : 1, a ? (p == 0 ? 2 : 0) : (p == firstB ? 1 : 0)});
        }
    return out;
}

// ---------------- hocket ----------------
Built hocket(const Grid& g, RandomStream& rng) {
    int total = g.in.bars * g.N;
    std::vector<int> runs;
    auto cycle = [&](std::vector<int> c) { runs.clear(); for (int n = 0, i = 0; n < total; ++i) { runs.push_back(c[static_cast<std::size_t>(i) % c.size()]); n += runs.back(); } };
    if (g.variant == 2) cycle({3, 2, 1}); else cycle({1, 2, 3});
    if (g.variant == 0) {
        for (int t = 0; t < kRedraws; ++t) {
            std::vector<int> r;
            std::set<int> lens;
            for (int n = 0; n < total;) { r.push_back(1 + static_cast<int>(rng.below(3))); lens.insert(std::min(r.back(), total - n)); n += r.back(); }
            if (lens.size() >= 2) { runs = r; break; }
        }
    }
    int mid = (g.in.low + g.in.high) / 2;
    std::vector<int> sp;
    for (int p : scalePitches(g.in)) if (p >= mid - 12 && p < mid) sp.push_back(p);
    int idx = 0;
    for (int i = 1; i < static_cast<int>(sp.size()); ++i) if (std::abs(sp[static_cast<std::size_t>(i)] - (mid - 6)) < std::abs(sp[static_cast<std::size_t>(idx)] - (mid - 6))) idx = i;
    int dir = 1;
    Built out;
    int p = 0, layer = 0;
    for (int run : runs) {
        for (int j = 0; j < run && p < total; ++j, ++p) {
            if (p > 0) {
                if (rng.chance(0.25)) dir = -dir;
                if (idx + dir < 0 || idx + dir >= static_cast<int>(sp.size())) dir = -dir;
                idx += dir;
            }
            out.events.push_back({g.t0 + p * g.pulse, g.pulse, layer, p % g.N == 0 ? 2 : j == 0 ? 1 : 0});
            out.pitch.push_back(sp[static_cast<std::size_t>(idx)] + 12 * layer);
        }
        layer = 1 - layer;
    }
    return out;
}

// ---------------- hemiola ----------------
Built hemiola(const Grid& g, RandomStream& rng) {
    bool metricFirst = g.variant == 1 || (g.variant == 0 && rng.chance(0.5));
    Built out;
    auto metricBar = [&](int b) { for (int k = 0; k < g.beats; ++k) out.events.push_back({g.barAt(b) + k * g.beat, g.beat, 0, k == 0 ? 2 : 0}); };
    int unit = 0;
    for (; 2 * unit + 1 < g.in.bars; ++unit) {
        bool metric = (unit % 2 == 0) == metricFirst;
        if (metric) { metricBar(2 * unit); metricBar(2 * unit + 1); continue; }
        Tick s = g.barAt(2 * unit), third = (g.barAt(2 * unit + 2) - s) / 3;
        for (int i = 0; i < 3; ++i) out.events.push_back({s + i * third, third, 0, 2});
    }
    if (g.in.bars % 2) metricBar(g.in.bars - 1);
    return out;
}

// ---------------- cross-rhythm ----------------
Built crossRhythm(const Grid& g, RandomStream& rng) {
    std::vector<int> allowed;
    for (int s : {3, 5, 7}) if (g.N % s) allowed.push_back(s);
    int s = allowed[g.variant == 2 ? 1 : 0];
    if (g.variant == 0) s = allowed[static_cast<std::size_t>(rng.below(allowed.size()))];
    Built out;
    for (int b = 0; b < g.in.bars; ++b)
        for (int k = 0; k < g.beats; ++k) out.events.push_back({g.barAt(b) + k * g.beat, g.beat, 0, k == 0 ? 2 : 1});
    for (int p = 0; g.t0 + p * g.pulse < g.t1; p += s) out.events.push_back({g.t0 + p * g.pulse, g.pulse, 1, p % g.N == 0 ? 2 : 1});
    sortEvents(out.events);
    return out;
}

// ---------------- alternating density ----------------
Built density(const Grid& g, RandomStream& rng) {
    bool sparseFirst = g.variant == 1 || (g.variant == 0 && rng.chance(0.5));
    Built out;
    for (int b = 0; b < g.in.bars; ++b) {
        Tick s = g.barAt(b);
        if ((b % 2 == 0) == sparseFirst) {
            out.events.push_back({s, g.bar / 2, 0, 2});
            out.events.push_back({s + g.bar / 2, g.bar / 2, 0, 1});
            continue;
        }
        int omit = g.variant == 0 && rng.chance(0.5) ? 1 + 2 * static_cast<int>(rng.below(static_cast<std::uint64_t>(g.N / 2))) : -1;
        for (int p = 0; p < g.N; ++p)
            if (p != omit) out.events.push_back({s + p * g.pulse, g.pulse, 0, p == 0 ? 2 : p % 2 == 0 ? 1 : 0});
    }
    return out;
}

using Builder = Built (*)(const Grid&, RandomStream&);
const std::map<std::string, Builder>& builders() {
    static const std::map<std::string, Builder> m = {
        {"rg_additive_grouping", additive}, {"rg_metric_displacement", displacement}, {"rg_complementary", complementary},
        {"rg_hocket", hocket},              {"rg_hemiola", hemiola},                  {"rg_cross_rhythm", crossRhythm},
        {"rg_alternating_density", density},
    };
    return m;
}

Result<std::pair<Grid, Built>> build(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    using R = Result<std::pair<Grid, Built>>;
    auto it = builders().find(id);
    if (it == builders().end()) return R::fail("rhythm.unknown_strategy", "no rhythm-grammar strategy '" + id + "'");
    auto g = makeGrid(in);
    if (!g) return g.error();
    // MG-3612: refuse bars too short for the figure before any draw (2/x and 1/x meters threw RandomStream::below(0),
    // read past the shuffled positions or returned no notes). Every meter that worked before is unchanged.
    const Grid& grid = g.value();
    if (id == "rg_additive_grouping" && threesFirst(static_cast<int>(grid.bar / (grid.N == 6 ? grid.pulse / 2 : grid.pulse))).empty())
        return R::fail("rhythm.infeasible", "additive grouping needs a bar that splits into groups of two and three");
    if (id == "rg_metric_displacement" && (grid.N < 4 || (grid.variant == 0 && grid.N < 6)))
        return R::fail("rhythm.infeasible", "metric displacement needs at least six half-beats per bar (four with a fixed variant)");
    Built b = it->second(g.value(), rng);
    return std::make_pair(g.value(), std::move(b));
}

// Chord tone at t nearest `target` inside [lo, hi] and in the key; nearest scale pitch otherwise.
int layerPitch(const StrategyInput& in, Tick t, int lo, int hi, int target) {
    auto pcs = chordPcs(in, t);
    int best = -1;
    for (int p : scalePitches(in))
        if (p >= lo && p <= hi && hasPc(pcs, p) && (best < 0 || std::abs(p - target) < std::abs(best - target))) best = p;
    if (best >= 0) return best;
    for (int p : scalePitches(in))
        if (p >= lo && p <= hi && (best < 0 || std::abs(p - target) < std::abs(best - target))) best = p;
    return best;
}
}  // namespace

Result<RhythmFigure> rhythmFigure(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto b = build(id, in, rng);
    if (!b) return b.error();
    RhythmFigure f;
    f.pulse = b.value().first.pulse;
    f.events = b.value().second.events;
    if (b.value().second.pitch.empty()) sortEvents(f.events);
    return f;
}

void registerRhythmGrammarStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> roles = {TrackRole::Lead, TrackRole::Percussion};
    const std::vector<ParamSpec> params = {{"variant", 0.0, 2.0, 0.0, "0 = seeded; 1, 2 = fixed variants"}};
    // rg_hemiola's variant is a whole number: the figure reads round(variant) (0 seeded, 1 metric grouping first, 2
    // hemiola first), and Music's P7 sensitivity run found no distinct output for a fractional value, so fractions
    // are refused (params.integer on every surface, registry.param_integer in MGL). Default 0 is unchanged.
    // Music P14: 2 is a real variant (hemiola first). The seeded default plays exactly the figure of 1 or of 2, so on a
    // seed that picks hemiola first (the catalogue fixture's seed) 2 is byte-identical to the default.
    const std::vector<ParamSpec> hemiolaParams = {{"variant", 0.0, 2.0, 0.0,
        "0 = seeded (the figure of 1 or 2, chosen by the seed); 1 = metric grouping first; 2 = hemiola first; whole numbers only "
        "(Music P7: fractions gave no distinct output)",
        true}};
    struct Def { const char* id; const char* name; const char* desc; const char* prov; };
    const Def defs[] = {
        {"rg_additive_grouping", "Rhythm: additive grouping",
         "Each bar grouped additively into twos and threes (varying per bar when seeded), one accented note per group.",
         "Additive rhythm (general theory); original implementation"},
        {"rg_metric_displacement", "Rhythm: metric displacement",
         "A one-bar figure repeated, then shifted an odd number of half-beat pulses so its accent falls off the beat.",
         "Metric displacement (concept, Krebs); pulse-grid rotation (Toussaint 2005); original implementation"},
        {"rg_complementary", "Rhythm: complementary layers",
         "Two register layers interlock: the upper layer sounds exactly the pulses the lower layer leaves silent.",
         "Complementary / interlocking rhythm (general theory); original implementation"},
        {"rg_hocket", "Rhythm: run-length hocket",
         "A stepwise line split between two registers an octave apart in runs of one to three notes.",
         "Hocket (medieval technique, concept); original implementation"},
        {"rg_hemiola", "Rhythm: hemiola",
         "Two-bar units alternate between the written metre and three equal accented notes across the two bars.",
         "Hemiola (general theory); original implementation"},
        {"rg_cross_rhythm", "Rhythm: cross-rhythm",
         "An upper layer every 3, 5 or 7 pulses runs across bar lines against a lower layer on every beat.",
         "Cross-rhythm (general theory); metrical hierarchy (Longuet-Higgins & Lee 1984); original implementation"},
        {"rg_alternating_density", "Rhythm: alternating density",
         "Sparse bars (two notes) alternate with dense bars (a note on every pulse) with metric accents.",
         "Density contrast (general theory); original implementation"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "rhythm", roles, d.desc, d.prov, id == "rg_hemiola" ? hemiolaParams : params),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV {
                        auto b = build(id, in, rng);
                        if (!b) return b.error();
                        const auto& built = b.value().second;
                        int mid = (in.low + in.high) / 2;
                        V out;
                        for (std::size_t i = 0; i < built.events.size(); ++i) {
                            const auto& e = built.events[i];
                            int p = !built.pitch.empty() ? built.pitch[i]
                                    : e.layer == 0 ? layerPitch(in, e.start, mid - 12, mid - 1, mid - 7)
                                                   : layerPitch(in, e.start, mid, mid + 11, mid + 5);
                            out.push_back({0, e.start, e.duration, p, kVelocity[e.accent]});
                        }
                        std::stable_sort(out.begin(), out.end(), [&](const Note& a, const Note& c) { return a.start != c.start ? a.start < c.start : a.pitch < c.pitch; });
                        return out;
                    });
    }
}

}  // namespace mg::gen::rgram
