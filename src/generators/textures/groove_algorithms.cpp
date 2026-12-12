// MG-232 groove algorithms (see groove_algorithms.h). Original implementation.
#include "midigenesis/generators/groove_algorithms.h"
#include "midigenesis/core/portable_math.h"  // MG-1246

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>

#include "../strategy_support.h"

namespace mg::gen::groovealg {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;

struct Frame {
    Tick t0 = 0, t1 = 0, beat = 0, pulse = 0;
    int mid = 0;
};
Frame frameOf(const StrategyInput& in) {
    Frame f;
    f.t0 = in.ctx.barTick(in.startBar);
    f.t1 = in.ctx.barTick(in.startBar + in.bars);
    f.beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    f.pulse = f.beat / 2;
    f.mid = (in.low + in.high) / 2;
    return f;
}
Status checkInput(const StrategyInput& in) {
    if (in.bars < kMinBars) return Status::fail("groove.infeasible", "groove algorithms need at least two bars");
    if (in.high - in.low < kMinRegister) return Status::fail("groove.infeasible", "the register is narrower than 24 semitones");
    return okStatus();
}
int barOf(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }
bool upper(const Frame& f, const Note& n) { return n.pitch >= f.mid; }

// Pitches in [lo, hi] in the key whose pitch class is in pcs, ascending; scale pitches when none.
std::vector<int> tonesIn(const StrategyInput& in, const std::vector<int>& pcs, int lo, int hi) {
    std::vector<int> v, all;
    for (int p : scalePitches(in))
        if (p >= lo && p <= hi) { all.push_back(p); if (hasPc(pcs, p)) v.push_back(p); }
    return v.empty() ? all : v;
}
int rootPc(const StrategyInput& in, Tick t) {
    if (const ChordEvent* ch = in.ctx.chordAt(t)) return pc(ch->root);
    return pc(in.ctx.key.tonic);
}

Tick clampStart(const Frame& f, Tick s, Tick dur) { return std::clamp(s, f.t0, f.t1 - dur); }
}  // namespace

std::vector<Note> grooveReference(const StrategyInput& in) {
    Frame f = frameOf(in);
    V out;
    if (f.pulse <= 0) return out;
    for (Tick t = f.t0; t < f.t1; t += f.beat) {
        auto c = tonesIn(in, {rootPc(in, t)}, f.mid - 12, f.mid - 1);
        int best = c.front();
        for (int p : c) if (std::abs(p - (f.mid - 7)) < std::abs(best - (f.mid - 7))) best = p;
        out.push_back({0, t, f.beat / 2, best, 96});
    }
    int j = 0;
    for (Tick t = f.t0; t < f.t1; t += f.pulse, ++j) {
        auto c = tonesIn(in, chordPcs(in, t), f.mid, f.mid + 11);
        int p = c[static_cast<std::size_t>(j) % c.size()];
        bool down = t == in.ctx.barTick(in.startBar + barOf(in, t)), onBeat = (t - f.t0) % f.beat == 0;
        out.push_back({0, t, f.pulse / 3, p, down ? 100 : onBeat ? 88 : 72});
    }
    return out;
}

Tick timingBound(const StrategyInput& in, double amount) {
    return static_cast<Tick>(std::floor(amount * static_cast<double>(frameOf(in).pulse) / 3.0));
}

