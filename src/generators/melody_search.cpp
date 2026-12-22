// MG-222 constrained melody search: problem model, feasibility oracle, six bounded solvers and seven catalog
// strategies. Original implementation of textbook techniques (see melody_search.h for provenance).
#include "midigenesis/generators/melody_search.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>

#include "strategy_support.h"

namespace mg::gen::search {

namespace {
using Line = std::vector<int>;
using RL = Result<Line>;

RL infeasible(const std::string& what) { return RL::fail("search.infeasible", "no melody satisfies the constraints: " + what); }

// ok[i][j]: a satisfying completion exists from slot i holding allowed[j] (backward arc consistency).
std::vector<std::vector<char>> backwardReach(const MelodyProblem& p) {
    std::size_t n = p.cells.size();
    std::vector<std::vector<char>> ok(n);
    for (std::size_t i = n; i-- > 0;) {
        const auto& a = p.cells[i].allowed;
        ok[i].assign(a.size(), 0);
        for (std::size_t j = 0; j < a.size(); ++j) {
            if (i + 1 == n) { ok[i][j] = 1; continue; }
            const auto& b = p.cells[i + 1].allowed;
            for (std::size_t k = 0; k < b.size() && !ok[i][j]; ++k) ok[i][j] = ok[i + 1][k] && transitionOk(p, i, a[j], b[k]);
        }
    }
    return ok;
}

std::vector<std::vector<long double>> suffixCounts(const MelodyProblem& p) {
    std::size_t n = p.cells.size();
    std::vector<std::vector<long double>> c(n);
    for (std::size_t i = n; i-- > 0;) {
        const auto& a = p.cells[i].allowed;
        c[i].assign(a.size(), 0.0L);
        for (std::size_t j = 0; j < a.size(); ++j) {
            if (i + 1 == n) { c[i][j] = 1.0L; continue; }
            const auto& b = p.cells[i + 1].allowed;
            for (std::size_t k = 0; k < b.size(); ++k) if (transitionOk(p, i, a[j], b[k])) c[i][j] += c[i + 1][k];
        }
    }
    return c;
}

// Index drawn proportionally to weights (weights >= 0, at least one > 0).
std::size_t drawWeighted(const std::vector<long double>& w, RandomStream& rng) {
    long double total = 0;
    for (auto x : w) total += x;
    long double r = static_cast<long double>(rng.uniform()) * total, acc = 0;
    std::size_t last = 0;
    for (std::size_t i = 0; i < w.size(); ++i) {
        if (w[i] <= 0) continue;
        last = i;
        acc += w[i];
        if (r < acc) return i;
    }
    return last;
}

std::size_t drawUniformTrue(const std::vector<char>& flags, RandomStream& rng) {
    std::vector<long double> w(flags.size());
    for (std::size_t i = 0; i < flags.size(); ++i) w[i] = flags[i] ? 1.0L : 0.0L;
    return drawWeighted(w, rng);
}
}  // namespace

Status validate(const MelodyProblem& p) {
    if (p.cells.empty()) return Status::fail("search.invalid", "problem has no cells");
    if (p.maxLeap < 0) return Status::fail("search.invalid", "negative leap limit");
    for (const auto& s : p.cells) if (s.duration <= 0) return Status::fail("search.invalid", "slot with non-positive duration");
    return okStatus();
}

bool transitionOk(const MelodyProblem& p, std::size_t i, int a, int b) {
    int d = std::abs(b - a);
    if (d > p.maxLeap) return false;
    if (!p.allowRepeats && d == 0) return false;
    if ((p.cells[i].stepOut || p.cells[i + 1].stepIn) && d > kStepLimit) return false;
    return true;
}

bool satisfies(const MelodyProblem& p, const std::vector<int>& v) {
    if (!validate(p) || v.size() != p.cells.size()) return false;
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& a = p.cells[i].allowed;
        if (std::find(a.begin(), a.end(), v[i]) == a.end()) return false;
        if (i > 0 && !transitionOk(p, i - 1, v[i - 1], v[i])) return false;
    }
    return true;
}

bool feasible(const MelodyProblem& p) {
    if (!validate(p)) return false;
    auto ok = backwardReach(p);
    return std::any_of(ok[0].begin(), ok[0].end(), [](char c) { return c != 0; });
}

long double countSolutions(const MelodyProblem& p) {
    if (!validate(p)) return 0.0L;
    auto c = suffixCounts(p);
    long double t = 0;
    for (auto x : c[0]) t += x;
    return t;
}

// ---------------- bounded dynamic programming ----------------
RL solveMinCost(const MelodyProblem& p, RandomStream& rng, double noise) {
    if (auto st = validate(p); !st) return st.error();
    std::size_t n = p.cells.size();
    noise = std::clamp(noise, 0.0, 4.0);
    std::vector<std::vector<double>> jitter(n);
    for (std::size_t i = 0; i < n; ++i) {
        jitter[i].resize(p.cells[i].allowed.size());
        for (auto& x : jitter[i]) x = noise > 0 ? noise * rng.uniform() : 0.0;
    }
    const double inf = std::numeric_limits<double>::infinity();
    std::vector<std::vector<double>> cost(n);
    std::vector<std::vector<std::size_t>> next(n);
    for (std::size_t i = n; i-- > 0;) {
        const auto& a = p.cells[i].allowed;
        cost[i].assign(a.size(), inf);
        next[i].assign(a.size(), 0);
        for (std::size_t j = 0; j < a.size(); ++j) {
            if (i + 1 == n) { cost[i][j] = jitter[i][j]; continue; }
            const auto& b = p.cells[i + 1].allowed;
            for (std::size_t k = 0; k < b.size(); ++k) {
                if (cost[i + 1][k] == inf || !transitionOk(p, i, a[j], b[k])) continue;
                double c = jitter[i][j] + std::abs(b[k] - a[j]) + cost[i + 1][k];
                // MG-2121 tie-break: on an exactly equal cost the lower next pitch wins (values, not list order).
                if (c < cost[i][j] || (c == cost[i][j] && b[k] < b[next[i][j]])) { cost[i][j] = c; next[i][j] = k; }
            }
        }
    }
    std::size_t best = 0;
    const auto& first = p.cells[0].allowed;
    for (std::size_t j = 0; j < cost[0].size(); ++j)
        if (cost[0][j] < cost[0][best] || (cost[0][j] == cost[0][best] && first[j] < first[best])) best = j;  // MG-2121: lower start on a tie
    if (cost[0].empty() || cost[0][best] == inf) return infeasible("dynamic programming found no path");
    Line out;
    for (std::size_t i = 0, j = best; i < n; ++i) { out.push_back(p.cells[i].allowed[j]); j = next[i][j]; }
    return out;
}

