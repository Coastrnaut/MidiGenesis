// MG-230 canonic and fugal forms (see canonic_forms.h). Original implementation.
#include "midigenesis/generators/canonic_forms.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>

#include "../strategy_support.h"

namespace mg::gen::canonic {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;
using RS = Result<CanonicScore>;

int ic(int v) { return ((v % 12) + 12) % 12; }
bool consonantIc(int c) { return c == 0 || c == 3 || c == 4 || c == 7 || c == 8 || c == 9; }
bool melodicOk(int d) { int a = std::abs(d); return a != 0 && a != 6 && (a <= 7 || a == 12); }

// A note event of one voice: free (pitch searched) or a copy of an earlier event moved by `steps` scale steps.
struct Ev {
    int voice = 0;
    Tick start = 0;
    Tick dur = 0;
    int src = -1;
    int steps = 0;
};
struct Plan {
    int voices = 2;
    std::vector<std::pair<int, int>> range;  // per voice [lo, hi]
    bool ordered = false;                    // voice 1 highest at every onset
    bool endRule = false;                    // free last notes on the tonic triad, lowest voice on the tonic
    std::vector<Ev> ev;
    std::size_t subjectEnd = 0, counterEnd = 0;  // exposition: subject [0, subjectEnd), countersubject [subjectEnd, counterEnd)
};

struct Setup {
    const StrategyInput& in;
    std::vector<int> dia;            // diatonic pitches 0..127
    std::vector<int> idx;            // pitch -> index in dia, -1 if chromatic
    std::vector<int> triad;          // tonic triad pitch classes
    Tick t0 = 0, t1 = 0;
    int mid = 0;
    Tick bar(int k) const { return in.ctx.barTick(in.startBar + k); }
    Tick beat() const { return in.ctx.timeMap.ticksPerBeat(in.startBar); }
    int beats() const { return in.ctx.timeMap.meterAtBar(in.startBar).numerator; }
    int shift(int p, int k) const {
        if (p < 0 || p > 127 || idx[static_cast<std::size_t>(p)] < 0) return -1;
        int j = idx[static_cast<std::size_t>(p)] + k;
        return j < 0 || j >= static_cast<int>(dia.size()) ? -1 : dia[static_cast<std::size_t>(j)];
    }
};

Result<Setup> makeSetup(const StrategyInput& in) {
    using R = Result<Setup>;
    if (in.bars < kMinBars) return R::fail("canon.infeasible", "canonic forms need at least four bars");
    if (in.high - in.low < kMinRegister) return R::fail("canon.infeasible", "the register is narrower than 24 semitones");
    Setup s{in, {}, std::vector<int>(128, -1), {}, in.ctx.barTick(in.startBar), in.ctx.barTick(in.startBar + in.bars), (in.low + in.high) / 2};
    auto sc = in.ctx.scale();
    for (int p = 0; p <= 127; ++p)
        if (theory::inScale(p, in.ctx.key.tonic, sc)) { s.idx[static_cast<std::size_t>(p)] = static_cast<int>(s.dia.size()); s.dia.push_back(p); }
    for (std::size_t d : {std::size_t(0), std::size_t(2), std::size_t(4)}) s.triad.push_back(pc(in.ctx.key.tonic + sc.intervals[d % sc.intervals.size()]));
    return s;
}

// Free events covering [a, b): each bar is a seeded composition of its beats into parts of 1-2 beats (1-3 in
// six-beat bars), clipped to the window.
void rhythm(const Setup& s, int voice, Tick a, Tick b, RandomStream& rng, std::vector<Ev>& out) {
    for (int k = 0; k < s.in.bars; ++k) {
        Tick b0 = s.bar(k), b1 = s.bar(k + 1);
        if (b1 <= a || b0 >= b) continue;
        int beats = s.in.ctx.timeMap.meterAtBar(s.in.startBar + k).numerator;
        Tick bt = s.in.ctx.timeMap.ticksPerBeat(s.in.startBar + k);
        int maxPart = beats == 6 ? 3 : 2, at = 0;
        while (at < beats) {
            int part = 1 + static_cast<int>(rng.below(static_cast<std::uint64_t>(std::min(maxPart, beats - at))));
            Tick ps = std::max(a, b0 + at * bt), pe = std::min(b, b0 + (at + part) * bt);
            if (ps < pe) out.push_back({voice, ps, pe - ps, -1, 0});
            at += part;
        }
    }
}

// Copies of events [from, to) of `p.ev`, mapped by start' = origin' + (start - origin) * num / den.
void copyRange(Plan& p, std::size_t from, std::size_t to, int voice, Tick origin, Tick target, int num, int den, int steps) {
    for (std::size_t i = from; i < to; ++i) {
        Ev e = p.ev[i];
        p.ev.push_back({voice, target + (e.start - origin) * num / den, e.dur * num / den, static_cast<int>(i), steps});
    }
}

Plan delayedPlan(const Setup& s, RandomStream& rng) {
    Plan p;
    Tick D = s.beat() * (1 + static_cast<Tick>(rng.below(static_cast<std::uint64_t>(2 * s.beats()))));
    int lo = std::max(s.in.low, s.mid - 9), hi = std::min(s.in.high, s.mid + 9);
    p.range = {{lo, hi}, {lo, hi}};
    rhythm(s, 0, s.t0, s.t1 - D, rng, p.ev);
    std::size_t n = p.ev.size();
    rhythm(s, 0, s.t1 - D, s.t1, rng, p.ev);
    copyRange(p, 0, n, 1, s.t0, s.t0 + D, 1, 1, 0);
    return p;
}

Plan intervalPlan(const Setup& s, RandomStream& rng) {
    Plan p;
    Tick D = (s.bar(1) - s.bar(0)) * (1 + static_cast<Tick>(rng.below(2)));
    int k = -(2 + static_cast<int>(rng.below(4)));
    p.range = {{s.mid - 3, s.in.high}, {s.in.low, s.in.high}};
    p.ordered = true;
    rhythm(s, 0, s.t0, s.t1 - D, rng, p.ev);
    std::size_t n = p.ev.size();
    rhythm(s, 0, s.t1 - D, s.t1, rng, p.ev);
    copyRange(p, 0, n, 1, s.t0, s.t0 + D, 1, 1, k);
    return p;
}

Plan diminutionPlan(const Setup& s, RandomStream& rng) {
    Plan p;
    p.range = {{s.in.low, std::min(s.mid + 4, s.in.high - 12)}, {s.in.low, s.in.high}};
    rhythm(s, 0, s.t0, s.t1, rng, p.ev);
    copyRange(p, 0, p.ev.size(), 1, s.t0, s.t0 + (s.t1 - s.t0) / 2, 1, 2, 7);
    return p;
}

Plan augmentationPlan(const Setup& s, RandomStream& rng) {
    Plan p;
    Tick st = s.bar(s.in.bars / 3);
    p.range = {{std::max(s.in.low + 12, s.mid - 6), s.in.high}, {s.in.low, s.in.high}};
    rhythm(s, 0, s.t0, st, rng, p.ev);
    std::size_t n = p.ev.size();
    rhythm(s, 0, st, s.t1, rng, p.ev);
    copyRange(p, 0, n, 1, s.t0, s.t1 - 2 * (st - s.t0), 2, 1, -7);
    return p;
}

std::vector<std::pair<int, int>> threeRanges(const Setup& s) {
    return {{s.in.low + 12, s.in.high}, {s.in.low + 5, s.in.high - 5}, {s.in.low, s.in.high - 12}};
}

Plan strettoPlan(const Setup& s, RandomStream& rng) {
    Plan p;
    p.voices = 3; p.range = threeRanges(s); p.ordered = true; p.endRule = true;
    int S = s.in.bars >= 6 ? 2 : 1;
    Tick st = s.bar(S) - s.t0, dT = s.beat() * std::max(1, s.beats() * S / 2), G = 2 * dT + st;
    const int steps[3] = {0, -3, -6};  // equal spacing: every overlapping pair has the same relationship
    std::vector<std::vector<Tick>> entries(3);
    for (int g = 0; s.t0 + (g + 1) * G <= s.t1; ++g)
        for (int j = 0; j < 3; ++j) entries[static_cast<std::size_t>(j)].push_back(s.t0 + g * G + j * dT);
    std::size_t subjectEnd = 0;
    for (int v = 0; v < 3; ++v) {
        Tick cur = entries[static_cast<std::size_t>(v)].front();
        for (Tick tau : entries[static_cast<std::size_t>(v)]) {
            if (cur < tau) rhythm(s, v, cur, tau, rng, p.ev);
            if (v == 0 && tau == s.t0) { rhythm(s, 0, s.t0, s.t0 + st, rng, p.ev); subjectEnd = p.ev.size(); }
            else copyRange(p, 0, subjectEnd, v, s.t0, tau, 1, 1, steps[v]);
            cur = tau + st;
        }
        if (cur < s.t1) rhythm(s, v, cur, s.t1, rng, p.ev);
    }
    return p;
}

Plan expositionPlan(const Setup& s, RandomStream& rng) {
    Plan p;
    p.voices = 3; p.range = threeRanges(s); p.ordered = true; p.endRule = true;
    int L = (s.in.bars - 1) / 3;
    Tick l1 = s.bar(L), l2 = s.bar(2 * L), l3 = s.bar(3 * L);
    rhythm(s, 0, s.t0, l1, rng, p.ev);
    p.subjectEnd = p.ev.size();
    rhythm(s, 0, l1, l2, rng, p.ev);
    p.counterEnd = p.ev.size();
    rhythm(s, 0, l2, s.t1, rng, p.ev);
    copyRange(p, 0, p.subjectEnd, 1, s.t0, l1, 1, 1, -3);              // answer a fourth lower
    copyRange(p, p.subjectEnd, p.counterEnd, 1, l1, l2, 1, 1, -4);     // countersubject under the third entry
    rhythm(s, 1, l3, s.t1, rng, p.ev);
    copyRange(p, 0, p.subjectEnd, 2, s.t0, l2, 1, 1, -7);              // third entry an octave lower
    rhythm(s, 2, l3, s.t1, rng, p.ev);
    return p;
}

// Bounded depth-first search over the free events in time order; copies are determined with their source.
class Solver {
public:
    Solver(const Setup& s, const Plan& p, RandomStream& rng) : s_(s), p_(p), rng_(rng) {
        const std::size_t n = p.ev.size();
        pitch_.assign(n, -1);
        copies_.resize(n);
        byVoice_.resize(static_cast<std::size_t>(p.voices));
        pos_.assign(n, 0);
        for (std::size_t i = 0; i < n; ++i) {
            if (p.ev[i].src >= 0) copies_[static_cast<std::size_t>(p.ev[i].src)].push_back(static_cast<int>(i));
            else free_.push_back(static_cast<int>(i));
            byVoice_[static_cast<std::size_t>(p.ev[i].voice)].push_back(static_cast<int>(i));
        }
        for (auto& v : byVoice_) {
            std::sort(v.begin(), v.end(), [&](int a, int b) { return p.ev[static_cast<std::size_t>(a)].start < p.ev[static_cast<std::size_t>(b)].start; });
            for (std::size_t k = 0; k < v.size(); ++k) pos_[static_cast<std::size_t>(v[k])] = static_cast<int>(k);
        }
        std::sort(free_.begin(), free_.end(), [&](int a, int b) {
            const Ev &x = p.ev[static_cast<std::size_t>(a)], &y = p.ev[static_cast<std::size_t>(b)];
            return x.start != y.start ? x.start < y.start : x.voice < y.voice;
        });
        std::map<Tick, bool> pts;
        for (const auto& e : p.ev) pts.emplace(e.start, false);
        for (int k = 0; k < s.in.bars; ++k) {
            Tick bt = s.in.ctx.timeMap.ticksPerBeat(s.in.startBar + k);
            for (Tick t = s.bar(k); t < s.bar(k + 1); t += bt) { pts[t] = true; beats_.push_back(t); }
        }
        for (auto [t, b] : pts) { points_.push_back(t); isBeat_.push_back(b ? 1 : 0); }
        cover_.assign(static_cast<std::size_t>(p.voices), std::vector<int>(points_.size(), -1));
        for (std::size_t i = 0; i < n; ++i) {
            const Ev& e = p.ev[i];
            for (auto it = std::lower_bound(points_.begin(), points_.end(), e.start); it != points_.end() && *it < e.start + e.dur; ++it)
                cover_[static_cast<std::size_t>(e.voice)][static_cast<std::size_t>(it - points_.begin())] = static_cast<int>(i);
        }
        for (Tick b : beats_) beatPoint_.push_back(static_cast<std::size_t>(std::lower_bound(points_.begin(), points_.end(), b) - points_.begin()));
    }

