// MG-249 transition strategies (see transition_generation.h). Original implementation of general transition devices.
#include "midigenesis/generators/transition_generation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "strategy_support.h"

namespace mg::gen::tr {

namespace {
using RV = Result<std::vector<Note>>;
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
template <class T> const T& pickFrom(RandomStream& rng, const std::vector<T>& v) { return v[static_cast<std::size_t>(pick(rng, v.size()))]; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
int barOf(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }
Tick halfAt(const StrategyInput& in, Tick t) { return in.ctx.timeMap.ticksPerBeat(in.startBar + barOf(in, t)) / 2; }
Note mk(Tick start, Tick duration, int pitch, int velocity) { return {0, start, duration, pitch, velocity}; }
std::vector<Note> sorted(std::vector<Note> v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}
bool sharesPc(const std::vector<int>& a, const std::vector<int>& b) {
    for (int x : a) if (std::find(b.begin(), b.end(), x) != b.end()) return true;
    return false;
}
int reflect(int n, int lo, int hi) {
    if (n < lo) n = lo + (lo - n);
    if (n > hi) n = hi - (n - hi);
    return std::clamp(n, lo, hi);
}

// Melodic body: legato from the span start to ws, notes of 1 or 2 half beats truncated at bar lines and ws, rank
// steps -1..+1 reflected, velocity 80. Returns the last rank in `rank`.
std::vector<Note> bodyLine(const StrategyInput& in, const std::vector<int>& sp, Tick ws, RandomStream& rng, int& rank) {
    int P = static_cast<int>(sp.size());
    rank = pick(rng, sp.size());
    std::vector<Note> out;
    for (Tick t = barStart(in, 0); t < ws;) {
        Tick h = halfAt(in, t), be = std::min(barStart(in, barOf(in, t) + 1), ws);
        Tick d = std::min(pick(rng, 2) == 0 ? h : 2 * h, be - t);
        if (!out.empty()) rank = reflect(rank + pick(rng, 3) - 1, 0, P - 1);
        out.push_back(mk(t, d, sp[static_cast<std::size_t>(rank)], 80));
        t += d;
    }
    return out;
}
}  // namespace

Result<Tick> windowStart(const StrategyInput& in) {
    double w = in.params.count("window_bars") ? in.param("window_bars") : 1.0;
    if (w != std::floor(w) || w < 1 || w > kMaxWindowBars)
        return Result<Tick>::fail("transition.infeasible", "window_bars must be an integer from 1 to 4");
    int W = static_cast<int>(w);
    if (W >= in.bars) return Result<Tick>::fail("transition.infeasible", "the transition window must leave at least one body bar");
    return barStart(in, in.bars - W);
}

std::vector<int> arrivalChord(const StrategyInput& in) {
    if (const ChordEvent* ch = in.ctx.chordAt(barStart(in, in.bars)); ch && !ch->pitchClasses.empty()) return ch->pitchClasses;
    auto s = in.ctx.scale();
    std::size_t n = s.intervals.size();
    return {theory::pc(in.ctx.key.tonic), theory::pc(in.ctx.key.tonic + s.intervals[2 % n]), theory::pc(in.ctx.key.tonic + s.intervals[4 % n])};
}

std::vector<std::vector<int>> pivotTriads(const StrategyInput& in, Tick ws) {
    auto s = in.ctx.scale();
    std::size_t n = s.intervals.size();
    auto before = detail::chordPcs(in, ws - 1), arr = arrivalChord(in);
    std::vector<std::vector<int>> out;
    for (std::size_t d = 0; d < n; ++d) {
        std::vector<int> t = {theory::pc(in.ctx.key.tonic + s.intervals[d]), theory::pc(in.ctx.key.tonic + s.intervals[(d + 2) % n]),
                              theory::pc(in.ctx.key.tonic + s.intervals[(d + 4) % n])};
        if (sharesPc(t, before) && sharesPc(t, arr)) out.push_back(t);
    }
    return out;
}

Result<std::vector<Note>> transitionStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    static const char* ids[] = {"tr_pivot_bridge", "tr_rhythmic_thinning", "tr_motif_pickup", "tr_drum_fill",
                                "tr_dropout", "tr_register_sweep", "tr_energy_ramp"};
    if (std::find_if(std::begin(ids), std::end(ids), [&](const char* x) { return id == x; }) == std::end(ids))
        return RV::fail("transition.unknown_strategy", "no transition strategy '" + id + "'");
    auto wsr = windowStart(in);
    if (!wsr) return wsr.error();
    Tick ws = wsr.value(), t0 = barStart(in, 0), t1 = barStart(in, in.bars);
    bool drums = id == "tr_drum_fill";
    if (!drums && in.high - in.low < kMinSpan) return RV::fail("transition.infeasible", "transition strategies need a register of at least 12 semitones");
    Tick steps = 0;
    for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
        Tick len = in.ctx.barTick(b + 1) - in.ctx.barTick(b), beat = in.ctx.timeMap.ticksPerBeat(b);
        if (beat < 4 || len / beat < 2) return RV::fail("transition.infeasible", "transition strategies need at least two beats per bar");
        steps += len / (beat / 2);
        if (steps > kMaxSteps) return RV::fail("transition.budget", "transition strategies render at most 8192 half-beat steps");
    }
    auto sp = detail::scalePitches(in);
    int P = static_cast<int>(sp.size());
    Tick h = halfAt(in, ws), q = h / 2;