// ---------------- forward checking ----------------
namespace {
struct FcState {
    const MelodyProblem& p;
    const ForwardCheckOptions& o;
    const std::vector<std::vector<char>>& ok;
    std::vector<std::size_t> phraseOf;  // slot -> phrase index
    std::vector<std::size_t> phraseBegin, phraseEnd;
};

bool leapIn(const Line& v, std::size_t from, std::size_t to, int thr) {
    for (std::size_t i = from + 1; i < to && i < v.size(); ++i) if (std::abs(v[i] - v[i - 1]) >= thr) return true;
    return false;
}

// Candidate check for slot i given the assigned prefix v[0..i-1] (pairwise + history rules + reachability).
bool admissible(const FcState& s, const Line& v, std::size_t i, std::size_t j) {
    const auto& p = s.p;
    int x = p.cells[i].allowed[j];
    if (!s.ok[i][j]) return false;
    if (i == 0) return true;
    int prev = v[i - 1], iv = x - prev;
    if (!transitionOk(p, i - 1, prev, x)) return false;
    int thr = std::max(1, s.o.leapThreshold);
    if (i >= 2) {
        int piv = prev - v[i - 2];
        if (std::abs(piv) >= thr && !(std::abs(iv) >= 1 && std::abs(iv) <= kStepLimit && (iv > 0) != (piv > 0))) return false;
    }
    int reps = std::max(1, s.o.maxRepeats);
    if (i >= static_cast<std::size_t>(reps)) {
        bool all = true;
        for (int k = 1; k <= reps && all; ++k) all = v[i - static_cast<std::size_t>(k)] == x;
        if (all) return false;
    }
    if (i + 1 == p.cells.size() && std::abs(iv) >= thr) return false;  // a final leap cannot be filled
    if (s.o.requireLeapPerPhrase) {
        std::size_t ph = s.phraseOf[i], b = s.phraseBegin[ph], e = s.phraseEnd[ph];
        if (e - b >= 4 && i + 1 == e && i > b && !leapIn(v, b, i, thr) && std::abs(iv) < thr) return false;
    }
    return true;
}
}  // namespace

bool satisfiesHistory(const MelodyProblem& p, const ForwardCheckOptions& o, const std::vector<int>& v) {
    if (!satisfies(p, v)) return false;
    auto ok = backwardReach(p);
    FcState s{p, o, ok, {}, {}, {}};
    std::vector<std::size_t> starts = o.phraseStarts;
    starts.push_back(0);
    std::sort(starts.begin(), starts.end());
    starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
    s.phraseOf.assign(p.cells.size(), 0);
    for (std::size_t k = 0; k < starts.size() && starts[k] < p.cells.size(); ++k) {
        s.phraseBegin.push_back(starts[k]);
        s.phraseEnd.push_back(k + 1 < starts.size() ? std::min(starts[k + 1], p.cells.size()) : p.cells.size());
        for (std::size_t i = starts[k]; i < s.phraseEnd.back(); ++i) s.phraseOf[i] = k;
    }
    Line prefix;
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& a = p.cells[i].allowed;
        std::size_t j = static_cast<std::size_t>(std::find(a.begin(), a.end(), v[i]) - a.begin());
        if (!admissible(s, prefix, i, j)) return false;
        prefix.push_back(v[i]);
    }
    return true;
}