    bool solve() { return rec(0); }
    bool exhausted() const { return exhausted_; }
    int pitch(std::size_t i) const { return pitch_[i]; }

private:
    const Setup& s_;
    const Plan& p_;
    RandomStream& rng_;
    std::vector<int> pitch_, free_, pos_;
    std::vector<std::vector<int>> copies_, byVoice_;
    std::vector<Tick> points_, beats_;
    std::vector<char> isBeat_;
    std::vector<std::vector<int>> cover_;  // voice x point -> event sounding there, -1 if silent
    std::vector<std::size_t> beatPoint_;   // beat -> index in points_
    long nodes_ = 0;
    bool exhausted_ = false;

    const Ev& ev(int i) const { return p_.ev[static_cast<std::size_t>(i)]; }
    // -2: voice silent at point j; -1: undetermined; else the pitch.
    int voiceAt(int v, std::size_t j) const {
        int i = cover_[static_cast<std::size_t>(v)][j];
        return i < 0 ? -2 : pitch_[static_cast<std::size_t>(i)];
    }
    bool parallelOk(std::size_t j0, std::size_t j1, int v, int o) const {
        if (j1 >= beats_.size()) return true;
        std::size_t q0 = beatPoint_[j0], q1 = beatPoint_[j1];
        int a0 = voiceAt(v, q0), a1 = voiceAt(v, q1), b0 = voiceAt(o, q0), b1 = voiceAt(o, q1);
        if (a0 < 0 || a1 < 0 || b0 < 0 || b1 < 0) return true;
        int c0 = ic(std::abs(a0 - b0)), c1 = ic(std::abs(a1 - b1));
        return !(a0 != a1 && b0 != b1 && c0 == c1 && (c0 == 0 || c0 == 7));
    }
    bool eventOk(int n) const {
        const Ev& e = ev(n);
        int a = pitch_[static_cast<std::size_t>(n)];
        auto [lo, hi] = p_.range[static_cast<std::size_t>(e.voice)];
        if (a < 0 || a < lo || a > hi) return false;
        const auto& bv = byVoice_[static_cast<std::size_t>(e.voice)];
        int k = pos_[static_cast<std::size_t>(n)];
        for (int j : {k - 1, k + 1}) {
            if (j < 0 || j >= static_cast<int>(bv.size())) continue;
            int q = pitch_[static_cast<std::size_t>(bv[static_cast<std::size_t>(j)])];
            if (q >= 0 && !melodicOk(a - q)) return false;
        }
        int vlo = a, vhi = a;
        for (int i : bv) { int q = pitch_[static_cast<std::size_t>(i)]; if (q >= 0) { vlo = std::min(vlo, q); vhi = std::max(vhi, q); } }
        if (vhi - vlo > kMaxAmbitus) return false;
        if (p_.endRule && e.src < 0 && k + 1 == static_cast<int>(bv.size())) {
            if (e.voice == p_.voices - 1 ? pc(a) != pc(s_.in.ctx.key.tonic) : !hasPc(s_.triad, a)) return false;
        }
        auto it = std::lower_bound(points_.begin(), points_.end(), e.start);
        for (; it != points_.end() && *it < e.start + e.dur; ++it) {
            bool beat = isBeat_[static_cast<std::size_t>(it - points_.begin())] != 0;
            for (int o = 0; o < p_.voices; ++o) {
                if (o == e.voice) continue;
                int b = voiceAt(o, static_cast<std::size_t>(it - points_.begin()));
                if (b < 0) continue;
                if (a == b) return false;
                if (beat && !consonantIc(ic(std::abs(a - b)))) return false;
                if (p_.ordered && (e.voice < o ? a <= b : a >= b)) return false;
            }
        }
        auto bt = std::lower_bound(beats_.begin(), beats_.end(), e.start);
        for (; bt != beats_.end() && *bt < e.start + e.dur; ++bt) {
            std::size_t j = static_cast<std::size_t>(bt - beats_.begin());
            for (int o = 0; o < p_.voices; ++o) {
                if (o == e.voice) continue;
                if ((j > 0 && !parallelOk(j - 1, j, e.voice, o)) || !parallelOk(j, j + 1, e.voice, o)) return false;
            }
        }
        return true;
    }
    void assign(int e, int c) {
        pitch_[static_cast<std::size_t>(e)] = c;
        for (int x : copies_[static_cast<std::size_t>(e)]) pitch_[static_cast<std::size_t>(x)] = c < 0 ? -1 : s_.shift(c, ev(x).steps);
    }
    bool rec(std::size_t i) {
        if (++nodes_ > kSearchBound) { exhausted_ = true; return false; }
        if (i == free_.size()) return true;
        int e = free_[i];
        const Ev& x = ev(e);
        auto [lo, hi] = p_.range[static_cast<std::size_t>(x.voice)];
        int k = pos_[static_cast<std::size_t>(e)];
        int prev = k > 0 ? pitch_[static_cast<std::size_t>(byVoice_[static_cast<std::size_t>(x.voice)][static_cast<std::size_t>(k - 1)])] : -1;
        int centre = prev >= 0 ? prev : (lo + hi) / 2;
        std::vector<std::pair<double, int>> cands;
        for (int c : s_.dia) {
            if (c < lo || c > hi || (prev >= 0 && !melodicOk(c - prev))) continue;
            cands.push_back({std::abs(c - centre) + 4.0 * rng_.uniform(), c});
        }
        std::sort(cands.begin(), cands.end());
        for (auto [w, c] : cands) {
            (void)w;
            assign(e, c);
            bool ok = eventOk(e);
            for (int y : copies_[static_cast<std::size_t>(e)]) ok = ok && eventOk(y);
            if (ok && rec(i + 1)) return true;
            assign(e, -1);
            if (exhausted_) return false;
        }
        return false;
    }
};

// Exposition: the countersubject must be new material, not a step transposition of the subject.
bool counterIsTransposedSubject(const Setup& s, const Plan& p, const Solver& sol) {
    if (p.counterEnd == 0 || p.counterEnd - p.subjectEnd != p.subjectEnd) return false;
    Tick shift = p.ev[p.subjectEnd].start - p.ev[0].start;
    int k = s.idx[static_cast<std::size_t>(sol.pitch(p.subjectEnd))] - s.idx[static_cast<std::size_t>(sol.pitch(0))];
    for (std::size_t i = 0; i < p.subjectEnd; ++i) {
        const Ev &a = p.ev[i], &b = p.ev[p.subjectEnd + i];
        if (b.start - a.start != shift || b.dur != a.dur) return false;
        if (s.idx[static_cast<std::size_t>(sol.pitch(p.subjectEnd + i))] - s.idx[static_cast<std::size_t>(sol.pitch(i))] != k) return false;
    }
    return true;
}

using PlanFn = Plan (*)(const Setup&, RandomStream&);
const std::map<std::string, PlanFn>& plans() {
    static const std::map<std::string, PlanFn> m = {
        {"cnf_delayed_canon", delayedPlan},           {"cnf_interval_canon", intervalPlan}, {"cnf_diminution_canon", diminutionPlan},
        {"cnf_augmentation_canon", augmentationPlan}, {"cnf_stretto", strettoPlan},         {"cnf_fugal_exposition", expositionPlan},
    };
    return m;
}
}  // namespace