Result<V> applyGrooveAlgorithm(const std::string& id, const V& notes, const StrategyInput& in, double amount, RandomStream& rng) {
    static const std::set<std::string> known = {"gv_accent_redistribution", "gv_correlated_timing", "gv_laid_back_bass",
                                                "gv_push_pull", "gv_swing_curve", "gv_ghost_variation"};
    if (!known.count(id)) return RV::fail("groove.unknown_strategy", "no groove algorithm '" + id + "'");
    if (!(amount >= 0.0 && amount <= 1.0)) return RV::fail("groove.invalid_amount", "amount must be in [0, 1]");
    if (auto st = checkInput(in); !st) return st.error();
    Frame f = frameOf(in);
    const Tick B = timingBound(in, amount);
    V out = notes;
    auto shift = [&](Note& n, Tick d) { n.start = clampStart(f, n.start + d, n.duration); };

    if (id == "gv_accent_redistribution") {
        int N = static_cast<int>((in.ctx.barTick(in.startBar + 1) - f.t0) / f.pulse);
        for (int b = 0; b < in.bars; ++b) {
            Tick bs = in.ctx.barTick(in.startBar + b);
            Tick target = bs + (1 + 2 * static_cast<Tick>(rng.below(static_cast<std::uint64_t>(N / 2)))) * f.pulse;
            for (auto& n : out) {
                if (!upper(f, n) || barOf(in, n.start) != b) continue;
                double goal = n.start == target ? 118.0 : n.start == bs ? 80.0 : static_cast<double>(n.velocity);
                n.velocity = std::clamp(static_cast<int>(std::lround(n.velocity + amount * (goal - n.velocity))), 1, 127);
            }
        }
    } else if (id == "gv_correlated_timing") {
        std::set<Tick> onsets;
        for (const auto& n : notes) onsets.insert(n.start);
        std::map<Tick, Tick> off;
        double sigma = static_cast<double>(B) / 2.0, x = sigma * rng.gaussian();
        const double innov = pmath::sqrt(1.0 - kAutocorrelation * kAutocorrelation);
        bool first = true;
        for (Tick t : onsets) {
            if (!first) x = kAutocorrelation * x + innov * sigma * rng.gaussian();
            first = false;
            off[t] = std::clamp(static_cast<Tick>(std::llround(x)), -B, B);
        }
        for (auto& n : out) shift(n, off[n.start]);
    } else if (id == "gv_laid_back_bass") {
        for (auto& n : out) if (!upper(f, n)) shift(n, B);
    } else if (id == "gv_push_pull") {
        for (auto& n : out) {
            bool even = barOf(in, n.start) % 2 == 0;
            shift(n, (upper(f, n) == even) ? -B : B);
        }
    } else if (id == "gv_swing_curve") {
        for (auto& n : out) {
            Tick rel = n.start - f.t0;
            if (rel % f.pulse != 0 || (rel / f.pulse) % 2 == 0) continue;
            int b = barOf(in, n.start);
            shift(n, static_cast<Tick>(std::llround(static_cast<double>(B) * b / static_cast<double>(in.bars - 1))));
        }
    } else {  // gv_ghost_variation
        std::map<Tick, int> upperAt;
        for (const auto& n : notes) if (upper(f, n)) upperAt[n.start] = n.pitch;
        auto draw = [&]() {
            V g;
            for (Tick t = f.t0 + f.beat; t < f.t1; t += f.beat) {
                if (!rng.chance(amount)) continue;
                auto it = upperAt.find(t);
                if (it == upperAt.end()) continue;
                g.push_back({0, t - f.pulse / 2, f.pulse / 3, it->second, 32 + static_cast<int>(rng.below(9))});
            }
            return g;
        };
        auto variety = [&](const V& g) {
            std::vector<std::set<Tick>> per(static_cast<std::size_t>(in.bars));
            for (const auto& n : g) per[static_cast<std::size_t>(barOf(in, n.start))].insert(n.start - in.ctx.barTick(in.startBar + barOf(in, n.start)));
            return std::set<std::set<Tick>>(per.begin(), per.end()).size();
        };
        V ghosts;
        if (amount > 0.0) {
            bool ok = false;
            for (int t = 0; t < 16 && !ok; ++t) { ghosts = draw(); ok = !ghosts.empty() && variety(ghosts) >= 2; }
            if (!ok) {  // fallback: one ghost in bar 0, two in bar 1
                ghosts.clear();
                Tick b0 = f.t0, b1 = in.ctx.barTick(in.startBar + 1);
                for (Tick t : {b0 + f.beat, b1 + f.beat, b1 + 2 * f.beat}) {
                    auto it = upperAt.find(t);
                    if (it != upperAt.end() && t < f.t1) ghosts.push_back({0, t - f.pulse / 2, f.pulse / 3, it->second, 36});
                }
            }
        }
        out.insert(out.end(), ghosts.begin(), ghosts.end());
    }
    return out;
}

void registerGrooveAlgorithmStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> roles = {TrackRole::Lead, TrackRole::Piano};
    const std::vector<ParamSpec> params = {{"amount", 0.0, 1.0, 0.6, "0 = unchanged reference; timing moves at most amount x pulse / 3"}};
    struct Def { const char* id; const char* name; const char* desc; const char* prov; };
    const Def defs[] = {
        {"gv_accent_redistribution", "Groove: accent redistribution",
         "Moves each bar's main accent of the upper layer to a seeded off-beat and softens the downbeat; timing unchanged.",
         "Syncopation and groove (Witek et al. 2014); original implementation"},
        {"gv_correlated_timing", "Groove: correlated timing",
         "Shifts every onset by a slowly drifting, bounded first-order autoregressive offset shared by simultaneous notes.",
         "Correlated microtiming (performance practice; Janata et al. 2012); original implementation"},
        {"gv_laid_back_bass", "Groove: laid-back bass",
         "Delays the lower layer (bass) by the timing bound while the upper layer stays on the grid.",
         "Laid-back feel (performance practice); original implementation"},
        {"gv_push_pull", "Groove: push-pull ensemble",
         "Upper and lower layers lean ahead of and behind the beat in opposite directions, swapping every bar.",
         "Ensemble push and pull (performance practice); original implementation"},
        {"gv_swing_curve", "Groove: swing ratio curve",
         "Off-beat half-beats are delayed by an amount that grows from straight in the first bar to the bound in the last.",
         "Swing ratio (performance practice); original implementation"},
        {"gv_ghost_variation", "Groove: ghost-note variation",
         "Adds very soft anticipations half a pulse before beats, with seeded placement varying from bar to bar.",
         "Ghost notes (performance practice); original implementation"},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "groove", roles, d.desc, d.prov, params),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV {
                        if (auto st = checkInput(in); !st) return st.error();
                        auto out = applyGrooveAlgorithm(id, grooveReference(in), in, in.param("amount"), rng);
                        if (!out) return out;
                        V v = out.value();
                        std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
                        return v;
                    });
    }
}

}  // namespace mg::gen::groovealg