RL solveForwardChecking(const MelodyProblem& p, const ForwardCheckOptions& o, RandomStream& rng) {
    if (auto st = validate(p); !st) return st.error();
    auto ok = backwardReach(p);
    FcState s{p, o, ok, {}, {}, {}};
    std::vector<std::size_t> starts = o.phraseStarts;
    starts.push_back(0);
    std::sort(starts.begin(), starts.end());
    starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
    std::size_t n = p.cells.size();
    s.phraseOf.assign(n, 0);
    for (std::size_t k = 0; k < starts.size() && starts[k] < n; ++k) {
        s.phraseBegin.push_back(starts[k]);
        s.phraseEnd.push_back(k + 1 < starts.size() ? std::min(starts[k + 1], n) : n);
        for (std::size_t i = starts[k]; i < s.phraseEnd.back(); ++i) s.phraseOf[i] = k;
    }
    std::size_t budget = std::min(std::max<std::size_t>(o.nodeBudget, 1), kMaxNodes), nodes = 0;
    // Seeded value ordering: prefer small intervals, randomised.
    auto order = [&](const Line& v, std::size_t i) {
        std::vector<std::pair<double, std::size_t>> keyed;
        for (std::size_t j = 0; j < p.cells[i].allowed.size(); ++j) {
            if (!admissible(s, v, i, j)) continue;
            double d = i == 0 ? 0.0 : std::abs(p.cells[i].allowed[j] - v[i - 1]);
            keyed.push_back({d + 3.0 * rng.uniform(), j});
        }
        std::stable_sort(keyed.begin(), keyed.end());
        std::vector<std::size_t> out;
        for (auto& k : keyed) out.push_back(k.second);
        return out;
    };
    // Forward check: after assigning slot i, slot i + 1 must keep a non-empty admissible domain.
    auto futureOk = [&](const Line& v, std::size_t i) {
        if (i + 1 >= n) return true;
        for (std::size_t j = 0; j < p.cells[i + 1].allowed.size(); ++j) if (admissible(s, v, i + 1, j)) return true;
        return false;
    };
    Line v;
    std::vector<std::vector<std::size_t>> domains = {order(v, 0)};
    std::vector<std::size_t> pos = {0};
    while (!domains.empty()) {
        std::size_t i = domains.size() - 1;
        if (pos[i] >= domains[i].size()) {  // exhausted: backtrack
            domains.pop_back(); pos.pop_back();
            if (!v.empty()) v.pop_back();
            continue;
        }
        if (++nodes > budget) return RL::fail("search.budget_exhausted", "forward checking exceeded its node budget of " + std::to_string(budget));
        int x = p.cells[i].allowed[domains[i][pos[i]++]];
        if (v.size() > i) v.resize(i);
        v.push_back(x);
        if (!futureOk(v, i)) { v.pop_back(); continue; }
        if (v.size() == n) return v;
        domains.push_back(order(v, i + 1));
        pos.push_back(0);
    }
    return infeasible("forward checking exhausted the search space");
}

// ---------------- bidirectional (meet in the middle) ----------------
RL solveBidirectional(const MelodyProblem& p, RandomStream& rng) {
    if (auto st = validate(p); !st) return st.error();
    std::size_t n = p.cells.size(), m = n / 2;
    auto bwd = backwardReach(p);
    std::vector<std::vector<char>> fwd(n);
    for (std::size_t i = 0; i <= m; ++i) {
        const auto& a = p.cells[i].allowed;
        fwd[i].assign(a.size(), 0);
        for (std::size_t j = 0; j < a.size(); ++j) {
            if (i == 0) { fwd[i][j] = 1; continue; }
            const auto& prev = p.cells[i - 1].allowed;
            for (std::size_t k = 0; k < prev.size() && !fwd[i][j]; ++k) fwd[i][j] = fwd[i - 1][k] && transitionOk(p, i - 1, prev[k], a[j]);
        }
    }
    std::vector<char> meet(p.cells[m].allowed.size());
    bool any = false;
    for (std::size_t j = 0; j < meet.size(); ++j) { meet[j] = fwd[m][j] && bwd[m][j]; any = any || meet[j]; }
    if (!any) return infeasible("forward and backward reachable sets do not meet");
    std::size_t mj = drawUniformTrue(meet, rng);
    // Left half: backward reachability towards the chosen meeting pitch, then a constrained random walk.
    std::vector<std::vector<char>> toMeet(m + 1);
    toMeet[m].assign(p.cells[m].allowed.size(), 0);
    toMeet[m][mj] = 1;
    for (std::size_t i = m; i-- > 0;) {
        const auto& a = p.cells[i].allowed;
        const auto& b = p.cells[i + 1].allowed;
        toMeet[i].assign(a.size(), 0);
        for (std::size_t j = 0; j < a.size(); ++j)
            for (std::size_t k = 0; k < b.size() && !toMeet[i][j]; ++k) toMeet[i][j] = toMeet[i + 1][k] && transitionOk(p, i, a[j], b[k]);
    }
    Line out(n);
    std::size_t j = drawUniformTrue(toMeet[0], rng);
    out[0] = p.cells[0].allowed[j];
    for (std::size_t i = 1; i <= m; ++i) {
        std::vector<char> f(p.cells[i].allowed.size(), 0);
        for (std::size_t k = 0; k < f.size(); ++k) f[k] = toMeet[i][k] && transitionOk(p, i - 1, out[i - 1], p.cells[i].allowed[k]);
        out[i] = p.cells[i].allowed[drawUniformTrue(f, rng)];
    }
    for (std::size_t i = m + 1; i < n; ++i) {  // right half: walk inside the backward-reachable sets
        std::vector<char> f(p.cells[i].allowed.size(), 0);
        for (std::size_t k = 0; k < f.size(); ++k) f[k] = bwd[i][k] && transitionOk(p, i - 1, out[i - 1], p.cells[i].allowed[k]);
        out[i] = p.cells[i].allowed[drawUniformTrue(f, rng)];
    }
    return out;
}

// ---------------- reachability-aware beam search ----------------
RL solveBeam(const MelodyProblem& p, int beamWidth, RandomStream& rng) {
    if (auto st = validate(p); !st) return st.error();
    if (beamWidth < 1 || beamWidth > kMaxBeamWidth) return RL::fail("search.invalid", "beam width outside 1..64");
    auto ok = backwardReach(p);
    struct St { Line seq; double score; };
    std::vector<St> beam = {{{}, 0.0}};
    for (std::size_t i = 0; i < p.cells.size(); ++i) {
        std::vector<St> nx;
        for (const auto& st : beam) {
            for (std::size_t j = 0; j < p.cells[i].allowed.size(); ++j) {
                if (!ok[i][j]) continue;  // never extend into a dead end
                int x = p.cells[i].allowed[j];
                double sc = st.score + 0.3 * rng.uniform();
                if (i > 0) {
                    if (!transitionOk(p, i - 1, st.seq.back(), x)) continue;
                    int d = std::abs(x - st.seq.back());
                    sc -= 0.5 * d + (d == 0 ? 1.0 : 0.0);
                }
                St ns{st.seq, sc};
                ns.seq.push_back(x);
                nx.push_back(std::move(ns));
            }
        }
        if (nx.empty()) return infeasible("beam search found no extension at slot " + std::to_string(i));
        std::stable_sort(nx.begin(), nx.end(), [](const St& a, const St& b) { return a.score > b.score; });
        if (nx.size() > static_cast<std::size_t>(beamWidth)) nx.resize(static_cast<std::size_t>(beamWidth));
        beam = std::move(nx);
    }
    return beam.front().seq;
}

