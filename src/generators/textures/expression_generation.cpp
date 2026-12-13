// MG-248 expression strategies (see expression_generation.h). Original implementation; deterministic rules only.
#include "midigenesis/generators/expression_generation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "../strategy_support.h"

namespace mg::gen::ex {

namespace {
using RV = Result<std::vector<Note>>;
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }

int barOf(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }

// Ends every note at the next onset; the last at the span end.
void legato(std::vector<Note>& v, Tick end) {
    for (std::size_t i = 0; i < v.size(); ++i) v[i].duration = (i + 1 < v.size() ? v[i + 1].start : end) - v[i].start;
}
std::vector<Note> sorted(std::vector<Note> v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}
Tick mapOnset(const StrategyInput& in, Tick t, double w) {
    int b = barOf(in, t);
    Tick bs = barStart(in, b), L = barStart(in, b + 1) - bs;
    return bs + static_cast<Tick>(std::lround(static_cast<double>(L) * w));
}
double rel(const StrategyInput& in, Tick t) {
    int b = barOf(in, t);
    Tick bs = barStart(in, b), L = barStart(in, b + 1) - bs;
    return static_cast<double>(t - bs) / static_cast<double>(L);
}
}  // namespace

double ritardandoMap(double x) { return x / 2 + x * x / 2; }
double rubatoMap(double x, double r) { return x <= 0.5 ? (1 + r) * x : (1 + r) / 2 + (1 - r) * (x - 0.5); }

int metricWeight(const Context& ctx, Tick t) {
    auto bp = ctx.timeMap.tickToBar(t);
    Tick beat = ctx.timeMap.ticksPerBeat(bp.bar);
    if (bp.tickInBar % beat != 0) return 0;
    Tick k = bp.tickInBar / beat;
    int num = ctx.timeMap.meterAtBar(bp.bar).numerator;
    if (k == 0) return 3;
    return (num == 4 && k == 2) || (num == 6 && k == 3) ? 2 : 1;
}

Result<std::vector<Note>> baseLine(const StrategyInput& in, RandomStream& rng) {
    if (in.bars < 1) return RV::fail("expr.infeasible", "expression strategies need at least one bar");
    if (in.high - in.low < kMinSpan) return RV::fail("expr.infeasible", "expression strategies need a register of at least 12 semitones");
    Tick steps = 0;
    for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
        Tick len = in.ctx.barTick(b + 1) - in.ctx.barTick(b), beat = in.ctx.timeMap.ticksPerBeat(b);
        if (beat < 2 || len / beat < 2) return RV::fail("expr.infeasible", "expression strategies need at least two beats per bar");
        steps += len / (beat / 2);
        if (steps > kMaxSteps) return RV::fail("expr.budget", "expression strategies render at most 8192 half-beat steps");
    }
    auto sp = detail::scalePitches(in);
    int P = static_cast<int>(sp.size()), r = pick(rng, sp.size());
    std::vector<Note> out;
    for (int b = 0; b < in.bars; ++b) {
        Tick bs = barStart(in, b), be = barStart(in, b + 1), h = in.ctx.timeMap.ticksPerBeat(in.startBar + b) / 2;
        for (Tick t = bs; t < be;) {
            Tick d = std::min(pick(rng, 2) == 0 ? h : 2 * h, be - t);
            if (!out.empty()) {
                int n = r + pick(rng, 5) - 2;
                if (n < 0) n = -n;
                if (n > P - 1) n = 2 * (P - 1) - n;
                r = std::clamp(n, 0, P - 1);
            }
            out.push_back({0, t, d, sp[static_cast<std::size_t>(r)], 80});
            t += d;
        }
    }
    return out;
}

