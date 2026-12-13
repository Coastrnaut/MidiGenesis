// MG-1063 rhythm guide, guided bass bi_kick_guided/1 and swing (see rhythm_guide.h). Original implementation.
#include "midigenesis/generators/rhythm_guide.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>

#include "midigenesis/generators/bass_interaction.h"
#include "midigenesis/generators/generators.h"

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

// ---------------- MG-1064 (F18-b) ----------------
double velocityCurveFactor(const VelocityCurve& curve, Tick t) {
    const auto& p = curve.points;
    if (p.empty()) return 1.0;
    if (t <= p.front().tick) return p.front().factor;
    if (t >= p.back().tick) return p.back().factor;
    for (std::size_t i = 1; i < p.size(); ++i)
        if (t < p[i].tick) {
            const double x = double(t - p[i - 1].tick) / double(p[i].tick - p[i - 1].tick);
            return p[i - 1].factor + (p[i].factor - p[i - 1].factor) * x;
        }
    return p.back().factor;
}

Result<Composition> applyVelocityCurve(const Composition& c, const VelocityCurve& curve, ExpressionReport* report) {
    using R = Result<Composition>;
    const auto& p = curve.points;
    if (p.empty()) return R::fail("dynamics.bad_curve", "the curve has no breakpoint");
    for (std::size_t i = 0; i < p.size(); ++i) {
        if (p[i].tick < 0) return R::fail("dynamics.bad_curve", "a breakpoint tick is negative");
        if (!(p[i].factor >= 0.25 && p[i].factor <= 2.0)) return R::fail("dynamics.bad_curve", "a breakpoint factor is outside 0.25..2.0");
        if (i && p[i].tick <= p[i - 1].tick) return R::fail("dynamics.bad_curve", "breakpoint ticks must strictly increase");
    }
    if (curve.spanEnd <= p.front().tick) return R::fail("dynamics.bad_curve", "the span end must be after the first breakpoint");
    if (curve.tracks.empty()) return R::fail("dynamics.bad_track", "no target track");
    for (int ti : curve.tracks) {
        if (ti < 0 || ti >= static_cast<int>(c.tracks.size())) return R::fail("dynamics.bad_track", "target track " + std::to_string(ti) + " does not exist");
        const auto& t = c.tracks[static_cast<std::size_t>(ti)];
        if (t.locked) return R::fail("dynamics.locked_track", "target track '" + t.name + "' is locked");
        int zeros = 0;
        const Note* first = nullptr;
        for (const auto& n : t.notes)
            if (n.velocity <= 0) {
                if (!first) first = &n;
                ++zeros;
            }
        if (first)
            return R::fail("dynamics.zero_velocity", "track '" + t.name + "' note " + std::to_string(first->id) + " at tick " + std::to_string(first->start) +
                                                         " has velocity 0 (" + std::to_string(zeros) + " such notes)");
    }
    Composition out = c;
    ExpressionReport rep;
    std::vector<bool> done(out.tracks.size(), false);
    for (int ti : curve.tracks) {
        if (done[static_cast<std::size_t>(ti)]) continue;
        done[static_cast<std::size_t>(ti)] = true;
        for (auto& n : out.tracks[static_cast<std::size_t>(ti)].notes) {
            if (n.start < p.front().tick || n.start >= curve.spanEnd) continue;
            if (n.locked) {
                ++rep.lockedSkipped;
                continue;
            }
            const long v = std::lround(n.velocity * velocityCurveFactor(curve, n.start));
            const int cv = static_cast<int>(std::clamp<long>(v, 1, 127));
            if (cv != v) ++rep.clamped;
            n.velocity = cv;
            ++rep.edited;
        }
    }
    if (report) *report = rep;
    return out;
}