// ---------------- uniform sampling over all satisfying lines ----------------
RL sampleUniform(const MelodyProblem& p, RandomStream& rng) {
    if (auto st = validate(p); !st) return st.error();
    auto c = suffixCounts(p);
    long double total = 0;
    for (auto x : c[0]) total += x;
    if (total <= 0) return infeasible("no satisfying line exists");
    Line out;
    out.push_back(p.cells[0].allowed[drawWeighted(c[0], rng)]);
    for (std::size_t i = 1; i < p.cells.size(); ++i) {
        std::vector<long double> w(p.cells[i].allowed.size(), 0.0L);
        for (std::size_t k = 0; k < w.size(); ++k) if (transitionOk(p, i - 1, out.back(), p.cells[i].allowed[k])) w[k] = c[i][k];
        out.push_back(p.cells[i].allowed[drawWeighted(w, rng)]);
    }
    return out;
}

// ---------------- interval-budget DP (resource dimension) ----------------
RL solveIntervalBudget(const MelodyProblem& p, const std::vector<PhraseBand>& bandsIn, RandomStream& rng) {
    if (auto st = validate(p); !st) return st.error();
    std::size_t n = p.cells.size();
    std::vector<PhraseBand> bands = bandsIn;
    std::sort(bands.begin(), bands.end(), [](const PhraseBand& a, const PhraseBand& b) { return a.start < b.start; });
    if (bands.empty() || bands.front().start != 0) return RL::fail("search.invalid", "interval budget needs a band starting at slot 0");
    for (const auto& b : bands)
        if (b.lo < 0 || b.hi < b.lo || b.hi > kMaxBudget || b.start >= n) return RL::fail("search.invalid", "interval budget band invalid or above 256");
    std::vector<std::size_t> bandOf(n, 0);
    std::vector<char> isStart(n, 0);
    for (std::size_t k = 0; k < bands.size(); ++k) {
        isStart[bands[k].start] = 1;
        for (std::size_t i = bands[k].start; i < n; ++i) bandOf[i] = k;
    }
    // C[i][j][u]: completions from slot i at allowed[j] with u semitones already used in the current phrase.
    std::vector<std::vector<std::vector<long double>>> C(n);
    for (std::size_t i = n; i-- > 0;) {
        const auto& a = p.cells[i].allowed;
        const auto& band = bands[bandOf[i]];
        C[i].assign(a.size(), std::vector<long double>(static_cast<std::size_t>(band.hi) + 1, 0.0L));
        for (std::size_t j = 0; j < a.size(); ++j) {
            for (int u = 0; u <= band.hi; ++u) {
                if (i + 1 == n) { C[i][j][static_cast<std::size_t>(u)] = (u >= band.lo) ? 1.0L : 0.0L; continue; }
                const auto& b = p.cells[i + 1].allowed;
                long double sum = 0;
                for (std::size_t k = 0; k < b.size(); ++k) {
                    if (!transitionOk(p, i, a[j], b[k])) continue;
                    if (isStart[i + 1]) {
                        if (u < band.lo) continue;  // close the phrase inside its band
                        sum += C[i + 1][k][0];
                    } else {
                        int u2 = u + std::abs(b[k] - a[j]);
                        if (u2 <= band.hi) sum += C[i + 1][k][static_cast<std::size_t>(u2)];
                    }
                }
                C[i][j][static_cast<std::size_t>(u)] = sum;
            }
        }
    }
    std::vector<long double> w0(p.cells[0].allowed.size());
    long double total = 0;
    for (std::size_t j = 0; j < w0.size(); ++j) { w0[j] = C[0][j][0]; total += w0[j]; }
    if (total <= 0) return infeasible("no line keeps every phrase inside its motion band");
    Line out;
    std::size_t j = drawWeighted(w0, rng);
    out.push_back(p.cells[0].allowed[j]);
    int u = 0;
    for (std::size_t i = 1; i < n; ++i) {
        std::vector<long double> w(p.cells[i].allowed.size(), 0.0L);
        std::vector<int> nu(w.size(), 0);
        for (std::size_t k = 0; k < w.size(); ++k) {
            int b = p.cells[i].allowed[k];
            if (!transitionOk(p, i - 1, out.back(), b)) continue;
            if (isStart[i]) { if (u >= bands[bandOf[i - 1]].lo) { w[k] = C[i][k][0]; nu[k] = 0; } }
            else {
                int u2 = u + std::abs(b - out.back());
                if (u2 <= bands[bandOf[i]].hi) { w[k] = C[i][k][static_cast<std::size_t>(u2)]; nu[k] = u2; }
            }
        }
        std::size_t k = drawWeighted(w, rng);
        out.push_back(p.cells[i].allowed[k]);
        u = nu[k];
    }
    return out;
}

RL solveIntervalBudget(const MelodyProblem& p, const std::vector<std::size_t>& phraseStarts, int lo, int hi, RandomStream& rng) {
    std::vector<PhraseBand> bands;
    for (auto s : phraseStarts) bands.push_back({s, lo, hi});
    return solveIntervalBudget(p, bands, rng);
}