Result<std::vector<Note>> expressionStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    static const char* ids[] = {"ex_phrase_crescendo", "ex_cadence_ritardando", "ex_articulation_contrast",
                                "ex_accent_shaping", "ex_rubato_compensation", "ex_ensemble_timing"};
    if (std::find_if(std::begin(ids), std::end(ids), [&](const char* x) { return id == x; }) == std::end(ids))
        return RV::fail("expr.unknown_strategy", "no expression strategy '" + id + "'");
    auto base = baseLine(in, rng);
    if (!base) return base;
    std::vector<Note> v = base.value();
    Tick t1 = barStart(in, in.bars);
    if (id == "ex_phrase_crescendo") {
        for (auto& n : v) {
            int p = barOf(in, n.start) / 2;
            Tick ps = barStart(in, 2 * p), pe = barStart(in, std::min(2 * p + 2, in.bars));
            n.velocity = 56 + static_cast<int>(std::lround(48.0 * static_cast<double>(n.start - ps) / static_cast<double>(pe - ps)));
        }
        return v;
    }
    if (id == "ex_accent_shaping") {
        for (std::size_t i = 0; i < v.size(); ++i) {
            bool peak = i > 0 && i + 1 < v.size() && v[i].pitch > v[i - 1].pitch && v[i].pitch > v[i + 1].pitch;
            v[i].velocity = 60 + 12 * metricWeight(in.ctx, v[i].start) + (peak ? 12 : 0);
        }
        return v;
    }
    if (id == "ex_articulation_contrast") {
        for (std::size_t i = 0; i < v.size(); ++i) {
            Tick slot = (i + 1 < v.size() ? v[i + 1].start : t1) - v[i].start;
            bool leg = (in.bars - 1 - barOf(in, v[i].start)) % 2 == 0;
            v[i].duration = leg ? slot : slot / 2;
            v[i].articulation = leg ? Articulation::Legato : Articulation::Staccato;
        }
        return v;
    }
    if (id == "ex_cadence_ritardando") {
        for (auto& n : v) {
            int b = barOf(in, n.start);
            if (b % 4 == 3 || b == in.bars - 1) n.start = mapOnset(in, n.start, ritardandoMap(rel(in, n.start)));
        }
        legato(v, t1);
        return v;
    }
    if (id == "ex_rubato_compensation") {
        static const double rs[3] = {0.1, 0.2, 0.3};
        std::vector<double> r;
        for (int b = 0; b < in.bars; ++b) r.push_back(rs[pick(rng, 3)]);
        for (auto& n : v) n.start = mapOnset(in, n.start, rubatoMap(rel(in, n.start), r[static_cast<std::size_t>(barOf(in, n.start))]));
        legato(v, t1);
        return v;
    }
    // ex_ensemble_timing: shared deviations on non-bar-line beats; second voice an octave below (or lowest scale pitch).
    auto sp = detail::scalePitches(in);
    std::vector<Note> acc;
    std::vector<std::pair<Tick, Tick>> dev;  // beat tick, deviation
    for (int b = 0; b < in.bars; ++b) {
        Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar + b), d = beat / 16;
        for (Tick T = barStart(in, b); T < barStart(in, b + 1); T += beat) {
            Tick delta = T == barStart(in, b) ? 0 : (pick(rng, 2) == 0 ? -d : d);
            dev.push_back({T, delta});
            int sounding = sp.front();
            for (const auto& n : base.value()) if (n.start <= T && T < n.end()) sounding = n.pitch;
            acc.push_back({0, T + delta, 0, sounding - 12 >= in.low ? sounding - 12 : sp.front(), 64});
        }
    }
    for (auto& n : v)
        for (const auto& [T, delta] : dev)
            if (n.start == T) { n.start += delta; break; }
    legato(v, t1);
    legato(acc, t1);
    v.insert(v.end(), acc.begin(), acc.end());
    return sorted(v);
}

