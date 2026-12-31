// MG-1063 rhythm guide, guided bass bi_kick_guided/1 and swing (see rhythm_guide.h). Original implementation.
#include "midigenesis/generators/rhythm_guide.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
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

Result<std::vector<Note>> guidedBass(const RhythmGuide& guide, const StrategyInput& in, const GuidedBassControls& controls, RandomStream& rng,
                                     GuidedBassReport* report) {
    using R = Result<V>;
    auto ok01 = [](double x) { return std::isfinite(x) && x >= 0.0 && x <= 1.0; };
    if (!ok01(controls.energy) || !ok01(controls.space)) return R::fail("rhythm_guide.bad_control", "energy and space must lie in 0..1");
    if (controls.maxNotes < 0) return R::fail("rhythm_guide.bad_control", "the note budget must be 0 (none) or more");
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
    // MG-3496 AC-2: the note budget, after every random draw. Drop order: complementary (latest first), then notes on
    // non-accented kicks, then on accented kicks (latest first). Each dropped kick is named in the report.
    GuidedBassReport rep;
    rep.budget = controls.maxNotes;
    if (controls.maxNotes > 0 && out.size() > static_cast<std::size_t>(controls.maxNotes)) {
        std::size_t excess = out.size() - static_cast<std::size_t>(controls.maxNotes);
        std::vector<bool> drop(out.size(), false);
        auto accentAt = [&](Tick t) { auto it = at.find(t); return it != at.end() && it->second->accent; };
        for (int pass = 0; pass < 3 && excess > 0; ++pass)
            for (std::size_t k = out.size(); k-- > 0 && excess > 0;) {
                if (drop[k]) continue;
                const bool take = pass == 0 ? !sharedFlag[k] : pass == 1 ? (sharedFlag[k] && !accentAt(out[k].start)) : sharedFlag[k];
                if (!take) continue;
                drop[k] = true;
                --excess;
            }
        V kept;
        std::vector<bool> keptShared;
        for (std::size_t k = 0; k < out.size(); ++k) {
            if (!drop[k]) {
                kept.push_back(out[k]);
                keptShared.push_back(sharedFlag[k]);
            } else if (sharedFlag[k]) {
                rep.droppedKicks.push_back({out[k].start, accentAt(out[k].start)});
            } else {
                ++rep.droppedComplementary;
            }
        }
        out = std::move(kept);
        sharedFlag = std::move(keptShared);
    }
    if (report) *report = rep;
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

// ---------------- MG-3496 ----------------
namespace {
// The start of a note half a beat after a beat start, swung to beat start + round(beat x ratio); -1 when the note is
// not such an off-beat eighth (odd or empty beat included).
Tick swungStart(const TimeMap& tm, Tick start, double ratio) {
    const auto pos = tm.tickToBar(start);
    const Tick beat = tm.ticksPerBeat(pos.bar);
    if (beat <= 0 || beat % 2 != 0 || pos.tickInBar % beat != beat / 2) return -1;
    return start - beat / 2 + static_cast<Tick>(std::llround(static_cast<double>(beat) * ratio));
}
void moveKeepingEnd(Note& n, Tick to) {
    const Tick end = n.start + n.duration;
    n.start = to;
    if (end > to) n.duration = end - to;
}
}  // namespace

Result<std::vector<Note>> applyBeatFeel(const std::vector<Note>& notes, const TimeMap& tm, const BeatFeelSpec& spec, BeatFeelReport* report) {
    using R = Result<V>;
    if (!std::isfinite(spec.delayMs) || spec.delayMs < 0.0 || spec.delayMs > 60.0) return R::fail("rhythm.delay_ms", "the beat delay must lie in 0..60 ms");
    for (int b : spec.delayBeats)
        if (b < 1) return R::fail("rhythm.bad_beat", "a delayed beat is counted from 1 (the downbeat)");
    if (!std::isfinite(spec.swingRatio) || spec.swingRatio < 0.5 || spec.swingRatio > 0.75)
        return R::fail("rhythm.swing_ratio", "the swing ratio must lie in 0.5..0.75");
    BeatFeelReport rep;
    V out = notes;
    for (auto& n : out) {
        if (n.start < 0) return R::fail("rhythm.bad_tick", "a note starts before tick 0");
        const auto pos = tm.tickToBar(n.start);
        const Tick beat = tm.ticksPerBeat(pos.bar);
        const bool onBeatStart = beat > 0 && pos.tickInBar % beat == 0;
        const int beatNo = onBeatStart ? static_cast<int>(pos.tickInBar / beat) + 1 : 0;
        const bool delay = onBeatStart && spec.delayMs > 0.0 &&
                           std::find(spec.delayBeats.begin(), spec.delayBeats.end(), beatNo) != spec.delayBeats.end();
        const Tick swung = !onBeatStart && spec.swingRatio > 0.5 ? swungStart(tm, n.start, spec.swingRatio) : -1;
        if ((delay || swung >= 0) && n.locked) {
            ++rep.lockedKept;
            ++rep.unchanged;
            continue;
        }
        if (delay) {
            const Tick to = tm.secondsToTick(tm.tickToSeconds(n.start) + spec.delayMs / 1000.0);
            if (to - n.start >= beat / 2 && beat > 1)
                return R::fail("rhythm.delay_too_long", "a delay of " + std::to_string(spec.delayMs) + " ms reaches the next half beat at this tempo");
            rep.delayedFrom.push_back(n.start);
            moveKeepingEnd(n, to);
            ++rep.delayed;
        } else if (swung >= 0) {
            moveKeepingEnd(n, swung);
            ++rep.swung;
        } else {
            ++rep.unchanged;
        }
    }
    if (report) *report = rep;
    return out;
}

Result<std::vector<Note>> mergeScoped(const std::vector<Note>& part, const std::vector<Note>& incoming, Tick spanStart, Tick spanEnd, int low,
                                      int high, ScopedMergeReport* report) {
    using R = Result<V>;
    if (spanStart < 0 || spanEnd <= spanStart) return R::fail("rhythm_guide.bad_span", "the merge span must satisfy 0 <= start < end");
    if (low < 0 || high > 127 || high - low < 11) return R::fail("rhythm_guide.bad_range", "the range must lie in 0..127 and span at least 11 semitones");
    ScopedMergeReport rep;
    V out;
    std::vector<Tick> lockedAt;
    for (const auto& n : part) {
        const bool in = n.start >= spanStart && n.start < spanEnd;
        if (in && !n.locked) {
            ++rep.removed;
            continue;
        }
        if (in) {
            ++rep.lockedKept;
            lockedAt.push_back(n.start);
        }
        out.push_back(n);
    }
    for (Note n : incoming) {
        if (n.start < spanStart || n.start >= spanEnd) continue;
        if (std::find(lockedAt.begin(), lockedAt.end(), n.start) != lockedAt.end()) {
            ++rep.skippedOnLocked;
            continue;
        }
        const int was = n.pitch;
        while (n.pitch < low) n.pitch += 12;
        while (n.pitch > high) n.pitch -= 12;
        if (n.pitch != was) ++rep.folded;
        n.locked = false;
        out.push_back(n);
        ++rep.inserted;
    }
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    if (report) *report = rep;
    return out;
}

Result<std::vector<Note>> swingRegions(const std::vector<Note>& notes, const TimeMap& tm, const std::vector<SwingRegion>& regions,
                                       std::vector<SwingRegionResult>* results) {
    using R = Result<V>;
    for (const auto& n : notes)
        if (n.start < 0) return R::fail("rhythm.bad_tick", "a note starts before tick 0");
    V out = notes;
    std::vector<SwingRegionResult> res;
    for (std::size_t i = 0; i < regions.size(); ++i) {
        SwingRegionResult r;
        r.region = regions[i];
        const auto& g = regions[i];
        if (!std::isfinite(g.ratio) || g.ratio < 0.5 || g.ratio > 0.75) r.reason = "bad ratio";
        else if (g.start < 0 || g.end <= g.start) r.reason = "empty span";
        for (std::size_t j = 0; j < i && r.reason.empty(); ++j)
            if (res[j].done && regions[j].start < g.end && g.start < regions[j].end) r.reason = "overlaps region " + std::to_string(j + 1);
        if (r.reason.empty()) {
            for (std::size_t k = 0; k < out.size(); ++k) {
                const Tick s0 = notes[k].start;  // regions read the original starts
                if (s0 < g.start || s0 >= g.end || out[k].start != s0) continue;
                const Tick to = swungStart(tm, s0, g.ratio);
                if (to < 0 || to == s0) continue;
                if (out[k].locked) {
                    ++r.lockedLeft;
                    continue;
                }
                moveKeepingEnd(out[k], to);
                ++r.moved;
            }
            if (r.moved > 0) r.done = true;
            else r.reason = r.lockedLeft > 0 ? "every off-beat eighth is locked" : "nothing to swing";
        }
        res.push_back(r);
    }
    if (results) *results = res;
    return out;
}

Result<BassLagReport> measureBassLag(const std::vector<Note>& bass, const std::vector<Note>& drums, const TimeMap& tm, Tick window) {
    using R = Result<BassLagReport>;
    if (window < 0) return R::fail("rhythm_guide.bad_window", "the match window must be 0 (a quarter beat) or more");
    std::vector<Tick> kicks;
    for (const auto& n : drums)
        if (n.pitch == 35 || n.pitch == 36) kicks.push_back(n.start);
    std::sort(kicks.begin(), kicks.end());
    kicks.erase(std::unique(kicks.begin(), kicks.end()), kicks.end());
    BassLagReport rep;
    rep.bassNotes = static_cast<int>(bass.size());
    rep.kicks = static_cast<int>(kicks.size());
    std::vector<Tick> offsets;
    std::vector<double> ms, tickMs;  // per matched note: its distance, and the length of one tick at it
    std::vector<bool> after(kicks.size(), false), before(kicks.size(), false);
    Tick firstKick = -1;
    const auto msBetween = [&](Tick a, Tick b) { return (tm.tickToSeconds(b) - tm.tickToSeconds(a)) * 1000.0; };
    for (const auto& n : bass) {
        if (n.start < 0) return R::fail("rhythm.bad_tick", "a note starts before tick 0");
        auto it = std::upper_bound(kicks.begin(), kicks.end(), n.start);
        const Tick w = window > 0 ? window : std::max<Tick>(1, tm.ticksPerBeat(tm.tickToBar(n.start).bar) / 4);
        if (it != kicks.end() && *it - n.start < w) before[static_cast<std::size_t>(it - kicks.begin())] = true;
        if (it == kicks.begin()) continue;
        const Tick k = *(it - 1);
        if (n.start - k > w) continue;
        after[static_cast<std::size_t>(it - kicks.begin()) - 1] = true;
        offsets.push_back(n.start - k);
        ms.push_back(msBetween(k, n.start));
        tickMs.push_back(msBetween(n.start, n.start + 1));
        if (firstKick < 0) firstKick = k;
    }
    rep.matched = static_cast<int>(offsets.size());
    for (std::size_t i = 0; i < kicks.size(); ++i) {
        rep.kicksMatched += after[i] ? 1 : 0;
        rep.kicksWithBassBefore += before[i] && !after[i] ? 1 : 0;
    }
    if (offsets.empty()) return rep;
    std::vector<Tick> sorted = offsets;
    std::sort(sorted.begin(), sorted.end());
    rep.minOffset = sorted.front();
    rep.maxOffset = sorted.back();
    const Tick median = sorted[sorted.size() / 2];
    std::vector<double> sortedMs = ms;
    std::sort(sortedMs.begin(), sortedMs.end());
    rep.minMs = sortedMs.front();
    rep.maxMs = sortedMs.back();
    const double medianMs = sortedMs[sortedMs.size() / 2], tiny = 1e-6;
    rep.tempoChanges = std::any_of(tickMs.begin(), tickMs.end(), [&](double x) { return std::fabs(x - tickMs.front()) > tiny; });
    rep.sameTicks = std::all_of(sorted.begin(), sorted.end(), [&](Tick o) { return o >= median - 1 && o <= median + 1; });
    bool sameMs = true;
    for (std::size_t i = 0; i < ms.size(); ++i) sameMs = sameMs && std::fabs(ms[i] - medianMs) <= tickMs[i] + tiny;
    const bool enough = rep.matched >= 2 && (2 * rep.matched >= rep.bassNotes || 2 * rep.kicksMatched >= rep.kicks);
    if (enough && (rep.sameTicks || sameMs) && median > 0) {
        rep.constant = true;
        rep.lagTicks = median;
        rep.lagMs = rep.sameTicks ? msBetween(firstKick, firstKick + median) : (rep.minMs + rep.maxMs) / 2.0;
    }
    return rep;
}

// MG-3762 (see rhythm_guide.h).
Result<KickLockReport> lockBassToKick(Track& bass, const Track& drums, int ppq, const KickLockOptions& options) {
    using R = Result<KickLockReport>;
    const Tick window = options.window == -1 ? std::max<Tick>(1, ppq / 8) : options.window;
    if (ppq < 1 || window < 1 || window > ppq)
        return R::fail("kick_lock.bad_window", "the window must be 1.." + std::to_string(ppq) + " ticks (one beat)");
    if (options.kickPitches.empty() ||
        std::any_of(options.kickPitches.begin(), options.kickPitches.end(), [](int p) { return p < 0 || p > 127; }))
        return R::fail("kick_lock.bad_pitch", "kick pitches must be a non-empty list of 0..127");
    std::vector<Tick> kicks;
    for (const auto& n : drums.notes)
        if (std::find(options.kickPitches.begin(), options.kickPitches.end(), n.pitch) != options.kickPitches.end()) kicks.push_back(n.start);
    std::stable_sort(kicks.begin(), kicks.end());
    kicks.erase(std::unique(kicks.begin(), kicks.end()), kicks.end());
    if (kicks.empty()) return R::fail("kick_lock.no_kicks", "track '" + drums.name + "' has no kick note");
    const auto onKick = [&](Tick t) { return std::binary_search(kicks.begin(), kicks.end(), t); };
    const auto countOnKick = [&] {
        return static_cast<int>(std::count_if(bass.notes.begin(), bass.notes.end(), [&](const Note& n) { return onKick(n.start); }));
    };
    KickLockReport rep;
    rep.window = window;
    rep.bassNotes = static_cast<int>(bass.notes.size());
    rep.onKickBefore = countOnKick();
    // Each kick proposes its nearest free note; each note keeps the nearest proposing kick.
    std::map<std::size_t, std::pair<Tick, Tick>> claim;  // note index -> (distance, kick)
    for (const Tick k : kicks) {
        std::optional<std::size_t> best;
        for (std::size_t i = 0; i < bass.notes.size(); ++i) {
            const Note& n = bass.notes[i];
            const Tick d = n.start > k ? n.start - k : k - n.start;
            if (d > window || onKick(n.start)) continue;
            if (!best) { best = i; continue; }
            const Note& b = bass.notes[*best];
            const Tick bd = b.start > k ? b.start - k : k - b.start;
            if (d < bd || (d == bd && n.start < b.start)) best = i;
        }
        if (!best) continue;
        const Note& n = bass.notes[*best];
        const Tick d = n.start > k ? n.start - k : k - n.start;
        auto it = claim.find(*best);
        if (it == claim.end() || d < it->second.first) claim[*best] = {d, k};  // kicks ascend: a tie keeps the earlier kick
    }
    for (const auto& [i, c] : claim) {
        Note& n = bass.notes[i];
        const Tick from = n.start, to = c.second;
        Tick prev = std::numeric_limits<Tick>::min(), next = std::numeric_limits<Tick>::max();
        for (std::size_t j = 0; j < bass.notes.size(); ++j) {
            if (j == i) continue;
            const Tick s = bass.notes[j].start;
            if (s < from) prev = std::max(prev, s);
            if (s > from) next = std::min(next, s);
        }
        if (!(to > prev && to < next)) continue;  // the move would change the onset order
        const Tick end = n.end();
        n.start = to;
        if (end - to >= 1) n.duration = end - to;  // keep the end, else keep the length
        rep.moved.push_back({i, from, to});
    }
    rep.onKickAfter = countOnKick();
    return rep;
}

}  // namespace mg::gen