std::vector<Note> realize(const MelodyProblem& p, const std::vector<int>& v) {
    std::vector<Note> out;
    for (std::size_t i = 0; i < v.size() && i < p.cells.size(); ++i)
        out.push_back({0, p.cells[i].start, p.cells[i].duration, v[i], std::clamp(p.cells[i].velocity, 1, 127)});
    return out;
}

// ======================= catalog strategies =======================
namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using R = Result<V>;

int velocityFor(bool strong) { return strong ? 96 : 82; }

// One slot per beat; strong beats restricted to chord tones; final slot to the tonic.
MelodyProblem gridProblem(const StrategyInput& in, int maxLeap, bool strongChordTones = true, bool endOnTonic = true) {
    MelodyProblem p;
    p.maxLeap = maxLeap;
    auto cands = scalePitches(in);
    auto grid = beatGrid(in);
    for (std::size_t i = 0; i < grid.size(); ++i) {
        SearchSlot s;
        s.start = grid[i].start; s.duration = grid[i].duration; s.velocity = velocityFor(grid[i].strong);
        s.allowed = (strongChordTones && grid[i].strong) ? filterPcs(cands, chordPcs(in, s.start)) : cands;
        if (endOnTonic && i + 1 == grid.size()) s.allowed = withPc(cands, in.ctx.key.tonic);
        p.cells.push_back(std::move(s));
    }
    return p;
}

// Slot index of the first beat of each `phraseBars` group of bars.
std::vector<std::size_t> phraseStartsOf(const StrategyInput& in, const MelodyProblem& p, int phraseBars) {
    std::vector<std::size_t> v;
    int lastPhrase = -1;
    for (std::size_t i = 0; i < p.cells.size(); ++i) {
        int ph = (in.ctx.timeMap.tickToBar(p.cells[i].start).bar - in.startBar) / phraseBars;
        if (ph != lastPhrase) { v.push_back(i); lastPhrase = ph; }
    }
    return v;
}

R toNotes(const MelodyProblem& p, const Result<std::vector<int>>& r) {
    if (!r) return r.error();
    return realize(p, r.value());
}

// search_bidirectional_phrase: fixed opening figure and stepwise close per phrase, middle by meet-in-the-middle.
R bidirectionalPhrases(const StrategyInput& in, RandomStream& rng) {
    int figLen = static_cast<int>(in.param("figure_len"));
    std::vector<int> figure;  // scale-step intervals of the opening figure, chosen once per run
    const int steps[] = {-2, -1, 1, 2, 3};
    for (int k = 1; k < figLen; ++k) figure.push_back(steps[rng.below(5)]);
    auto cands = scalePitches(in);
    auto grid = beatGrid(in);
    V out;
    int prevEnd = -1;
    for (int b = in.startBar; b < in.startBar + in.bars; b += 2) {
        int bEnd = std::min(b + 2, in.startBar + in.bars);
        std::vector<Beat> cells;
        for (const auto& g : grid) if (g.bar >= b && g.bar < bEnd) cells.push_back(g);
        std::size_t n = cells.size();
        std::size_t closeLen = std::min<std::size_t>(2, n);
        std::size_t k = std::min<std::size_t>(static_cast<std::size_t>(figLen), n > closeLen ? n - closeLen : 0);
        int target = prevEnd >= 0 ? prevEnd : (in.low + in.high) / 2;
        auto anchors = byDistance(filterPcs(cands, chordPcs(in, cells.front().start)), target);
        auto tonics = withPc(cands, in.ctx.key.tonic);
        bool done = false;
        for (int anchor : anchors) {
            if (prevEnd >= 0 && std::abs(anchor - prevEnd) > 7) break;
            std::vector<int> fig = {anchor};
            int d = degreeIndex(in, anchor);
            bool figOk = true;
            for (std::size_t q = 1; q < k; ++q) {
                d += figure[q - 1];
                int pch = pitchOfDegree(in, d);
                figOk = figOk && pch >= in.low && pch <= in.high;
                fig.push_back(pch);
            }
            if (!figOk) continue;
            for (int tonic : byDistance(tonics, anchor)) {
                for (int side : {rng.chance(0.5) ? 1 : -1}) {
                    for (int s2 : {side, -side}) {
                        int pen = pitchOfDegree(in, degreeIndex(in, tonic) + s2);
                        if (closeLen == 2 && (pen < in.low || pen > in.high)) continue;
                        MelodyProblem p;
                        p.maxLeap = 7;
                        for (std::size_t i = 0; i < n; ++i) {
                            SearchSlot s;
                            s.start = cells[i].start; s.duration = cells[i].duration; s.velocity = velocityFor(cells[i].strong) + (i < k ? 4 : 0);
                            if (i < k) s.allowed = {fig[i]};
                            else if (i + 1 == n) s.allowed = {tonic};
                            else if (closeLen == 2 && i + 2 == n) s.allowed = {pen};
                            else s.allowed = cells[i].strong ? filterPcs(cands, chordPcs(in, s.start)) : cands;
                            p.cells.push_back(std::move(s));
                        }
                        if (!feasible(p)) continue;
                        auto r = solveBidirectional(p, rng);
                        if (!r) return r.error();
                        auto notes = realize(p, r.value());
                        out.insert(out.end(), notes.begin(), notes.end());
                        prevEnd = r.value().back();
                        done = true;
                        break;
                    }
                    if (done) break;
                }
                if (done) break;
            }
            if (done) break;
        }
        if (!done) return R::fail("search.infeasible", "no melody satisfies the constraints: phrase at bar " + std::to_string(b) + " cannot join its opening figure to a stepwise tonic close");
    }
    return out;
}