    if (drums) {
        std::vector<Note> out;
        for (int b = 0; barStart(in, b) < ws; ++b) {
            Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar + b), hb = beat / 2;
            for (Tick t = barStart(in, b); t < barStart(in, b + 1); t += hb) {
                out.push_back(mk(t, hb, 42, pick(rng, 2) == 0 ? 60 : 80));
                Tick off = t - barStart(in, b);
                if (off % beat == 0) {
                    bool strong = detail::strongBeat(in.ctx.timeMap, in.startBar + b, static_cast<int>(off / beat));
                    out.push_back(mk(t, hb, strong ? 36 : 38, strong ? 100 : 90));
                }
            }
        }
        int M = static_cast<int>((t1 - ws) / q);
        for (int j = 0; j < M; ++j) out.push_back(mk(ws + j * q, q, kToms[(6 * j) / M], 70 + (50 * j) / M));
        return sorted(out);
    }

    if (id == "tr_dropout") {
        int half = P / 2;
        std::vector<Note> out;
        int r = half + pick(rng, static_cast<std::size_t>(P - half));
        for (Tick t = t0; t < ws; t += halfAt(in, t)) {
            if (t > t0) r = reflect(r + pick(rng, 3) - 1, half, P - 1);
            out.push_back(mk(t, halfAt(in, t), sp[static_cast<std::size_t>(r)], 88));
        }
        for (int b = 0; b < in.bars; ++b) {
            Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar + b);
            for (Tick t = barStart(in, b); t < barStart(in, b + 1); t += beat) {
                auto pcs = detail::chordPcs(in, t);
                std::vector<int> ct, all;
                for (int k = 0; k < half; ++k) {
                    all.push_back(sp[static_cast<std::size_t>(k)]);
                    if (detail::hasPc(pcs, sp[static_cast<std::size_t>(k)])) ct.push_back(sp[static_cast<std::size_t>(k)]);
                }
                out.push_back(mk(t, beat, pickFrom(rng, ct.empty() ? all : ct), 72));
            }
        }
        return sorted(out);
    }

    int rank = 0;
    std::vector<Note> body = bodyLine(in, sp, ws, rng, rank), win;
    if (id == "tr_pivot_bridge") {
        auto cands = pivotTriads(in, ws);
        if (cands.empty()) return RV::fail("transition.infeasible", "no diatonic pivot triad shares a tone with both chords");
        auto P3 = pickFrom(rng, cands);
        auto arr = arrivalChord(in);
        for (Tick t = ws; t < t1;) {
            Tick hh = halfAt(in, t);
            bool last = t + hh >= t1;
            std::vector<int> c;
            for (int p : sp) if (detail::hasPc(P3, p) && (!last || detail::hasPc(arr, p))) c.push_back(p);
            win.push_back(mk(t, hh, pickFrom(rng, c), 80));
            t += hh;
        }
    } else if (id == "tr_rhythmic_thinning") {
        Tick t = ws;
        for (std::size_t j = 0; t < t1; ++j) {
            Tick d = std::min((Tick{1} << (j / 2)) * h, t1 - t);
            rank = reflect(rank + pick(rng, 3) - 1, 0, P - 1);
            win.push_back(mk(t, d, sp[static_cast<std::size_t>(rank)], 80));
            t += d;
        }
    } else if (id == "tr_motif_pickup") {
        std::size_t k = 0;
        Tick sum = 0;
        for (std::size_t c = 4; c >= 2 && k == 0; --c) {
            if (c > body.size()) continue;
            Tick s = 0;
            for (std::size_t i = 0; i < c; ++i) s += body[i].duration;
            if (s <= t1 - ws - h) { k = c; sum = s; }
        }
        if (k == 0) return RV::fail("transition.infeasible", "no motif pickup fits the window with a half-beat rest");
        std::vector<int> m;
        for (std::size_t i = 0; i < k; ++i) m.push_back(static_cast<int>(std::find(sp.begin(), sp.end(), body[i].pitch) - sp.begin()));
        int root = arrivalChord(in).front(), lo = *std::min_element(m.begin(), m.end()), hi = *std::max_element(m.begin(), m.end());
        std::vector<int> offsets;
        for (int R = 0; R < P; ++R) {
            if (theory::pc(sp[static_cast<std::size_t>(R)]) != theory::pc(root)) continue;
            for (int s : {-1, 1}) {
                int o = R + s - m.back();
                if (lo + o >= 0 && hi + o <= P - 1) offsets.push_back(o);
            }
        }
        if (offsets.empty()) return RV::fail("transition.infeasible", "no transposition of the motif approaches the arrival root inside the register");
        int o = pickFrom(rng, offsets);
        Tick t = t1 - sum;
        for (std::size_t i = 0; i < k; ++i) {
            win.push_back(mk(t, body[i].duration, sp[static_cast<std::size_t>(m[i] + o)], 80));
            t += body[i].duration;
        }
    } else if (id == "tr_register_sweep") {
        int M = static_cast<int>((t1 - ws) / h), n = std::min(M, P);
        bool up = pick(rng, 2) == 0;
        Tick t = ws;
        for (int j = 0; j < n; ++j) {
            Tick d = j == 0 ? (M - n + 1) * h : h;
            int r = up ? P - n + j : n - 1 - j;
            win.push_back(mk(t, d, sp[static_cast<std::size_t>(r)], 80));
            t += d;
        }
    } else {  // tr_energy_ramp
        int M = static_cast<int>((t1 - ws) / q), r = pick(rng, sp.size());
        for (int j = 0; j < M; ++j) {
            if (j > 0) r = std::min(P - 1, r + pick(rng, 2));
            win.push_back(mk(ws + j * q, q, sp[static_cast<std::size_t>(r)], 60 + (60 * (j + 1)) / M));
        }
    }
    body.insert(body.end(), win.begin(), win.end());
    return body;
}