// MG-1536: the six rules applied to given notes (a separate path: expressionStrategy above is unchanged).
Result<std::vector<Note>> shapeExpression(const std::string& id, const std::vector<Note>& notes, const StrategyInput& in, RandomStream& rng) {
    static const char* ids[] = {"ex_phrase_crescendo", "ex_cadence_ritardando", "ex_articulation_contrast",
                                "ex_accent_shaping", "ex_rubato_compensation", "ex_ensemble_timing"};
    if (std::find_if(std::begin(ids), std::end(ids), [&](const char* x) { return id == x; }) == std::end(ids))
        return RV::fail("expr.unknown_strategy", "no expression strategy '" + id + "'");
    if (in.bars < 1) return RV::fail("expr.infeasible", "expression shaping needs at least one bar");
    for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
        const Tick len = in.ctx.barTick(b + 1) - in.ctx.barTick(b), beat = in.ctx.timeMap.ticksPerBeat(b);
        if (beat < 2 || len / beat < 2) return RV::fail("expr.infeasible", "expression shaping needs at least two beats per bar");
    }
    const Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars);
    for (const auto& n : notes)
        if (n.start < t0 || n.start >= t1)
            return RV::fail("expr.outside_window", "expression shaping needs every note to start inside the given bars");
    std::vector<Note> v = notes;
    if (v.empty()) return v;
    // Time order (start, then pitch, then input position) for the rules that look at neighbours.
    std::vector<std::size_t> order(v.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return v[a].start != v[b].start ? v[a].start < v[b].start : v[a].pitch < v[b].pitch;
    });
    // Moves start and end by `map` and keeps the duration positive.
    auto retime = [&](const auto& map) {
        for (auto& n : v) {
            const Tick s = map(n.start), e = map(n.end());
            n.start = s;
            n.duration = std::max<Tick>(1, e - s);
        }
    };
    if (id == "ex_phrase_crescendo") {
        for (auto& n : v) {
            int p = barOf(in, n.start) / 2;
            Tick ps = barStart(in, 2 * p), pe = barStart(in, std::min(2 * p + 2, in.bars));
            n.velocity = 56 + static_cast<int>(std::lround(48.0 * static_cast<double>(n.start - ps) / static_cast<double>(pe - ps)));
        }
        return v;
    }
    if (id == "ex_accent_shaping") {
        std::vector<int> velocity(v.size());
        for (std::size_t k = 0; k < order.size(); ++k) {
            const Note& n = v[order[k]];
            const bool peak = k > 0 && k + 1 < order.size() && n.pitch > v[order[k - 1]].pitch && n.pitch > v[order[k + 1]].pitch;
            velocity[order[k]] = 60 + 12 * metricWeight(in.ctx, n.start) + (peak ? 12 : 0);
        }
        for (std::size_t i = 0; i < v.size(); ++i) v[i].velocity = velocity[i];
        return v;
    }
    if (id == "ex_articulation_contrast") {
        for (auto& n : v) {
            const bool leg = (in.bars - 1 - barOf(in, n.start)) % 2 == 0;
            if (!leg) n.duration = std::max<Tick>(1, n.duration / 2);
            n.articulation = leg ? Articulation::Legato : Articulation::Staccato;
        }
        return v;
    }
    if (id == "ex_cadence_ritardando") {
        retime([&](Tick t) {
            const int b = barOf(in, t);
            if (b < 0 || b >= in.bars || !(b % 4 == 3 || b == in.bars - 1)) return t;
            return mapOnset(in, t, ritardandoMap(rel(in, t)));
        });
        return v;
    }
    if (id == "ex_rubato_compensation") {
        static const double rs[3] = {0.1, 0.2, 0.3};
        std::vector<double> r;
        for (int b = 0; b < in.bars; ++b) r.push_back(rs[pick(rng, 3)]);
        retime([&](Tick t) {
            const int b = barOf(in, t);
            if (b < 0 || b >= in.bars) return t;
            return mapOnset(in, t, rubatoMap(rel(in, t), r[static_cast<std::size_t>(b)]));
        });
        return v;
    }
    // ex_ensemble_timing: shared deviations on non-bar-line beats; notes on such a beat move by it, ends stay.
    std::vector<std::pair<Tick, Tick>> dev;  // beat tick, deviation
    for (int b = 0; b < in.bars; ++b) {
        const Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar + b), d = beat / 16;
        for (Tick T = barStart(in, b); T < barStart(in, b + 1); T += beat)
            dev.push_back({T, T == barStart(in, b) ? 0 : (pick(rng, 2) == 0 ? -d : d)});
    }
    for (auto& n : v)
        for (const auto& [T, delta] : dev)
            if (n.start == T) {
                const Tick end = n.end();
                n.start += delta;
                n.duration = std::max<Tick>(1, end - n.start);
                break;
            }
    return v;
}

