// MG-241 stochastic phrase strategies (see stochastic_phrases.h). Original implementation and original fixtures.
#include "midigenesis/generators/stochastic_phrases.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <numeric>

#include "../strategy_support.h"

namespace mg::gen::sph {

namespace {
using Row = std::vector<int>;
using Mask = std::vector<std::vector<bool>>;
}  // namespace

int sampleWeighted(const Row& w, RandomStream& rng) {
    long long total = std::accumulate(w.begin(), w.end(), 0LL);
    long long x = static_cast<long long>(rng.below(static_cast<std::uint64_t>(total)));
    for (std::size_t i = 0; i < w.size(); ++i) {
        if (x < w[i]) return static_cast<int>(i);
        x -= w[i];
    }
    return static_cast<int>(w.size()) - 1;
}

SuccessorModel stepModel(int states) {
    SuccessorModel m{states, std::vector<Row>(static_cast<std::size_t>(states))};
    for (int i = 0; i < states; ++i)
        for (int d : {-2, -1, 1, 2})
            if (i + d >= 0 && i + d < states) m.next[static_cast<std::size_t>(i)].push_back(i + d);
    return m;
}

Mask backwardFeasible(const SuccessorModel& m, const Mask& allowed, const std::vector<bool>& target) {
    std::size_t K = allowed.size(), S = static_cast<std::size_t>(m.states);
    Mask f(K, std::vector<bool>(S, false));
    if (K == 0) return f;
    for (std::size_t s = 0; s < S; ++s) f[K - 1][s] = allowed[K - 1][s] && target[s];
    for (std::size_t k = K - 1; k-- > 0;)
        for (std::size_t s = 0; s < S; ++s) {
            if (!allowed[k][s]) continue;
            for (int n : m.next[s]) if (f[k + 1][static_cast<std::size_t>(n)]) { f[k][s] = true; break; }
        }
    return f;
}

Result<Row> sampleConstrained(const SuccessorModel& m, const Mask& allowed, const std::vector<bool>& target, int start, RandomStream& rng) {
    using R = Result<Row>;
    if (allowed.empty() || start < 0 || start >= m.states) return R::fail("stochastic.infeasible", "no steps or start outside the model");
    auto f = backwardFeasible(m, allowed, target);
    if (!f[0][static_cast<std::size_t>(start)]) return R::fail("stochastic.infeasible", "the constraints cannot be met from the start state");
    Row path = {start};
    for (std::size_t k = 1; k < allowed.size(); ++k) {
        Row cands;
        for (int n : m.next[static_cast<std::size_t>(path.back())]) if (f[k][static_cast<std::size_t>(n)]) cands.push_back(n);
        path.push_back(cands[static_cast<std::size_t>(rng.below(static_cast<std::uint64_t>(cands.size())))]);  // non-empty by feasibility
    }
    return path;
}

const std::vector<Row>& renewalDistributions() {
    static const std::vector<Row> d = {{4, 3, 2, 1}, {1, 4, 1, 2}, {0, 3, 3, 2}};
    return d;
}

Row correlatedWalk(int states, int start, int dir, int steps, RandomStream& rng) {
    Row v = {start};
    int x = start;
    for (int k = 0; k < steps; ++k) {
        if (rng.below(kPersistDen) >= static_cast<std::uint64_t>(kPersistNum)) dir = -dir;
        if (x + dir < 0 || x + dir >= states) dir = -dir;  // forced reflection at the boundary
        x += dir;
        v.push_back(x);
    }
    return v;
}

std::string sampleGrammar(char symbol, RandomStream& rng) {
    if (symbol == 'R') return sampleWeighted({1, 1}, rng) == 0 ? "ud" : "rr";
    if (sampleWeighted({3, 1}, rng) == 1) return "uddu";  // S -> C
    std::string a = sampleWeighted({2, 1}, rng) == 0 ? "uu" : "ur";
    std::string b = sampleWeighted({2, 1}, rng) == 0 ? "dd" : "rd";
    return a + b;  // S -> A B
}

const Row& chordToneDurations() { static const Row d = {2, 3, 4}; return d; }
const Row& chordToneDurationWeights() { static const Row w = {3, 1, 2}; return w; }

// ---------------- strategies ----------------
namespace {
using namespace mg::gen::detail;
using Notes = std::vector<Note>;
using RV = Result<Notes>;

struct Grid {
    const StrategyInput& in;
    Tick h = 0, t0 = 0, t1 = 0;
    int N = 0, steps = 0;
    Row sp;
    Tick at(int k) const { return t0 + k * h; }
    Tick barEnd(Tick t) const { int b = in.ctx.timeMap.tickToBar(t).bar; return in.ctx.barTick(b + 1); }
};
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
Note mk(Tick t, Tick d, int p, int v) { return {0, t, d, p, std::clamp(v, 1, 127)}; }
int P(const Grid& g) { return static_cast<int>(g.sp.size()); }
int pitch(const Grid& g, int i) { return g.sp[static_cast<std::size_t>(i)]; }
bool isChordTone(const Grid& g, Tick t, int i) { return hasPc(chordPcs(g.in, t), pitch(g, i)); }
// Index of the chord tone at t nearest the middle of the register (ties: lower).
int middleChordTone(const Grid& g, Tick t) {
    int best = -1;
    for (int i = 0; i < P(g); ++i)
        if (isChordTone(g, t, i) && (best < 0 || std::abs(i - P(g) / 2) < std::abs(best - P(g) / 2))) best = i;
    return best;
}

// Steps of 1 or 2 scale positions; chord tones on downbeats; the last note is a tonic.
RV constrainedFirstOrder(const Grid& g, RandomStream& rng) {
    Mask allowed(static_cast<std::size_t>(g.steps), std::vector<bool>(static_cast<std::size_t>(P(g)), true));
    for (int k = 0; k < g.steps; k += g.N)
        for (int i = 0; i < P(g); ++i) allowed[static_cast<std::size_t>(k)][static_cast<std::size_t>(i)] = isChordTone(g, g.at(k), i);
    std::vector<bool> target(static_cast<std::size_t>(P(g)));
    for (int i = 0; i < P(g); ++i) target[static_cast<std::size_t>(i)] = theory::pc(pitch(g, i)) == theory::pc(g.in.ctx.key.tonic);
    int start = middleChordTone(g, g.t0);
    if (start < 0) return RV::fail("stochastic.infeasible", "no chord tone in the register at the start");
    auto path = sampleConstrained(stepModel(P(g)), allowed, target, start, rng);
    if (!path) return path.error();
    Notes out;
    for (int k = 0; k < g.steps; ++k) out.push_back(mk(g.at(k), g.h, pitch(g, path.value()[static_cast<std::size_t>(k)]), k % g.N == 0 ? 92 : 78));
    return out;
}

// Renewal rhythm: i.i.d. inter-onset intervals from one seeded fixture distribution; legato; chord-tone cycle.
RV renewalRhythm(const Grid& g, RandomStream& rng) {
    const Row& w = renewalDistributions()[static_cast<std::size_t>(pick(rng, renewalDistributions().size()))];
    Notes out;
    int idx = 0;
    for (Tick t = g.t0; t < g.t1; ++idx) {  // every interval is at least one half beat: at most g.steps notes
        Tick ioi = (1 + sampleWeighted(w, rng)) * g.h;
        Tick d = std::min(ioi, g.t1 - t);
        std::vector<int> ct;
        for (int i = 0; i < P(g); ++i) if (isChordTone(g, t, i)) ct.push_back(pitch(g, i));
        out.push_back(mk(t, d, ct[static_cast<std::size_t>(idx) % ct.size()], (t - g.t0) % (2 * g.h) == 0 ? 90 : 76));
        t += ioi;
    }
    return out;
}

// Correlated (persistent) walk in single scale steps.
RV correlatedWalkLine(const Grid& g, RandomStream& rng) {
    int start = pick(rng, static_cast<std::size_t>(P(g)));
    int dir = rng.chance(0.5) ? 1 : -1;
    auto w = correlatedWalk(P(g), start, dir, g.steps - 1, rng);
    Notes out;
    for (int k = 0; k < g.steps; ++k) out.push_back(mk(g.at(k), g.h, pitch(g, w[static_cast<std::size_t>(k)]), k % g.N == 0 ? 90 : 78));
    return out;
}

// Each bar: S derivations (4 notes each) and an R derivation for a remaining pair, applied from the anchor.
RV weightedGrammar(const Grid& g, RandomStream& rng) {
    if (P(g) < 8) return RV::fail("stochastic.infeasible", "the grammar phrase needs at least eight scale pitches in the register");
    int anchor = std::clamp(P(g) / 2, 3, P(g) - 5);
    Notes out;
    for (int b = 0; b < g.in.bars; ++b) {
        std::string tokens;
        for (int s = 0; s < g.N / 4; ++s) tokens += sampleGrammar('S', rng);
        if (g.N % 4 >= 2) tokens += sampleGrammar('R', rng);
        int i = anchor;
        for (std::size_t k = 0; k < tokens.size(); ++k) {
            i += tokens[k] == 'u' ? 1 : (tokens[k] == 'd' ? -1 : 0);
            // MG-3612: unbalanced S cells (uu+rd, ur+dd) drift one step each; long bars (12/8, 9/8) left the scale
            // range. Holding the edge only changes lines that read past the array before.
            i = std::clamp(i, 0, P(g) - 1);
            out.push_back(mk(g.at(b * g.N + static_cast<int>(k)), g.h, pitch(g, i), k % 4 == 0 ? 90 : 78));
        }
    }
    return out;
}

// Chord tones last 2, 3 or 4 half beats (weights 3, 1, 2; cut at bar lines); a non-chord tone lasts one half beat,
// is approached and left by step and resolves to a chord tone.
RV durationConditioned(const Grid& g, RandomStream& rng) {
    int cur = middleChordTone(g, g.t0);
    if (cur < 0) return RV::fail("stochastic.infeasible", "no chord tone in the register at the start");
    Notes out;
    Tick t = g.t0;
    for (int guard = 0; t < g.t1 && guard < g.steps; ++guard) {  // every note advances t by at least one half beat
        Tick d = chordToneDurations()[static_cast<std::size_t>(sampleWeighted(chordToneDurationWeights(), rng))] * g.h;
        Tick e = std::min({t + d, g.barEnd(t), g.t1});
        out.push_back(mk(t, e - t, pitch(g, cur), 88));
        t = e;
        if (t >= g.t1) break;
        Row ncts;  // step neighbours that are non-chord tones now and can resolve by step to a chord tone after h
        if (t + g.h < g.t1 && rng.below(3) == 0)
            for (int n : {cur - 1, cur + 1}) {
                if (n < 0 || n >= P(g) || isChordTone(g, t, n)) continue;
                for (int r : {n - 1, n + 1})
                    if (r >= 0 && r < P(g) && isChordTone(g, t + g.h, r)) { ncts.push_back(n); break; }
            }
        if (!ncts.empty()) {
            int n = ncts[static_cast<std::size_t>(pick(rng, ncts.size()))];
            out.push_back(mk(t, g.h, pitch(g, n), 70));
            t += g.h;
            Row res;
            for (int r : {n - 1, n + 1}) if (r >= 0 && r < P(g) && isChordTone(g, t, r)) res.push_back(r);
            cur = res[static_cast<std::size_t>(pick(rng, res.size()))];
            continue;
        }
        Row next;  // another chord tone within four scale positions
        for (int i = std::max(0, cur - 4); i <= std::min(P(g) - 1, cur + 4); ++i) if (i != cur && isChordTone(g, t, i)) next.push_back(i);
        if (next.empty()) return RV::fail("stochastic.infeasible", "no chord tone within four scale positions");
        cur = next[static_cast<std::size_t>(pick(rng, next.size()))];
    }
    return out;
}

using Fn = RV (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"sp_constrained_first_order", constrainedFirstOrder}, {"sp_renewal_rhythm", renewalRhythm},
        {"sp_correlated_walk", correlatedWalkLine},            {"sp_weighted_grammar", weightedGrammar},
        {"sp_duration_conditioned", durationConditioned},
    };
    return m;
}
}  // namespace