void registerTransitionStrategies(GeneratorRegistry& r) {
    using namespace mg::gen::detail;
    struct Def { const char* id; const char* name; TrackRole role; const char* desc; };
    const Def defs[] = {
        {"tr_pivot_bridge", "Harmonic pivot bridge", TrackRole::Lead,
         "The window outlines one diatonic triad shared with the chord before it and the arrival chord, ending on an arrival tone."},
        {"tr_rhythmic_thinning", "Rhythmic thinning", TrackRole::Lead,
         "Window inter-onset gaps double every two notes (1, 1, 2, 2, 4, 4 half beats) into the boundary."},
        {"tr_motif_pickup", "Motif pickup", TrackRole::Lead,
         "After a rest the opening motif's rhythm and steps return as a pickup ending a step from the arrival root."},
        {"tr_drum_fill", "Drum fill", TrackRole::Drums,
         "A hi-hat, bass drum and snare groove, then a quarter-beat tom fill descending high to low with rising velocity."},
        {"tr_dropout", "Dropout", TrackRole::Lead,
         "A beat foundation under a half-beat upper line; in the window the upper line drops out and the foundation continues."},
        {"tr_register_sweep", "Register sweep", TrackRole::Lead,
         "A stepwise scale run through the window ending on the top or bottom of the register at the boundary."},
        {"tr_energy_ramp", "Energy ramp", TrackRole::Lead,
         "Quarter-beat notes with velocities rising to 120 and a pitch line that never falls, building into the boundary."},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "transition", {d.role}, d.desc,
                                "general section-transition devices with an exact window (cf. McAdams, Goodchild and Soden 2022); original implementation",
                                {{"window_bars", 1.0, 4.0, 1.0, "transition window length in whole bars before the boundary"}}),
                    [id](const StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> { return transitionStrategy(id, in, rng); });
    }
}