// search_cadence_target: odd phrases end on the dominant (half cadence), even and final phrases on the tonic
// approached by step (authentic cadence); the cadence note fills the bar from its last strong beat.
R cadenceTargeted(const StrategyInput& in, RandomStream& rng) {
    int phraseBars = static_cast<int>(in.param("phrase_bars"));
    auto cands = scalePitches(in);
    MelodyProblem p;
    p.maxLeap = 7;
    int phrases = (in.bars + phraseBars - 1) / phraseBars;
    // MG-621: a final one-bar phrase whose only strong beat is beat 1 consists of its cadence note alone; after a half
    // cadence (previous phrase index even) that note cannot be approached by step, so the search had no solution (3/4,
    // phrase_bars 3, 16 bars). Such a bar joins the previous phrase, which becomes the closing authentic phrase. Inputs
    // that were solvable before are never folded, so their output is unchanged.
    const int lastBar = in.startBar + in.bars - 1;
    bool fold = false;
    if (in.bars > phraseBars && in.bars % phraseBars == 1 && (phrases - 2) % 2 == 0) {
        int lastStrongOfLastBar = 0;
        for (int k = 0; k < in.ctx.timeMap.meterAtBar(lastBar).numerator; ++k)
            if (strongBeat(in.ctx.timeMap, lastBar, k)) lastStrongOfLastBar = k;
        fold = lastStrongOfLastBar == 0;
    }
    if (fold) --phrases;
    for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
        int ph = std::min((b - in.startBar) / phraseBars, phrases - 1);
        bool lastBarOfPhrase = (b - in.startBar) % phraseBars == phraseBars - 1 || b + 1 == in.startBar + in.bars;
        if (fold && b == lastBar - 1) lastBarOfPhrase = false;
        auto m = in.ctx.timeMap.meterAtBar(b);
        Tick beat = in.ctx.timeMap.ticksPerBeat(b), bar0 = in.ctx.barTick(b), barEnd = in.ctx.barTick(b + 1);
        int lastStrong = 0;
        for (int k = 0; k < m.numerator; ++k) if (strongBeat(in.ctx.timeMap, b, k)) lastStrong = k;
        for (int k = 0; k < m.numerator; ++k) {
            SearchSlot s;
            s.start = bar0 + k * beat;
            bool strong = strongBeat(in.ctx.timeMap, b, k);
            if (lastBarOfPhrase && k == lastStrong) {
                bool authentic = ph % 2 == 1 || ph + 1 == phrases;
                s.duration = barEnd - s.start;
                s.allowed = withPc(cands, authentic ? in.ctx.key.tonic : dominantPc(in));
                s.stepIn = authentic;
                s.velocity = 100;
                p.cells.push_back(std::move(s));
                break;
            }
            s.duration = beat;
            s.velocity = velocityFor(strong);
            s.allowed = strong ? filterPcs(cands, chordPcs(in, s.start)) : cands;
            p.cells.push_back(std::move(s));
        }
    }
    return toNotes(p, solveBeam(p, 16, rng));
}

// search_rhythm_conditioned: a rhythm is drawn first; pitch rules follow from it.
R rhythmConditioned(const StrategyInput& in, RandomStream& rng) {
    double longBias = in.param("long_bias");
    auto cands = scalePitches(in);
    for (int attempt = 0; attempt < 16; ++attempt) {
        MelodyProblem p;
        p.maxLeap = 7;
        for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
            auto m = in.ctx.timeMap.meterAtBar(b);
            Tick beat = in.ctx.timeMap.ticksPerBeat(b), bar0 = in.ctx.barTick(b);
            for (int k = 0; k < m.numerator;) {
                bool strong = strongBeat(in.ctx.timeMap, b, k);
                Tick t = bar0 + k * beat;
                std::vector<Tick> cell;
                int used = 1;
                if (strong && k + 1 < m.numerator && !strongBeat(in.ctx.timeMap, b, k + 1) && rng.chance(longBias)) { cell = {2 * beat}; used = 2; }
                else {
                    int c = rng.weighted({0.4, 0.35, 0.25});
                    if (c == 0) cell = {beat};
                    else if (c == 1) cell = {beat / 2, beat - beat / 2};
                    else cell = {beat * 3 / 4, beat - beat * 3 / 4};
                }
                for (std::size_t q = 0; q < cell.size(); ++q) {
                    SearchSlot s;
                    s.start = t; s.duration = cell[q];
                    bool onStrong = q == 0 && strong;
                    bool isShort = cell[q] < beat;
                    s.velocity = onStrong ? 96 : isShort ? 76 : 84;
                    s.allowed = (onStrong && !isShort) ? filterPcs(cands, chordPcs(in, t)) : cands;
                    s.stepIn = s.stepOut = isShort;
                    p.cells.push_back(std::move(s));
                    t += cell[q];
                }
                k += used;
            }
        }
        p.cells.back().allowed = withPc(cands, in.ctx.key.tonic);
        if (!feasible(p)) continue;  // redraw the generated rhythm; the pitch rules are never relaxed
        return toNotes(p, solveMinCost(p, rng, 0.6));
    }
    return R::fail("search.infeasible", "no melody satisfies the constraints: no drawn rhythm admits step-wise short notes and chord-tone long notes");
}
}  // namespace