void registerExpressionStrategies(GeneratorRegistry& r) {
    using namespace mg::gen::detail;
    struct Def { const char* id; const char* name; const char* desc; };
    const Def defs[] = {
        {"ex_phrase_crescendo", "Phrase crescendo",
         "A seeded legato line whose velocity rises linearly from 56 towards 104 through each two-bar phrase."},
        {"ex_cadence_ritardando", "Cadence ritardando",
         "Onsets in every fourth and the last bar follow a slowing map so inter-onset gaps grow into the bar line."},
        {"ex_articulation_contrast", "Articulation contrast",
         "Bars alternate legato and staccato (half-length) notes, ending legato, with onsets unchanged."},
        {"ex_accent_shaping", "Accent shaping",
         "Velocities follow metric weight (bar line, strong beat, beat, off-beat) plus an accent on melodic peaks."},
        {"ex_rubato_compensation", "Rubato compensation",
         "Each bar stretches its first half and compresses its second by the same time, so bar lines never move."},
        {"ex_ensemble_timing", "Coordinated ensemble timing",
         "A line and an octave-lower beat voice share small seeded timing deviations off the bar lines, realigning at each bar."},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "expression", {TrackRole::Lead}, d.desc,
                                "rule-based performance shaping (cf. Friberg, Bresin and Sundberg 2006; Todd 1992); original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> { return expressionStrategy(id, in, rng); });
    }
}

// ---------------- MG-1536 helpers ----------------
bool shapesTime(const std::string& id) { return id == "ex_cadence_ritardando" || id == "ex_rubato_compensation"; }

std::vector<Note> keepTiming(const std::vector<Note>& shaped, const std::vector<Note>& original) {
    std::vector<Note> out = shaped;
    for (std::size_t i = 0; i < out.size() && i < original.size(); ++i) {
        out[i].start = original[i].start;
        out[i].duration = original[i].duration;
    }
    return out;
}