Result<Composition> applyArticulation(const Composition& c, const ArticulationRequest& r, ExpressionReport* report) {
    using R = Result<Composition>;
    if (r.track < 0 || r.track >= static_cast<int>(c.tracks.size())) return R::fail("articulation.bad_track", "target track " + std::to_string(r.track) + " does not exist");
    const auto& src = c.tracks[static_cast<std::size_t>(r.track)];
    if (src.locked) return R::fail("articulation.locked_track", "target track '" + src.name + "' is locked");
    if (r.spanStart < 0 || r.spanEnd <= r.spanStart) return R::fail("articulation.bad_span", "the span must satisfy 0 <= start < end");
    if (r.kind == ArticulationKind::Staccato && !(r.ratio > 0.0 && r.ratio <= 1.0)) return R::fail("articulation.bad_ratio", "the staccato ratio must be in (0, 1]");
    if (r.kind == ArticulationKind::Legato && (r.overlap < 0 || r.overlap > 60)) return R::fail("articulation.bad_overlap", "the legato overlap must be 0..60 ticks");
    Composition out = c;
    auto& notes = out.tracks[static_cast<std::size_t>(r.track)].notes;
    std::vector<Tick> onsets;
    for (const auto& n : src.notes) onsets.push_back(n.start);
    std::sort(onsets.begin(), onsets.end());
    onsets.erase(std::unique(onsets.begin(), onsets.end()), onsets.end());
    std::map<int, std::vector<Tick>> byPitch;
    for (const auto& n : src.notes) byPitch[n.pitch].push_back(n.start);
    for (auto& [pitch, v] : byPitch) std::sort(v.begin(), v.end());
    ExpressionReport rep;
    for (auto& n : notes) {
        if (n.start < r.spanStart || n.start >= r.spanEnd) continue;
        if (n.locked) {
            ++rep.lockedSkipped;
            continue;
        }
        if (r.kind == ArticulationKind::Staccato) {
            n.duration = std::max<Tick>(1, static_cast<Tick>(std::lround(double(n.duration) * r.ratio)));
            n.articulation = Articulation::Staccato;
        } else {
            auto it = std::upper_bound(onsets.begin(), onsets.end(), n.start);
            Tick end = it != onsets.end() ? *it + r.overlap : r.spanEnd;
            const auto& same = byPitch[n.pitch];
            auto js = std::upper_bound(same.begin(), same.end(), n.start);
            if (js != same.end()) end = std::min(end, *js);
            end = std::min(end, r.spanEnd);
            n.duration = std::max<Tick>(1, end - n.start);
            n.articulation = Articulation::Legato;
        }
        ++rep.edited;
    }
    if (report) *report = rep;
    return out;
}

// ---------------- MG-1065 (F18-c) ----------------
namespace {
// Group starts (offsets in the bar) after the per-bar meter check of every bar in `barsToCheck`.
Result<std::vector<Tick>> additiveStarts(const std::vector<int>& groups, Tick unit, const TimeMap& tm, const std::vector<int>& barsToCheck) {
    using R = Result<std::vector<Tick>>;
    if (groups.empty()) return R::fail("gen.bad_meter", "additive groups must not be empty");
    if (unit <= 0) return R::fail("gen.bad_meter", "the additive unit must be positive");
    auto starts = additiveMeter(groups, unit);
    if (!starts) return starts;
    Tick total = 0;
    for (int g : groups) total += g * unit;
    for (int b : barsToCheck)
        if (tm.ticksPerBar(b) != total)
            return R::fail("rhythm.meter_mismatch", "bar " + std::to_string(b) + " is " + std::to_string(tm.ticksPerBar(b)) + " ticks but the groups fill " +
                                                        std::to_string(total) + " ticks; no 4/4 fallback");
    return starts;
}
}  // namespace