// MG-1537: the beat grid with fixed anchors (new entry point; the search_* strategies below are unchanged).
Result<std::vector<Note>> anchoredMelody(const StrategyInput& in, const std::vector<MelodyAnchor>& anchors, int maxLeap, RandomStream& rng, double noise) {
    using RV = Result<std::vector<Note>>;
    if (maxLeap < 0) return RV::fail("melody.anchor_invalid", "the leap limit must not be negative");
    if (in.bars < 1) return RV::fail("melody.anchor_invalid", "an anchored melody needs at least one bar");
    const Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
    std::vector<MelodyAnchor> fixed = anchors;
    for (const auto& a : fixed)
        if (a.duration <= 0 || a.velocity < 1 || a.velocity > 127)
            return RV::fail("melody.anchor_invalid", "an anchor needs a positive length and a velocity from 1 to 127");
    for (const auto& a : fixed)
        if (a.pitch < in.low || a.pitch > in.high || a.start < t0 || a.start + a.duration > t1)
            return RV::fail("melody.anchor_out_of_range", "anchor at tick " + std::to_string(a.start) + " (pitch " + std::to_string(a.pitch) +
                                                              ") is outside the register " + std::to_string(in.low) + "-" + std::to_string(in.high) +
                                                              " or outside the bars");
    std::stable_sort(fixed.begin(), fixed.end(), [](const MelodyAnchor& a, const MelodyAnchor& b) { return a.start < b.start; });
    for (std::size_t i = 1; i < fixed.size(); ++i)
        if (fixed[i].start < fixed[i - 1].start + fixed[i - 1].duration)
            return RV::fail("melody.anchor_overlap", "anchors at ticks " + std::to_string(fixed[i - 1].start) + " and " +
                                                         std::to_string(fixed[i].start) + " overlap");

    auto build = [&](bool strongChordTones) {
        MelodyProblem p;
        p.maxLeap = maxLeap;
        const auto cands = scalePitches(in);
        for (const auto& b : beatGrid(in)) {
            std::vector<int> allowed = cands;
            if (strongChordTones && b.strong) {
                auto tones = filterPcs(cands, chordPcs(in, b.start));
                if (!tones.empty()) allowed = std::move(tones);
            }
            // The free parts of [b.start, b.start + b.duration) after removing every anchor span.
            Tick from = b.start;
            const Tick to = b.start + b.duration;
            for (const auto& a : fixed) {
                const Tick as = a.start, ae = a.start + a.duration;
                if (ae <= from || as >= to) continue;
                if (as > from) p.cells.push_back({from, as - from, allowed, false, false, velocityFor(b.strong && from == b.start)});
                from = std::max(from, ae);
                if (from >= to) break;
            }
            if (from < to) p.cells.push_back({from, to - from, allowed, false, false, velocityFor(b.strong && from == b.start)});
        }
        for (const auto& a : fixed) p.cells.push_back({a.start, a.duration, {a.pitch}, false, false, a.velocity});
        std::stable_sort(p.cells.begin(), p.cells.end(), [](const SearchSlot& a, const SearchSlot& b) { return a.start < b.start; });
        return p;
    };
    for (bool strong : {true, false}) {
        const MelodyProblem p = build(strong);
        if (!feasible(p)) continue;
        auto solved = solveMinCost(p, rng, noise);  // MG-2121: the caller's noise (default 0.5); 0 = the exact route
        if (!solved) return solved.error();
        return realize(p, solved.value());
    }
    return RV::fail("melody.anchor_infeasible", "the anchors cannot be joined by a line inside the register with leaps of at most " +
                                                    std::to_string(maxLeap) + " semitones");
}

void registerConstrainedSearchStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> lead = {TrackRole::Lead};
    addStrategy(r, makeInfo("search_dp_smooth", "Search: optimal smooth line", "search", lead,
                            "Bounded dynamic programming returns the smoothest line (minimum total motion plus seeded noise jitter; exact at noise 0, no repeated notes) "
                            "with chord tones on every strong beat and a tonic ending.",
                            "Dynamic programming (Bellman 1957) over melodic constraint satisfaction; original implementation",
                            {{"max_leap", 3, 12, 7, "largest allowed interval in semitones", true}, {"noise", 0.0, 1.0, 0.4, "seeded per-note cost jitter for variety"}}),
                [](const StrategyInput& in, RandomStream& rng) -> R {
                    auto p = gridProblem(in, static_cast<int>(in.param("max_leap")));
                    p.allowRepeats = false;
                    return toNotes(p, solveMinCost(p, rng, in.param("noise")));
                });
    addStrategy(r, makeInfo("search_forward_check", "Search: forward-checking line", "search", lead,
                            "Backtracking search with forward checking enforcing history rules: every leap of a fourth or more is filled "
                            "by a contrary step, at most two repeated notes, and one such leap in every two-bar phrase.",
                            "Forward checking (Haralick & Elliott 1980) with gap-fill rules (Fux 1725; Meyer 1956); original implementation",
                            {{"max_leap", 5, 12, 9, "largest allowed interval in semitones", true}}),
                [](const StrategyInput& in, RandomStream& rng) -> R {
                    auto p = gridProblem(in, static_cast<int>(in.param("max_leap")));
                    ForwardCheckOptions o;
                    o.phraseStarts = phraseStartsOf(in, p, 2);
                    o.requireLeapPerPhrase = true;
                    return toNotes(p, solveForwardChecking(p, o, rng));
                });
    addStrategy(r, makeInfo("search_bidirectional_phrase", "Search: bidirectional phrase completion", "search", lead,
                            "Each two-bar phrase opens with the same seed-chosen figure on a chord tone and closes stepwise onto the tonic; "
                            "the middle is completed where forward- and backward-reachable pitch sets meet.",
                            "Bidirectional (meet-in-the-middle) search (Pohl 1971) for phrase completion; original implementation",
                            {{"figure_len", 2, 4, 3, "notes in the fixed opening figure", true}}),
                bidirectionalPhrases);
    addStrategy(r, makeInfo("search_cadence_target", "Search: cadence-targeted phrases", "search", lead,
                            "Reachability-aware beam search whose phrases land alternately on a lengthened dominant (half cadence) and a "
                            "step-approached tonic (authentic cadence); the last phrase always closes on the tonic.",
                            "Cadence typology (Caplin 1998, Classical Form) with beam search; original implementation",
                            {{"phrase_bars", 2, 4, 2, "bars per phrase", true}}),
                cadenceTargeted);
    addStrategy(r, makeInfo("search_exact_endpoint", "Search: exact endpoints", "search", lead,
                            "Samples uniformly among all lines that start exactly on the lowest tonic in range and end exactly a given number "
                            "of scale degrees higher, with strong-beat chord tones in between.",
                            "Uniform sampling of constrained sequences by path counting; original implementation",
                            {{"span", 0, 14, 7, "scale degrees from start to end (reduced by octaves to fit the range)", true},
                             {"max_leap", 2, 12, 5, "largest allowed interval in semitones", true}}),
                [](const StrategyInput& in, RandomStream& rng) -> R {
                    auto cands = scalePitches(in);
                    auto tonics = withPc(cands, in.ctx.key.tonic);
                    if (tonics.empty()) return R::fail("search.infeasible", "no melody satisfies the constraints: no tonic inside the register");
                    int start = tonics.front(), span = static_cast<int>(in.param("span")), ss = scaleSize(in);
                    int end = pitchOfDegree(in, degreeIndex(in, start) + span);
                    while (end > in.high && span >= ss) { span -= ss; end = pitchOfDegree(in, degreeIndex(in, start) + span); }
                    if (end > in.high) return R::fail("search.infeasible", "no melody satisfies the constraints: end pitch outside the register");
                    auto p = gridProblem(in, static_cast<int>(in.param("max_leap")), true, false);
                    p.cells.front().allowed = {start};
                    p.cells.back().allowed = {end};
                    return toNotes(p, sampleUniform(p, rng));
                });
    addStrategy(r, makeInfo("search_interval_budget", "Search: interval budget", "search", lead,
                            "Samples lines whose total semitone motion inside every two-bar phrase stays within a band (half to all of "
                            "motion x intervals), with strong-beat chord tones and a tonic ending.",
                            "Resource-constrained path search (knapsack-style DP) over melodic rules; original implementation",
                            {{"motion", 1.0, 4.0, 3.0, "average semitones of motion per interval at the top of the band"}}),
                [](const StrategyInput& in, RandomStream& rng) -> R {
                    auto p = gridProblem(in, 7);
                    auto starts = phraseStartsOf(in, p, 2);
                    std::vector<PhraseBand> bands;
                    for (std::size_t k = 0; k < starts.size(); ++k) {
                        std::size_t len = (k + 1 < starts.size() ? starts[k + 1] : p.cells.size()) - starts[k];
                        int hi = std::min(kMaxBudget, static_cast<int>(std::floor(in.param("motion") * double(len - 1))));
                        bands.push_back({starts[k], hi / 2, hi});
                    }
                    return toNotes(p, solveIntervalBudget(p, bands, rng));
                });
    addStrategy(r, makeInfo("search_rhythm_conditioned", "Search: rhythm-conditioned line", "search", lead,
                            "Draws a rhythm first, then searches pitches whose rules depend on it: long notes on strong beats are chord "
                            "tones, notes shorter than a beat are approached and left by step, so leaps occur only between long notes.",
                            "Non-chord-tone practice (passing and neighbour tones; Aldwell & Schachter) as rhythm-dependent constraints; original implementation",
                            {{"long_bias", 0.0, 1.0, 0.5, "probability of a two-beat note on a strong beat"}}),
                rhythmConditioned);
}

// ---------------- MG-2383 bounded oracle space ----------------
std::vector<MelodyProblem> boundedOracleSpace() {
    const std::vector<std::vector<int>> sets = {{60}, {63}, {60, 62}, {61, 65}, {60, 64, 66}, {}};
    const int leaps[] = {0, 1, 2, 4};
    std::vector<MelodyProblem> out;
    for (std::size_t n = 1; n <= 3; ++n) {
        std::vector<std::size_t> pick(n, 0);
        while (true) {
            for (int leap : leaps)
                for (bool repeats : {true, false}) {
                    MelodyProblem p;
                    p.maxLeap = leap;
                    p.allowRepeats = repeats;
                    for (std::size_t k = 0; k < n; ++k) {
                        SearchSlot c;
                        c.start = static_cast<Tick>(k) * 480;
                        c.duration = 480;
                        c.allowed = sets[pick[k]];
                        p.cells.push_back(c);
                    }
                    out.push_back(p);
                }
            std::size_t k = n;  // odometer, last cell fastest
            while (k > 0 && ++pick[k - 1] == sets.size()) pick[--k] = 0;
            if (k == 0) break;
        }
    }
    return out;
}

bool oracleSatisfies(const MelodyProblem& p, const std::vector<int>& pitches) {
    if (pitches.size() != p.cells.size()) return false;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        const auto& a = p.cells[i].allowed;
        if (std::find(a.begin(), a.end(), pitches[i]) == a.end()) return false;
        if (i == 0) continue;
        const int d = pitches[i] - pitches[i - 1];
        if ((d < 0 ? -d : d) > p.maxLeap) return false;
        if (!p.allowRepeats && d == 0) return false;
    }
    return true;
}

std::optional<std::vector<int>> oracleSolve(const MelodyProblem& p) {
    const std::size_t n = p.cells.size();
    if (n == 0) return std::nullopt;
    for (const auto& c : p.cells)
        if (c.allowed.empty()) return std::nullopt;
    std::vector<std::size_t> idx(n, 0);
    std::vector<int> line(n);
    while (true) {
        for (std::size_t k = 0; k < n; ++k) line[k] = p.cells[k].allowed[idx[k]];
        if (oracleSatisfies(p, line)) return line;
        std::size_t k = n;
        while (k > 0 && ++idx[k - 1] == p.cells[k - 1].allowed.size()) idx[--k] = 0;
        if (k == 0) return std::nullopt;
    }
}

}  // namespace mg::gen::search
