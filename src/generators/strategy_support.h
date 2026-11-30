#pragma once
// Private helpers shared by the round-2 melody strategy modules (MG-222..MG-225). Not installed; no Qt.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::detail {

using theory::pc;

inline Tick spanStart(const StrategyInput& in) { return in.ctx.barTick(in.startBar); }
inline Tick spanEnd(const StrategyInput& in) { return in.ctx.barTick(in.startBar + in.bars); }

// Strong beats: bar downbeat; plus beat 3 of four-beat bars and beat 4 of six-beat (compound duple) bars.
inline bool strongBeat(const TimeMap& tm, int bar, int beatIndex) {
    auto m = tm.meterAtBar(bar);
    return beatIndex == 0 || (m.numerator == 4 && beatIndex == 2) || (m.numerator == 6 && beatIndex == 3);
}

struct Beat { Tick start; Tick duration; int bar; int index; bool strong; };
inline std::vector<Beat> beatGrid(const StrategyInput& in) {
    std::vector<Beat> v;
    for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
        auto m = in.ctx.timeMap.meterAtBar(b);
        Tick beat = in.ctx.timeMap.ticksPerBeat(b), bar0 = in.ctx.barTick(b);
        for (int k = 0; k < m.numerator; ++k) v.push_back({bar0 + k * beat, beat, b, k, strongBeat(in.ctx.timeMap, b, k)});
    }
    return v;
}

inline std::vector<int> scalePitches(const StrategyInput& in) {
    std::vector<int> v;
    auto s = in.ctx.scale();
    for (int p = std::max(0, in.low); p <= std::min(127, in.high); ++p) if (theory::inScale(p, in.ctx.key.tonic, s)) v.push_back(p);
    return v;
}

// Chord pitch classes at t, or the key's tonic triad (scale degrees 1-3-5) without harmony.
inline std::vector<int> chordPcs(const StrategyInput& in, Tick t) {
    if (const ChordEvent* ch = in.ctx.chordAt(t); ch && !ch->pitchClasses.empty()) return ch->pitchClasses;
    auto s = in.ctx.scale();
    std::vector<int> v;
    for (std::size_t d : {std::size_t(0), std::size_t(2), std::size_t(4)}) v.push_back(pc(in.ctx.key.tonic + s.intervals[d % s.intervals.size()]));
    return v;
}
inline bool hasPc(const std::vector<int>& pcs, int pitch) { return std::find(pcs.begin(), pcs.end(), pc(pitch)) != pcs.end(); }
inline std::vector<int> filterPcs(const std::vector<int>& cands, const std::vector<int>& pcs) {
    std::vector<int> v;
    for (int p : cands) if (hasPc(pcs, p)) v.push_back(p);
    return v;
}
inline std::vector<int> withPc(const std::vector<int>& cands, int pitchClass) { return filterPcs(cands, {pc(pitchClass)}); }

// Degree index across octaves relative to the key tonic (tonic of the octave containing pitch = 0 mod size).
inline int degreeIndex(const StrategyInput& in, int pitch) {
    auto s = in.ctx.scale();
    int rel = pitch - in.ctx.key.tonic;
    int oct = rel >= 0 ? rel / 12 : -((-rel + 11) / 12);
    int d = theory::degreeOf(pitch, in.ctx.key.tonic, s);
    return d < 0 ? -1000000 : oct * static_cast<int>(s.intervals.size()) + d;
}
inline int pitchOfDegree(const StrategyInput& in, int degree) {
    return theory::degreeToPitch(degree, in.ctx.key.tonic, in.ctx.scale());  // degree 0 = tonic in MIDI octave 0
}
inline int dominantPc(const StrategyInput& in) {
    auto s = in.ctx.scale();
    return pc(in.ctx.key.tonic + (s.intervals.size() >= 5 ? s.intervals[4] : 7));
}
inline int scaleSize(const StrategyInput& in) { return static_cast<int>(in.ctx.scale().intervals.size()); }

// Sorts candidates by distance to target (ties: lower pitch first) for deterministic anchor choice.
inline std::vector<int> byDistance(std::vector<int> cands, int target) {
    std::stable_sort(cands.begin(), cands.end(), [&](int a, int b) { int da = std::abs(a - target), db = std::abs(b - target); return da != db ? da < db : a < b; });
    return cands;
}

inline StrategyInfo makeInfo(std::string id, std::string name, std::string category, std::vector<TrackRole> roles, std::string description,
                             std::string provenance, std::vector<ParamSpec> params = {}) {
    return {std::move(id), std::move(name), 1, std::move(category), std::move(roles), std::move(description), std::move(provenance), std::move(params)};
}
inline void addStrategy(GeneratorRegistry& r, StrategyInfo info, StrategyFn fn) {
    auto st = r.add(std::move(info), std::move(fn));
    if (!st) throw std::logic_error("catalog registration failed: " + st.error().message);
}

}  // namespace mg::gen::detail
