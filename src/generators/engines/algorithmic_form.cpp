// MG-244 algorithmic form strategies (see algorithmic_form.h). Original implementation; themes are seeded and original.
#include "midigenesis/generators/algorithmic_form.h"

#include <algorithm>
#include <cstdint>
#include <map>

#include "../strategy_support.h"

namespace mg::gen::af {

int bandBase(int scalePositions) { return std::max(0, (scalePositions - 8) / 2); }

Line transpose(const Line& l, int k) {
    Line r = l;
    for (auto& e : r) e.rank += k;
    return r;
}
Line invert(const Line& l, int b0) {
    Line r = l;
    for (auto& e : r) e.rank = 2 * b0 + 3 - e.rank;
    return r;
}
Line retrograde(const Line& l) {
    Line r;
    int slot = 0;
    for (auto it = l.rbegin(); it != l.rend(); ++it) { r.push_back({slot, it->len, it->rank}); slot += it->len; }
    return r;
}
Line ornament(const Line& l) {
    Line r;
    for (const auto& e : l) {
        if (e.len >= 2) { r.push_back({e.slot, 1, e.rank + 1}); r.push_back({e.slot + 1, e.len - 1, e.rank}); }
        else r.push_back(e);
    }
    return r;
}
Line firstHalfTwice(const Line& l, int n) {
    int half = n / 2;
    Line frag;
    for (const auto& e : l)
        if (e.slot < half) frag.push_back({e.slot, std::min(e.len, half - e.slot), e.rank});
    Line r = frag;
    for (const auto& e : frag) r.push_back({e.slot + half, e.len, e.rank});
    return r;
}
Line divide(const Line& l, int level) {
    Line r;
    for (const auto& e : l) {
        int m = std::min(e.len, level + 1);
        for (int i = 0; i < m; ++i) r.push_back({e.slot + i, i + 1 < m ? 1 : e.len - (m - 1), e.rank + (i % 2)});
    }
    return r;
}

namespace {
int passacagliaCount(int i, int bars, int n) { return i == bars - 1 ? 1 : std::min(n, i + 1); }
int groundLevel(int i, int bars) { return i == bars - 1 ? 0 : std::min(i, 3); }
}  // namespace

std::string formPlan(const std::string& id, int bars) {
    std::string p;
    for (int i = 0; i < bars; ++i) {
        if (id == "af_rondo") p += (i % 2 == 0 || i == bars - 1) ? 'A' : (((i - 1) / 2) % 2 == 0 ? 'B' : 'C');
        else if (id == "af_variation_set") p += (i == 0 || i == bars - 1) ? 'T' : static_cast<char>('1' + (i - 1) % 4);
        else if (id == "af_arch") p += static_cast<char>('A' + std::min(i, bars - 1 - i) % 26);
        else if (id == "af_sonata") p += i == 0 || i == bars - 2 ? 'P' : (i == 1 ? 'S' : (i == bars - 1 ? 't' : 'D'));
        else if (id == "af_passacaglia") p += static_cast<char>('a' + std::min(passacagliaCount(i, bars, 26), 26) - 1);
        else if (id == "af_ground_bass") p += static_cast<char>('0' + groundLevel(i, bars));
    }
    return p;
}

// ---------------- strategies ----------------
namespace {
using namespace mg::gen::detail;
using Notes = std::vector<Note>;
using RV = Result<Notes>;

struct Grid {
    const StrategyInput& in;
    Tick h = 0;
    int N = 0, P = 0, b0 = 0;
    std::vector<int> sp;
    Tick bar(int b) const { return in.ctx.barTick(in.startBar + b); }
};
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }

// Seeded one-bar line: lengths in [minLen, maxLen] that never leave a remainder shorter than minLen (the whole
// remainder is taken when nothing else fits), ranks in [lo, lo + width - 1].
Line makeLine(RandomStream& rng, int n, int lo, int width, int minLen, int maxLen) {
    Line l;
    for (int slot = 0; slot < n;) {
        int rest = n - slot;
        std::vector<int> cands;
        for (int len = minLen; len <= std::min(maxLen, rest); ++len)
            if (rest - len == 0 || rest - len >= minLen) cands.push_back(len);
        int len = cands.empty() ? rest : cands[static_cast<std::size_t>(pick(rng, cands.size()))];
        l.push_back({slot, len, lo + pick(rng, static_cast<std::size_t>(width))});
        slot += len;
    }
    return l;
}
void emit(const Grid& g, Notes& out, int b, const Line& l, int vFirst, int vRest) {
    for (std::size_t i = 0; i < l.size(); ++i)
        out.push_back({0, g.bar(b) + l[i].slot * g.h, l[i].len * g.h, g.sp[static_cast<std::size_t>(l[i].rank)], i == 0 ? vFirst : vRest});
}

RV rondo(const Grid& g, RandomStream& rng) {
    Line a = makeLine(rng, g.N, g.b0, 4, 1, 3), b = makeLine(rng, g.N, g.b0 + 4, 4, 1, 3), c = makeLine(rng, g.N, g.b0 + 4, 4, 1, 3);
    auto plan = formPlan("af_rondo", g.in.bars);
    Notes out;
    for (int i = 0; i < g.in.bars; ++i) {
        char s = plan[static_cast<std::size_t>(i)];
        emit(g, out, i, s == 'A' ? a : (s == 'B' ? b : c), s == 'A' ? 92 : 84, s == 'A' ? 78 : 70);
    }
    return out;
}

RV variationSet(const Grid& g, RandomStream& rng) {
    Line t = makeLine(rng, g.N, g.b0, 4, 1, 3);
    const Line v[4] = {invert(t, g.b0), retrograde(t), transpose(t, 4), ornament(t)};
    auto plan = formPlan("af_variation_set", g.in.bars);
    Notes out;
    for (int i = 0; i < g.in.bars; ++i) {
        char s = plan[static_cast<std::size_t>(i)];
        emit(g, out, i, s == 'T' ? t : v[s - '1'], 90, 76);
    }
    return out;
}

RV arch(const Grid& g, RandomStream& rng) {
    int sections = (g.in.bars + 1) / 2;
    std::vector<Line> sec = {makeLine(rng, g.N, g.b0, 4, 1, 3)};
    for (int s = 1; s < sections; ++s) sec.push_back(makeLine(rng, g.N, g.b0 + 4, 4, 1, 3));
    Notes out;
    for (int i = 0; i < g.in.bars; ++i) emit(g, out, i, sec[static_cast<std::size_t>(std::min(i, g.in.bars - 1 - i))], 88, 74);
    return out;
}

RV sonata(const Grid& g, RandomStream& rng) {
    Line p = makeLine(rng, g.N, g.b0, 4, 1, 3), s = makeLine(rng, g.N, g.b0, 4, 2, 4);
    Line frag = firstHalfTwice(p, g.N);
    int K = g.in.bars;
    Notes out;
    for (int i = 0; i < K; ++i) {
        if (i == 0 || i == K - 2) emit(g, out, i, p, 92, 78);
        else if (i == 1) emit(g, out, i, transpose(s, 4), 86, 74);
        else if (i == K - 1) emit(g, out, i, s, 86, 74);
        else emit(g, out, i, transpose(frag, 4 - (i - 2) % 4), 80, 70);
    }
    return out;
}

RV passacaglia(const Grid& g, RandomStream& rng) {
    Line ground = makeLine(rng, g.N, 0, 3, 2, 4);
    int K = g.in.bars;
    std::vector<Line> upper;
    Notes out;
    for (int i = 0; i < K; ++i) {
        emit(g, out, i, ground, 80, 80);
        if (i == K - 1) { emit(g, out, i, upper[0], 90, 90); break; }
        int c = passacagliaCount(i, K, g.N);
        Line u;
        for (int j = 0; j < c; ++j) {
            int s0 = (j * g.N) / c, s1 = ((j + 1) * g.N) / c;
            u.push_back({s0, s1 - s0, 4 + pick(rng, static_cast<std::size_t>(g.P - 4))});
        }
        upper.push_back(u);
        emit(g, out, i, u, 90, 90);
    }
    return out;
}

RV groundBass(const Grid& g, RandomStream& rng) {
    Line ground = makeLine(rng, g.N, g.b0, 4, 2, 4);
    Notes out;
    for (int i = 0; i < g.in.bars; ++i) emit(g, out, i, divide(ground, groundLevel(i, g.in.bars)), 90, 72);
    return out;
}

using Fn = RV (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"af_rondo", rondo},   {"af_variation_set", variationSet}, {"af_arch", arch},
        {"af_sonata", sonata}, {"af_passacaglia", passacaglia},    {"af_ground_bass", groundBass},
    };
    return m;
}
}  // namespace