RS canonicVoices(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = plans().find(id);
    if (it == plans().end()) return RS::fail("canon.unknown_strategy", "no canonic form '" + id + "'");
    auto setup = makeSetup(in);
    if (!setup) return setup.error();
    const Setup& s = setup.value();
    std::string why = "no leader fits its imitation under the rules";
    for (int attempt = 0; attempt < kAttempts; ++attempt) {
        Plan p = it->second(s, rng);
        Solver sol(s, p, rng);
        if (!sol.solve()) { if (sol.exhausted()) why = "the canonic search bound was reached"; continue; }
        if (counterIsTransposedSubject(s, p, sol)) continue;
        CanonicScore out;
        out.voices.resize(static_cast<std::size_t>(p.voices));
        for (std::size_t i = 0; i < p.ev.size(); ++i) out.voices[static_cast<std::size_t>(p.ev[i].voice)].push_back({p.ev[i].start, p.ev[i].dur, sol.pitch(i)});
        for (auto& v : out.voices) std::sort(v.begin(), v.end(), [](const VoiceNote& a, const VoiceNote& b) { return a.start < b.start; });
        return out;
    }
    return RS::fail("canon.infeasible", why);
}

void registerCanonicFormStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> roles = {TrackRole::Piano, TrackRole::Strings};
    const std::string base = "Canon and fugue (counterpoint pedagogy; Fux 1725)";
    struct Def { const char* id; const char* name; const char* desc; const char* prov; };
    const Def defs[] = {
        {"cnf_delayed_canon", "Canon: delayed at the unison",
         "Leader imitated at the same pitch after a seeded delay of one beat to two bars; consonant beats, no collisions.",
         "; strict canon at the unison; bounded seeded search; original implementation"},
        {"cnf_interval_canon", "Canon: at a diatonic interval",
         "Follower imitates the leader a third to a sixth lower (constant scale steps) one or two bars later, staying below it.",
         "; canon at the interval; bounded seeded search; original implementation"},
        {"cnf_diminution_canon", "Canon: diminution",
         "Follower enters at mid-span and states the whole leader twice as fast an octave higher, ending with it.",
         "; canon by diminution; bounded seeded search; original implementation"},
        {"cnf_augmentation_canon", "Canon: augmentation",
         "Follower states the leader's opening subject at half speed an octave lower, ending at the span end while the leader continues freely.",
         "; canon by augmentation; bounded seeded search; original implementation"},
        {"cnf_stretto", "Fugal: stretto",
         "Three overlapping entries of a short subject at successive diatonic fourths below, repeated while they fit, with free counterpoint.",
         "; stretto; bounded seeded search; original implementation"},
        {"cnf_fugal_exposition", "Fugal: exposition with countersubject",
         "Subject, answer a fourth lower against a countersubject, third entry an octave lower against the countersubject, free close on the tonic.",
         "; fugal exposition with diatonic answer; bounded seeded search; original implementation"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "canon", roles, d.desc, base + d.prov),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV {
                        auto sc = canonicVoices(id, in, rng);
                        if (!sc) return sc.error();
                        const int vel[3] = {84, 74, 66};
                        V out;
                        for (std::size_t v = 0; v < sc.value().voices.size(); ++v)
                            for (const auto& x : sc.value().voices[v]) out.push_back({0, x.start, x.duration, x.pitch, vel[std::min<std::size_t>(v, 2)]});
                        std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
                        return out;
                    });
    }
}

}  // namespace mg::gen::canonic