std::vector<std::string> boundaryTransitionRules() {
    return {"transition.pickup_approach", "transition.pickup_end", "transition.fill_ramp"};
}

// MG-766 (R6-201): see the header. Original implementation of two general devices (approach-tone pickup, crescendo fill).
void applyBoundaryTransition(std::vector<Note>& notes, const FormCue& form, const Context& ctx, Tick cellStart, Tick cellEnd,
                             TrackRole role, int low, int high) {
    if (form.sectionIndex < 0 || form.sectionIndex + 1 >= form.sectionCount || cellStart >= cellEnd || notes.empty()) return;
    const Tick w = std::max(cellStart, ctx.barTick(ctx.timeMap.tickToBar(cellEnd - 1).bar));
    std::vector<std::size_t> window;
    for (std::size_t i = 0; i < notes.size(); ++i)
        if (notes[i].start >= w && notes[i].start < cellEnd) window.push_back(i);
    if (window.empty()) return;
    if (role == TrackRole::Drums || role == TrackRole::Percussion) {  // transition.fill_ramp
        std::stable_sort(window.begin(), window.end(), [&](std::size_t a, std::size_t b) {
            return notes[a].start != notes[b].start ? notes[a].start < notes[b].start : notes[a].pitch < notes[b].pitch;
        });
        int v = 0;
        for (std::size_t i : window) {
            v = std::max(v, notes[i].velocity);
            notes[i].velocity = v;
        }
        return;
    }
    for (const auto& cue : form.cadences)
        if (cue.end == cellEnd) return;  // a declared cadence ends at the boundary: its shaping is kept
    std::size_t last = window.front();
    for (std::size_t i : window)
        if (notes[i].start > notes[last].start || (notes[i].start == notes[last].start && notes[i].pitch > notes[last].pitch)) last = i;
    const ChordEvent* chord = ctx.chordAt(cellEnd);
    const int root = chord ? ((chord->root % 12) + 12) % 12 : ((ctx.key.tonic % 12) + 12) % 12;
    const std::vector<int> pcs = theory::scalePitchClasses(ctx.key.tonic, ctx.scale());
    auto inScalePc = [&](int pc) { return std::find(pcs.begin(), pcs.end(), pc) != pcs.end(); };
    int above = -1, below = -1;
    for (int d = 1; d < 12 && above < 0; ++d)
        if (inScalePc((root + d) % 12)) above = (root + d) % 12;
    for (int d = 1; d < 12 && below < 0; ++d)
        if (inScalePc((root - d + 12) % 12)) below = (root - d + 12) % 12;
    Note& n = notes[last];
    auto taken = [&](int p) {
        for (std::size_t i = 0; i < notes.size(); ++i)
            if (i != last && notes[i].start == n.start && notes[i].pitch == p) return true;
        return false;
    };
    int best = -1;
    for (int p = std::max(0, low); p <= std::min(127, high); ++p) {
        const int pc = p % 12;
        if ((pc != above && pc != below) || pc == root || taken(p)) continue;
        if (best < 0 || std::abs(p - n.pitch) < std::abs(best - n.pitch)) best = p;  // ascending scan: ties keep the lower pitch
    }
    if (best < 0) return;
    n.pitch = best;                     // transition.pickup_approach
    n.duration = cellEnd - n.start;     // transition.pickup_end
}

}  // namespace mg::gen::tr