RV algorithmicFormStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("form.unknown_strategy", "no algorithmic form strategy '" + id + "'");
    if (in.bars < kMinBars) return RV::fail("form.infeasible", "algorithmic form strategies need at least five bars");
    if (in.high - in.low < kMinSpan) return RV::fail("form.infeasible", "algorithmic form strategies need a register of at least 12 semitones");
    Grid g{in};
    g.h = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2;
    Tick t0 = spanStart(in), t1 = spanEnd(in);
    if ((t1 - t0) / g.h > kMaxSteps) return RV::fail("form.budget", "algorithmic form strategies render at most 8192 half-beat steps");
    g.N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - t0) / g.h);
    g.sp = scalePitches(in);
    g.P = static_cast<int>(g.sp.size());
    if (g.P < kMinPositions) return RV::fail("form.infeasible", "algorithmic form strategies need at least eight scale pitches in the register");
    g.b0 = bandBase(g.P);
    auto r = it->second(g, rng);
    if (!r) return r;
    Notes out = std::move(r.value());
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerAlgorithmicFormStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; TrackRole role; const char* desc; const char* src; };
    const Def defs[] = {
        {"af_rondo", "Rondo", TrackRole::Lead,
         "A one-bar refrain returns every other bar and at the end; two contrasting episodes in a higher band alternate between its returns.",
         "rondo form (refrain and episodes)"},
        {"af_variation_set", "Variation set", TrackRole::Lead,
         "A one-bar theme, then exact variations (inversion, retrograde, transposition, ornamentation) in turn, and the theme again at the end.",
         "theme and variations"},
        {"af_arch", "Arch form", TrackRole::Lead,
         "Sections mirror around the centre (A B C ... C B A): each bar equals its mirror bar.",
         "arch form (palindromic section order)"},
        {"af_sonata", "Sonata-inspired form", TrackRole::Lead,
         "Exposition (theme, second theme four steps higher), development (sequenced fragments of the theme), recapitulation (both themes at home).",
         "sonata-inspired exposition / development / recapitulation (cf. Caplin 1998), simplified"},
        {"af_passacaglia", "Passacaglia", TrackRole::Lead,
         "A one-bar ground repeats in the low register while an upper voice gains one note per bar; the opening upper voice returns at the end.",
         "passacaglia over a ground"},
        {"af_ground_bass", "Ground bass development", TrackRole::Bass,
         "A one-bar ground whose notes are divided progressively (neighbour figures) while every ground onset is kept; the plain ground returns at the end.",
         "ground bass with progressive division"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "form", {d.role}, d.desc, std::string(d.src) + "; original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return algorithmicFormStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::af