RV stochasticPhraseStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("stochastic.unknown_strategy", "no stochastic phrase strategy '" + id + "'");
    if (in.bars < kMinBars) return RV::fail("stochastic.infeasible", "stochastic phrase strategies need at least two bars");
    if (in.high - in.low < kMinSpan) return RV::fail("stochastic.infeasible", "stochastic phrase strategies need a register of at least 12 semitones");
    Grid g{in};
    g.h = in.ctx.timeMap.ticksPerBeat(in.startBar) / 2;
    g.t0 = spanStart(in);
    g.t1 = spanEnd(in);
    if ((g.t1 - g.t0) / g.h > kMaxSteps) return RV::fail("stochastic.budget", "stochastic phrase strategies render at most 8192 half-beat steps");
    g.N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - g.t0) / g.h);
    g.steps = static_cast<int>((g.t1 - g.t0) / g.h);
    g.sp = scalePitches(in);
    auto r = it->second(g, rng);
    if (!r) return r;
    Notes out = std::move(r.value());
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

void registerStochasticPhraseStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; const char* desc; const char* src; };
    const Def defs[] = {
        {"sp_constrained_first_order", "Constrained first-order line",
         "Steps of one or two scale positions sampled forward among successors that can still meet the constraints (chord tones on downbeats, tonic at the end).",
         "constrained sampling with backward reachability over an unweighted successor relation (no transition matrices)"},
        {"sp_renewal_rhythm", "Renewal rhythm",
         "Independent inter-onset intervals of one to four half beats from a fixed distribution, legato, cycling through chord tones.",
         "discrete renewal process (Smith 1958)"},
        {"sp_correlated_walk", "Correlated walk",
         "Single scale steps that keep their direction with probability 3/4 and reflect at the register edges.",
         "correlated random walk (Goldstein 1951)"},
        {"sp_weighted_grammar", "Weighted grammar phrase",
         "Each bar is derived from a small weighted grammar of rising and falling step cells around a fixed anchor.",
         "probabilistic context-free grammar (Booth and Thompson 1973), original rules"},
        {"sp_duration_conditioned", "Duration-conditioned line",
         "Chord tones last two to four half beats; short non-chord tones are approached and left by step.",
         "explicit-duration (semi-Markov) state durations (Yu 2010), original fixture"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "stochastic", {TrackRole::Lead}, d.desc, std::string(d.src) + "; original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return stochasticPhraseStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::sph