Result<std::vector<Note>> additiveDrumPattern(const AdditiveDrumSpec& spec, const TimeMap& tm) {
    using R = Result<std::vector<Note>>;
    if (spec.startBar < 0 || spec.bars < 1) return R::fail("rhythm.bad_span", "startBar must be >= 0 and bars >= 1");
    std::vector<int> bars;
    for (int b = spec.startBar; b < spec.startBar + spec.bars; ++b) bars.push_back(b);
    auto starts = additiveStarts(spec.groups, spec.unit, tm, bars);
    if (!starts) return R::fail(starts.error().code, starts.error().message);
    const int k = spec.hatsPerUnit;
    if (k < 1 || k > 4 || spec.unit % k != 0) return R::fail("rhythm.bad_hats", "hats per unit must be 1..4 and divide the unit");
    const auto& gs = starts.value();
    const Tick dur = std::min<Tick>(60, spec.unit / k);
    std::vector<Note> out;
    for (int b : bars) {
        const Tick t0 = tm.barToTick(b);
        const Tick len = tm.ticksPerBar(b);
        for (Tick o = 0; o < len; o += spec.unit) {
            const bool group = std::find(gs.begin(), gs.end(), o) != gs.end();
            if (group) out.push_back(Note{0, t0 + o, dur, gm::Kick, o == 0 ? 110 : 96});
            if (o == gs.back()) out.push_back(Note{0, t0 + o, dur, gm::Snare, 100});
            out.push_back(Note{0, t0 + o, dur, gm::ClosedHat, group ? 84 : 66});
            for (int j = 1; j < k; ++j) out.push_back(Note{0, t0 + o + j * (spec.unit / k), dur, gm::ClosedHat, 58});
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

Result<std::vector<Note>> applyAdditiveAccents(const std::vector<Note>& notes, const std::vector<int>& groups, Tick unit, const TimeMap& tm, int accent) {
    using R = Result<std::vector<Note>>;
    if (accent < 0 || accent > 64) return R::fail("rhythm.bad_accent", "the accent must be 0..64");
    std::vector<int> bars;
    for (const auto& n : notes) {
        if (n.start < 0) return R::fail("rhythm.bad_tick", "a note starts before tick 0");
        const int b = tm.tickToBar(n.start).bar;
        if (std::find(bars.begin(), bars.end(), b) == bars.end()) bars.push_back(b);
    }
    std::sort(bars.begin(), bars.end());
    auto starts = additiveStarts(groups, unit, tm, bars);
    if (!starts) return R::fail(starts.error().code, starts.error().message);
    const auto& gs = starts.value();
    std::vector<Note> out = notes;
    for (auto& n : out) {
        const Tick in = tm.tickToBar(n.start).tickInBar;
        if (std::find(gs.begin(), gs.end(), in) != gs.end()) n.velocity = std::clamp(n.velocity + accent, 1, 127);
    }
    return out;
}

namespace {
bool isKickPitch(int p) { return p == 35 || p == 36; }
bool isSnarePitch(int p) { return p == 38 || p == 40; }
bool isHatPitch(int p) { return p == 42 || p == 44 || p == 46; }
}  // namespace

Result<AdditiveHitCount> countAdditiveHits(const std::vector<Note>& notes, const std::vector<int>& groups, Tick unit, const TimeMap& tm) {
    using R = Result<AdditiveHitCount>;
    std::vector<int> bars;
    for (const auto& n : notes) {
        if (n.start < 0) return R::fail("rhythm.bad_tick", "a note starts before tick 0");
        const int b = tm.tickToBar(n.start).bar;
        if (std::find(bars.begin(), bars.end(), b) == bars.end()) bars.push_back(b);
    }
    std::sort(bars.begin(), bars.end());
    auto starts = additiveStarts(groups, unit, tm, bars);
    if (!starts) return R::fail(starts.error().code, starts.error().message);
    const auto& gs = starts.value();
    AdditiveHitCount c;
    for (const auto& n : notes) {
        const bool onGroup = std::find(gs.begin(), gs.end(), tm.tickToBar(n.start).tickInBar) != gs.end();
        if (isKickPitch(n.pitch)) { ++c.kicks; c.kickAccents += onGroup ? 1 : 0; }
        else if (isSnarePitch(n.pitch)) ++c.snares;
        else if (isHatPitch(n.pitch)) { ++c.hats; c.hatAccents += onGroup ? 1 : 0; }
    }
    return c;
}

Result<std::vector<Note>> rewriteAdditiveHats(const std::vector<Note>& drums, const AdditiveDrumSpec& spec, const TimeMap& tm,
                                              AdditiveHatRewrite* report) {
    auto pat = additiveDrumPattern(spec, tm);
    if (!pat) return pat;
    const Tick a = tm.barToTick(spec.startBar), z = tm.barToTick(spec.startBar + spec.bars);
    AdditiveHatRewrite rep;
    std::vector<Note> out;
    std::vector<Tick> lockedAt;
    for (const auto& n : drums) {
        const bool inSpanHat = isHatPitch(n.pitch) && n.start >= a && n.start < z;
        if (inSpanHat && n.locked) {
            ++rep.keptLocked;
            lockedAt.push_back(n.start);
        }
        if (inSpanHat && !n.locked) {
            ++rep.replaced;
            rep.openReplaced += n.pitch == 46 ? 1 : 0;
            rep.pedalReplaced += n.pitch == 44 ? 1 : 0;
            continue;
        }
        out.push_back(n);
    }
    for (const auto& n : pat.value())
        if (isHatPitch(n.pitch) && std::find(lockedAt.begin(), lockedAt.end(), n.start) == lockedAt.end()) {
            out.push_back(n);
            ++rep.added;
        }
    if (report) *report = rep;
    std::stable_sort(out.begin(), out.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
    return out;
}

Result<AdditiveGroupingComparison> compareAdditiveGroupings(const AdditiveDrumSpec& base, const std::vector<int>& groupsA,
                                                            const std::vector<int>& groupsB, const TimeMap& tm,
                                                            const std::vector<std::pair<std::string, std::vector<Note>>>& parts) {
    using R = Result<AdditiveGroupingComparison>;
    AdditiveGroupingComparison cmp;
    cmp.groupsA = groupsA;
    cmp.groupsB = groupsB;
    auto side = [&](const std::vector<int>& groups, std::vector<AdditiveRolePlaces>& roles, AdditiveHitCount& count) -> Status {
        AdditiveDrumSpec spec = base;
        spec.groups = groups;
        auto pat = additiveDrumPattern(spec, tm);
        if (!pat) return Status::fail(pat.error().code, pat.error().message);
        auto starts = additiveMeter(groups, spec.unit);
        if (!starts) return Status::fail(starts.error().code, starts.error().message);
        const std::vector<Tick>& gs = starts.value();
        auto cnt = countAdditiveHits(pat.value(), groups, spec.unit, tm);
        if (!cnt) return Status::fail(cnt.error().code, cnt.error().message);
        count = cnt.value();
        auto uniq = [](std::vector<Tick> v) {
            std::sort(v.begin(), v.end());
            v.erase(std::unique(v.begin(), v.end()), v.end());
            return v;
        };
        auto place = [&](const std::string& role, std::vector<Tick> stated, std::vector<Tick> placed) {
            AdditiveRolePlaces r;
            r.role = role;
            r.stated = uniq(std::move(stated));
            r.placed = uniq(std::move(placed));
            r.atStatedPlaces = r.placed == r.stated;
            roles.push_back(std::move(r));
        };
        std::vector<Tick> kicks, snares, loudHats;
        for (const auto& n : pat.value()) {
            const Tick in = tm.tickToBar(n.start).tickInBar;
            if (isKickPitch(n.pitch)) kicks.push_back(in);
            if (isSnarePitch(n.pitch)) snares.push_back(in);
            if (isHatPitch(n.pitch) && n.velocity >= 84) loudHats.push_back(in);
        }
        place("kick", gs, kicks);
        place("snare", {gs.back()}, snares);
        place("hats", gs, loudHats);
        for (const auto& [name, notes] : parts) {
            auto acc = applyAdditiveAccents(notes, groups, spec.unit, tm);
            if (!acc) return Status::fail(acc.error().code, acc.error().message);
            std::vector<Tick> raised, statedHere;
            for (std::size_t i = 0; i < notes.size(); ++i) {
                const Tick in = tm.tickToBar(notes[i].start).tickInBar;
                if (acc.value()[i].velocity > notes[i].velocity) raised.push_back(in);
                if (std::find(gs.begin(), gs.end(), in) != gs.end() && notes[i].velocity < 127) statedHere.push_back(in);
            }
            place(name, statedHere, raised);  // a part is stated only where it has a note on a group start
        }
        return okStatus();
    };
    if (auto st = side(groupsA, cmp.a, cmp.countA); !st) return R::fail(st.error().code, st.error().message);
    if (auto st = side(groupsB, cmp.b, cmp.countB); !st) return R::fail(st.error().code, st.error().message);
    for (std::size_t i = 0; i < cmp.a.size() && i < cmp.b.size(); ++i)
        if (cmp.a[i].placed != cmp.b[i].placed) cmp.differ.push_back(cmp.a[i].role);
    return cmp;
}

}  // namespace mg::gen