// ---------------- MG-1536 tempo map, sustain pedal, expression controller ----------------
Result<ExpressionControls> expressionControls(const std::string& id, const std::vector<Note>& shaped, const StrategyInput& in,
                                              const ExpressionControlOptions& options) {
    static const char* ids[] = {"ex_phrase_crescendo", "ex_cadence_ritardando", "ex_articulation_contrast",
                                "ex_accent_shaping", "ex_rubato_compensation", "ex_ensemble_timing"};
    if (std::find_if(std::begin(ids), std::end(ids), [&](const char* x) { return id == x; }) == std::end(ids))
        return Result<ExpressionControls>::fail("expr.unknown_strategy", "unknown expression strategy '" + id + "'");
    const Context& ctx = in.ctx;
    auto beatsIn = [&](int bar) { return static_cast<int>(ctx.timeMap.ticksPerBar(bar) / std::max<Tick>(1, ctx.timeMap.ticksPerBeat(bar))); };
    if (in.bars < 1 || beatsIn(in.startBar) < 2)
        return Result<ExpressionControls>::fail("expr.infeasible", "the window needs at least one bar of two or more beats");
    const Tick t0 = ctx.barTick(in.startBar), t1 = ctx.barTick(in.startBar + in.bars);
    ExpressionControls out;
    if (options.tempo && shapesTime(id)) {
        // The song's own tempo map is kept and scaled: at every breakpoint (the strategy's own, plus every original
        // tempo change inside the window) the new tempo is the tempo sounding there times the strategy's factor, and
        // the tempo sounding at the window end is restored there (lead 2026-12-12: never the bar-1 tempo for all).
        auto tempoAt = [&](Tick t) {
            double bpm = 120.0;
            for (const auto& tc : ctx.timeMap.tempos())
                if (tc.tick <= t) bpm = tc.bpm();
            return bpm;
        };
        std::vector<std::pair<Tick, double>> factors;  // (start tick, factor), sorted; factor holds until the next start
        Tick regionStart = t0;
        if (id == "ex_cadence_ritardando") {
            const int last = in.startBar + in.bars - 1;
            const int beats = beatsIn(last);
            const Tick beat = ctx.timeMap.ticksPerBeat(last);
            regionStart = ctx.barTick(last);
            for (int k = 1; k <= beats; ++k)
                factors.push_back({regionStart + (k - 1) * beat, 1.0 - kRitardDepth * ritardandoMap(static_cast<double>(k) / beats)});
        } else {
            for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
                const Tick a = ctx.barTick(b), c = ctx.barTick(b + 1);
                factors.push_back({a, 1.0 / (1.0 + kRubato)});
                factors.push_back({a + (c - a) / 2, 1.0 / (1.0 - kRubato)});
            }
        }
        auto factorAt = [&](Tick t) {
            double f = 1.0;
            for (const auto& [start, v] : factors)
                if (start <= t) f = v;
            return f;
        };
        std::vector<Tick> points;
        for (const auto& [start, v] : factors) points.push_back(start);
        for (const auto& tc : ctx.timeMap.tempos())
            if (tc.tick > regionStart && tc.tick < t1) points.push_back(tc.tick);
        std::stable_sort(points.begin(), points.end());
        points.erase(std::unique(points.begin(), points.end()), points.end());
        for (Tick t : points) out.tempos.push_back({t, TempoChange::microsFromBpm(tempoAt(t) * factorAt(t))});
        out.tempos.push_back({t1, TempoChange::microsFromBpm(tempoAt(t1))});
    }
    if (options.pedal) {
        std::vector<Tick> changes;
        for (const auto& ch : ctx.chords)
            if (ch.start >= t0 && ch.start < t1) changes.push_back(ch.start);
        if (changes.empty())
            for (int b = in.startBar; b < in.startBar + in.bars; ++b) changes.push_back(ctx.barTick(b));
        std::stable_sort(changes.begin(), changes.end());
        changes.erase(std::unique(changes.begin(), changes.end()), changes.end());
        for (Tick t : changes) {
            const Tick down = std::min<Tick>(t + std::max<Tick>(1, ctx.timeMap.ppq() / 8), t1);
            out.controls.push_back({t, ControlType::ControlChange, kPedalController, 0});
            if (down < t1) out.controls.push_back({down, ControlType::ControlChange, kPedalController, 127});
        }
        out.controls.push_back({t1, ControlType::ControlChange, kPedalController, 0});
    }
    if (options.expression) {
        int previous = -1;
        for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
            const Tick beat = ctx.beatTicks(b);
            for (int k = 0; k < beatsIn(b); ++k) {
                const Tick a = ctx.barTick(b) + k * beat, c = a + beat;
                long sum = 0, count = 0;
                for (const auto& n : shaped)
                    if (n.start >= a && n.start < c) {
                        sum += n.velocity;
                        ++count;
                    }
                if (count == 0) continue;
                const int value = std::clamp(static_cast<int>(std::lround(static_cast<double>(sum) / static_cast<double>(count))), 1, 127);
                if (value != previous) out.controls.push_back({a, ControlType::ControlChange, kExpressionController, value});
                previous = value;
            }
        }
    }
    std::stable_sort(out.controls.begin(), out.controls.end(),
                     [](const ControlEvent& x, const ControlEvent& y) { return x.tick != y.tick ? x.tick < y.tick : x.a < y.a; });
    return out;
}

}  // namespace mg::gen::ex
