// MG-1063 rhythm guide, guided bass bi_kick_guided/1 and swing (see rhythm_guide.h). Original implementation.
#include "midigenesis/generators/rhythm_guide.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "midigenesis/generators/bass_interaction.h"

namespace mg::gen {

namespace {
using V = std::vector<Note>;

bool onBeat(const TimeMap& tm, Tick t) {
    const auto pos = tm.tickToBar(t);
    const Tick beat = tm.ticksPerBeat(pos.bar);
    return beat > 0 && pos.tickInBar % beat == 0;
}
}  // namespace

Result<RhythmGuide> makeRhythmGuide(const std::vector<Note>& notes, const TimeMap& tm, Tick spanStart, Tick spanEnd) {
    using R = Result<RhythmGuide>;
    if (spanStart < 0 || spanEnd <= spanStart) return R::fail("rhythm_guide.bad_span", "the guide span must satisfy 0 <= start < end");
    std::map<Tick, int> loudest;
    for (const auto& n : notes) {
        if (n.start < 0) return R::fail("rhythm_guide.bad_tick", "a guide source note starts before tick 0");
        if (n.pitch != 35 && n.pitch != 36) continue;
        if (n.start < spanStart || n.start >= spanEnd) continue;
        auto [it, fresh] = loudest.emplace(n.start, n.velocity);
        if (!fresh) it->second = std::max(it->second, n.velocity);
    }
    if (loudest.empty()) return R::fail("rhythm_guide.empty", "no kick note (pitch 35 or 36) starts inside the guide span");
    RhythmGuide g;
    g.spanStart = spanStart;
    g.spanEnd = spanEnd;
    for (const auto& [t, v] : loudest) g.onsets.push_back({t, v, onBeat(tm, t) || v >= kGuideAccentVelocity});
    return g;
}

Result<std::vector<Note>> guidedBass(const RhythmGuide& guide, const StrategyInput& in, const GuidedBassControls& controls, RandomStream& rng) {
    using R = Result<V>;
    auto ok01 = [](double x) { return std::isfinite(x) && x >= 0.0 && x <= 1.0; };
    if (!ok01(controls.energy) || !ok01(controls.space)) return R::fail("rhythm_guide.bad_control", "energy and space must lie in 0..1");
    if (in.bars < bassint::kMinBars) return R::fail("bass_interaction.infeasible", "bass interaction needs at least two bars");
    if (in.high - in.low < bassint::kMinSpan) return R::fail("bass_interaction.infeasible", "bass interaction needs a register of at least 15 semitones");
    const Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
    if (guide.spanStart != t0 || guide.spanEnd != t1) return R::fail("rhythm_guide.span_mismatch", "the guide span differs from the bass span");
    std::map<Tick, const GuideOnset*> at;
    for (const auto& o : guide.onsets) at[o.tick] = &o;

    struct Ev { Tick t; bool shared; };
    V out;
    std::vector<bool> sharedFlag;
    int prev = bassint::nearestPitchOfClass(in.low + (in.high - in.low) / 3, bassint::chordRootClass(in, t0), in.low, in.high);
    const int sharedLift = static_cast<int>(std::lround(10.0 * (controls.energy - 0.5)));
    const int compVel = 70 + static_cast<int>(std::lround(20.0 * controls.energy));
    for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
        const Tick bs = in.ctx.barTick(b), be = in.ctx.barTick(b + 1), beat = in.ctx.timeMap.ticksPerBeat(b), h = beat / 2;
        std::vector<Ev> ev;
        for (auto it = at.lower_bound(bs); it != at.end() && it->first < be; ++it) {
            const GuideOnset& o = *it->second;
            if (o.accent || !rng.chance(controls.space)) ev.push_back({o.tick, true});
        }
        std::vector<Tick> free;
        if (h > 0)
            for (Tick t = bs + h; t < be; t += beat)
                if (!at.count(t)) free.push_back(t);
        std::size_t count = 0;
        if (controls.energy > 0 && !free.empty())
            count = std::min(free.size(), std::max<std::size_t>(1, static_cast<std::size_t>(std::lround(controls.energy * static_cast<double>(free.size())))));
        rng.shuffle(free);
        free.resize(count);
        for (Tick t : free) ev.push_back({t, false});
        std::sort(ev.begin(), ev.end(), [](const Ev& x, const Ev& y) { return x.t < y.t; });
        for (const auto& e : ev) {
            int p, v;
            if (e.shared) {
                p = bassint::nearestPitchOfClass(prev, bassint::chordRootClass(in, e.t), in.low, in.high);
                v = (e.t == bs ? 100 : 92) + sharedLift;
            } else {
                p = bassint::seededChordToneNear(in, e.t, prev, 7, rng);
                v = compVel;
            }
            out.push_back({0, e.t, 0, p, std::clamp(v, 1, 127)});
            sharedFlag.push_back(e.shared);
            prev = p;
        }
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        const Tick next = i + 1 < out.size() ? out[i + 1].start : t1;
        const Tick beat = in.ctx.timeMap.ticksPerBeat(in.ctx.timeMap.tickToBar(out[i].start).bar);
        const Tick cap = sharedFlag[i] ? beat : std::max<Tick>(1, beat / 2);
        out[i].duration = std::max<Tick>(1, std::min(next - out[i].start, cap));
    }
    return out;
}

Result<std::vector<Note>> swingNotes(const std::vector<Note>& notes, const TimeMap& tm, double ratio) {
    using R = Result<V>;
    if (!std::isfinite(ratio) || ratio < 0.5 || ratio > 0.75) return R::fail("rhythm.swing_ratio", "the swing ratio must lie in 0.5..0.75");
    V out = notes;
    for (auto& n : out) {
        if (n.start < 0) return R::fail("rhythm.bad_tick", "a note starts before tick 0");
        const auto pos = tm.tickToBar(n.start);
        const Tick beat = tm.ticksPerBeat(pos.bar);
        if (beat <= 0 || beat % 2 != 0 || pos.tickInBar % beat != beat / 2) continue;
        const Tick moved = n.start - beat / 2 + static_cast<Tick>(std::llround(static_cast<double>(beat) * ratio));
        const Tick end = n.start + n.duration;
        n.start = moved;
        if (end > moved) n.duration = end - moved;
    }
    return out;
}

}  // namespace mg::gen
