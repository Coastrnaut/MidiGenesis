// MGL musical time (MG-151). Contract: specs/151-mg-151-time-and-duration/contracts/timeline.md.
// Exact integer/rational arithmetic only; the canonical mg::TimeMap is derived, never duplicated.
#include "midigenesis/mgl/timeline.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <optional>
#include <string>

namespace mg::mgl {
namespace {

constexpr int kMinPpq = 24;
constexpr int kMaxPpq = 9600;

template <class T>
Result<T> fail(const char* code, std::string message) { return Result<T>::fail(code, std::move(message)); }

std::string str(const Rational& r) { return beatToString(r.num > 0 ? r : Rational(0)); }

// Hint naming a PPQ that makes `wholeNotes·4·PPQ` integral.
std::string ppqHint(const Rational& wholeNotesTimesFour, int ppq) {
    const std::int64_t needed = wholeNotesTimesFour.den;  // PPQ must be a multiple of this
    const std::int64_t l = std::lcm(static_cast<std::int64_t>(ppq), needed);
    if (l <= kMaxPpq) return "use a PPQ divisible by " + std::to_string(needed) + ", e.g. PPQ " + std::to_string(l);
    return "this value is not representable at any supported PPQ (24..9600); choose a simpler note value";
}

bool isPow2(int v) { return v > 0 && (v & (v - 1)) == 0; }

}  // namespace

struct TimelineBuilder {
    static TimelineResult build(const Document& d);
};

const MeterSegment& MusicalTimeline::segmentFor(int bar) const {
    auto it = std::upper_bound(segments_.begin(), segments_.end(), bar, [](int b, const MeterSegment& s) { return b < s.startBar; });
    return it == segments_.begin() ? segments_.front() : *(it - 1);
}

Result<Tick> MusicalTimeline::barStart(int bar) const {
    if (bar < firstBar() || bar > kMaxBar)
        return fail<Tick>("mgl.time.bar_range", "bar " + std::to_string(bar) + " does not exist (bars are " + std::to_string(firstBar()) + ".." +
                                                    std::to_string(kMaxBar) + (pickupTicks_ > 0 ? ", bar 0 is the pickup)" : ")"));
    if (bar == 0) return Tick(0);
    const MeterSegment& s = segmentFor(bar);
    return s.startTick + static_cast<Tick>(bar - s.startBar) * s.ticksPerBar;
}

Result<Tick> MusicalTimeline::ticksPerBar(int bar) const {
    auto start = barStart(bar);
    if (!start.ok()) return start.error();
    return bar == 0 ? pickupTicks_ : segmentFor(bar).ticksPerBar;
}

Result<Tick> MusicalTimeline::ticksPerBeat(int bar) const {
    auto start = barStart(bar);
    if (!start.ok()) return start.error();
    return bar == 0 ? segments_.front().ticksPerBeat : segmentFor(bar).ticksPerBeat;
}

Result<Tick> MusicalTimeline::positionToTick(const BeatPosition& p) const {
    auto start = barStart(p.bar);
    if (!start.ok()) return start.error();
    if (p.beat < Rational(1))
        return fail<Tick>("mgl.time.beat_out_of_bar", "beat " + str(p.beat) + " is before beat 1 (beats are 1-based; 1 is the downbeat)");
    const MeterSegment& s = p.bar == 0 ? segments_.front() : segmentFor(p.bar);
    const Rational offset = (p.beat - Rational(1)) * Rational(s.ticksPerBeat);
    if (!(offset < Rational(s.ticksPerBar)))
        return fail<Tick>("mgl.time.beat_out_of_bar", "beat " + str(p.beat) + " is beyond bar " + std::to_string(p.bar) + " (" +
                                                          std::to_string(s.numerator) + "/" + std::to_string(s.denominator) + " has beats 1.." +
                                                          std::to_string(s.numerator) + "+)");
    Tick lead = 0;  // pickup: the virtual bar 0 starts before tick 0
    if (p.bar == 0) {
        lead = s.ticksPerBar - pickupTicks_;
        if (offset < Rational(lead))
            return fail<Tick>("mgl.time.before_start", "bar 0 beat " + str(p.beat) + " lies before the pickup starts (the pickup begins at beat " +
                                                           str(Rational(1) + Rational(lead, s.ticksPerBeat)) + ")");
    }
    if (offset.den != 1)
        return fail<Tick>("mgl.time.inexact", "beat " + str(p.beat) + " does not fall on a tick at PPQ " + std::to_string(ppq_) + "; " +
                                                  ppqHint((p.beat - Rational(1)) * Rational(4, s.denominator), ppq_));
    return start.value() + offset.num - lead;
}

Result<BeatPosition> MusicalTimeline::tickToPosition(Tick tick) const {
    if (tick < 0) return fail<BeatPosition>("mgl.time.negative_tick", "tick " + std::to_string(tick) + " is negative");
    if (tick < pickupTicks_) {
        const MeterSegment& s = segments_.front();
        return BeatPosition{0, Rational(1) + Rational(tick + s.ticksPerBar - pickupTicks_, s.ticksPerBeat)};
    }
    auto it = std::upper_bound(segments_.begin(), segments_.end(), tick, [](Tick t, const MeterSegment& s) { return t < s.startTick; });
    const MeterSegment& s = *(it - 1);
    const Tick bars = (tick - s.startTick) / s.ticksPerBar;
    if (bars > kMaxBar - s.startBar) return fail<BeatPosition>("mgl.time.bar_range", "tick " + std::to_string(tick) + " lies beyond bar " + std::to_string(kMaxBar));
    const Tick inBar = (tick - s.startTick) % s.ticksPerBar;
    return BeatPosition{s.startBar + static_cast<int>(bars), Rational(1) + Rational(inBar, s.ticksPerBeat)};
}

Result<Tick> MusicalTimeline::durationToTicks(const Duration& d) const {
    const Rational v = d.value() * Rational(static_cast<std::int64_t>(ppq_) * 4);
    if (v.den != 1)
        return fail<Tick>("mgl.time.inexact", "duration " + d.toString() + " is " + std::to_string(v.num) + "/" + std::to_string(v.den) +
                                                  " ticks at PPQ " + std::to_string(ppq_) + "; " + ppqHint(d.value() * Rational(4), ppq_));
    return v.num;
}

TimeMap MusicalTimeline::timeMap() const {
    TimeMap tm(ppq_);
    if (pickupTicks_ > 0) tm.setMeter(0, pickupNumerator_, pickupDenominator_);
    for (const auto& s : segments_) tm.setMeter(scoreBar(s.startBar), s.numerator, s.denominator);
    for (const auto& t : tempos_) tm.setTempoMicros(t.tick, t.microsPerQuarter);
    return tm;
}

TimelineResult TimelineBuilder::build(const Document& d) {
    DiagnosticSink sink(100);
    TimelineResult result;
    auto finish = [&](std::optional<MusicalTimeline> tl) {
        if (!sink.hasErrors()) result.timeline = std::move(tl);
        result.diagnostics = sink.take();
        return result;
    };
    MusicalTimeline tl;
    const int ppq = d.ppq.value_or(kDefaultPpq);
    if (ppq < kMinPpq || ppq > kMaxPpq) {
        sink.error("mgl.time.ppq", "PPQ " + std::to_string(ppq) + " is outside 24..9600", "/ppq", d.loc, "use a common resolution such as PPQ 480 or 960");
        return finish(std::nullopt);
    }
    tl.ppq_ = ppq;
    const Tick quarterTicks4 = static_cast<Tick>(ppq) * 4;

    // Plan end: sum of section lengths (validation only; conversions are not limited by it).
    if (!d.sections.empty()) {
        long long total = 0;
        for (const auto& s : d.sections) total += std::max(0, s.bars);
        if (total > 0) tl.endBar_ = static_cast<int>(std::min<long long>(total, kMaxBar));
    }

    // Meters.
    bool structural = true;
    std::vector<MeterSegment> segs;
    for (std::size_t i = 0; i < d.meters.size(); ++i) {
        const MeterStmt& m = d.meters[i];
        const std::string p = "/meters/" + std::to_string(i);
        const int bar = m.bar.value_or(1);
        bool ok = true;
        if (bar < 1) {
            sink.error("mgl.time.meter_bar", "a meter cannot start at bar " + std::to_string(bar), p + "/bar", m.loc,
                       "meters start at bar 1 or later; the pickup (bar 0) takes the first meter");
            ok = false;
        }
        if (m.numerator < 1 || m.numerator > 64) {
            sink.error("mgl.time.meter_range", "meter numerator " + std::to_string(m.numerator) + " is outside 1..64", p + "/numerator", m.loc, "use 1..64 beats per bar");
            ok = false;
        }
        if (!isPow2(m.denominator) || m.denominator > 64) {
            sink.error("mgl.time.meter_range", "meter denominator " + std::to_string(m.denominator) + " is not a power of two <= 64", p + "/denominator", m.loc,
                       "use 1, 2, 4, 8, 16, 32 or 64");
            ok = false;
        } else if (quarterTicks4 % m.denominator != 0) {
            sink.error("mgl.time.ppq_indivisible", "METER " + std::to_string(m.numerator) + "/" + std::to_string(m.denominator) + ": a 1/" + std::to_string(m.denominator) + " beat is not a whole number of ticks at PPQ " + std::to_string(ppq),
                       p + "/denominator", m.loc, "use a PPQ divisible by " + std::to_string(m.denominator / std::gcd(m.denominator, 4)) + ", e.g. PPQ 480");
            ok = false;
        }
        if (ok && tl.endBar_ && bar > *tl.endBar_) {
            sink.error("mgl.time.beyond_end", "meter at bar " + std::to_string(bar) + " lies after the plan end (bar " + std::to_string(*tl.endBar_) + ")",
                       p + "/bar", m.loc, "move it inside the sections or extend the sections");
            ok = false;
        }
        if (ok && std::any_of(segs.begin(), segs.end(), [&](const MeterSegment& s) { return s.startBar == bar; })) {
            sink.error("mgl.time.meter_bar", "two meters start at bar " + std::to_string(bar), p + "/bar", m.loc, "keep one METER per bar");
            ok = false;
        }
        if (!ok) { structural = false; continue; }
        MeterSegment s;
        s.startBar = bar;
        s.numerator = m.numerator;
        s.denominator = m.denominator;
        s.ticksPerBeat = quarterTicks4 / m.denominator;
        s.ticksPerBar = s.ticksPerBeat * m.numerator;
        segs.push_back(s);
    }
    std::sort(segs.begin(), segs.end(), [](const MeterSegment& a, const MeterSegment& b) { return a.startBar < b.startBar; });
    if (segs.empty() || segs.front().startBar != 1) {
        MeterSegment s;  // default 4/4 from bar 1
        s.ticksPerBeat = quarterTicks4 / 4;
        s.ticksPerBar = s.ticksPerBeat * 4;
        segs.insert(segs.begin(), s);
    }

    // Pickup (uses the first meter).
    if (d.pickup) {
        const Rational v = d.pickup->value() * Rational(quarterTicks4);
        const MeterSegment& first = segs.front();
        if (v.den != 1) {
            sink.error("mgl.time.inexact", "pickup " + d.pickup->toString() + " is not a whole number of ticks at PPQ " + std::to_string(ppq), "/pickup", d.loc,
                       ppqHint(d.pickup->value() * Rational(4), ppq));
            structural = false;
        } else if (v.num >= first.ticksPerBar) {
            sink.error("mgl.time.pickup_too_long", "pickup " + d.pickup->toString() + " is at least as long as bar 1", "/pickup", d.loc,
                       "a pickup must be shorter than the first full bar; write the music as bar 1 instead");
            structural = false;
        } else {
            tl.pickupTicks_ = v.num;
            for (int den = first.denominator; den <= 64; den *= 2) {
                if (quarterTicks4 % den != 0) break;
                const Tick tpb = quarterTicks4 / den;
                if (tl.pickupTicks_ % tpb == 0 && tl.pickupTicks_ / tpb <= 64) {
                    tl.pickupNumerator_ = static_cast<int>(tl.pickupTicks_ / tpb);
                    tl.pickupDenominator_ = den;
                    break;
                }
            }
            if (tl.pickupDenominator_ == 0) {
                sink.error("mgl.time.pickup_unrepresentable", "pickup " + d.pickup->toString() + " cannot be written as a k/2^n bar", "/pickup", d.loc,
                           "use a pickup that is a whole number of 1/2^n notes (tuplet pickups are not representable as a meter)");
                structural = false;
                tl.pickupTicks_ = 0;
            }
        }
    }
    Tick tick = tl.pickupTicks_;
    for (std::size_t i = 0; i < segs.size(); ++i) {
        if (i > 0) tick += static_cast<Tick>(segs[i].startBar - segs[i - 1].startBar) * segs[i - 1].ticksPerBar;
        segs[i].startTick = tick;
    }
    tl.segments_ = std::move(segs);

    // Theme rhythms: exact at this PPQ.
    for (std::size_t i = 0; i < d.themes.size(); ++i) {
        for (std::size_t k = 0; k < d.themes[i].rhythm.size(); ++k) {
            auto t = tl.durationToTicks(d.themes[i].rhythm[k]);
            if (!t.ok())
                sink.error("mgl.time.inexact", t.error().message.substr(0, t.error().message.find("; ")),
                           "/themes/" + std::to_string(i) + "/rhythm/" + std::to_string(k), d.themes[i].loc,
                           t.error().message.substr(t.error().message.find("; ") + 2));
        }
    }

    // Tempos.
    std::vector<std::pair<Tick, std::uint32_t>> tempos;
    for (std::size_t i = 0; i < d.tempos.size(); ++i) {
        const TempoStmt& t = d.tempos[i];
        const std::string p = "/tempos/" + std::to_string(i);
        if (!std::isfinite(t.bpm) || t.bpm < 4.0 || t.bpm > 60'000'000.0) {
            sink.error("mgl.time.tempo_range", "tempo " + std::to_string(t.bpm) + " BPM cannot be represented in MIDI", p + "/bpm", t.loc, "use 20..400 BPM");
            continue;
        }
        Tick at = 0;
        if (t.at) {
            if (tl.endBar_ && t.at->bar > *tl.endBar_ && t.at->bar <= kMaxBar) {
                sink.error("mgl.time.beyond_end", "tempo at bar " + std::to_string(t.at->bar) + " lies after the plan end (bar " + std::to_string(*tl.endBar_) + ")",
                           p + "/at/bar", t.loc, "move it inside the sections or extend the sections");
                continue;
            }
            if (!structural) continue;  // positions need a valid meter/pickup structure
            auto r = tl.positionToTick(*t.at);
            if (!r.ok()) {
                const std::string& code = r.error().code;
                std::string path = p + "/at";
                std::string hint = "positions are BAR n BEAT b with 1 <= b < beats per bar + 1";
                if (code == "mgl.time.bar_range") path += "/bar";
                else if (code == "mgl.time.beat_out_of_bar") path += "/beat";
                else if (code == "mgl.time.inexact") { path += "/beat"; hint = r.error().message.substr(r.error().message.find("; ") + 2); }
                else if (code == "mgl.time.before_start") hint = "pickup beats are the last beats of bar 0";
                // MG-881: a position before the pickup is a beat problem; point at the beat (the pointer stays /at).
                const SourceLocation loc = code == "mgl.time.before_start" ? tokenSpan(d, p + "/at/beat", t.loc) : t.loc;
                sink.error(code.c_str(), r.error().message, path, loc, hint);
                continue;
            }
            at = r.value();
        }
        auto existing = std::find_if(tempos.begin(), tempos.end(), [&](const auto& e) { return e.first == at; });
        const std::uint32_t micros = TempoChange::microsFromBpm(t.bpm);
        if (existing != tempos.end()) existing->second = micros;  // same-position contradictions are reported by MG-150
        else tempos.emplace_back(at, micros);
    }
    std::sort(tempos.begin(), tempos.end());
    if (tempos.empty() || tempos.front().first != 0) tempos.insert(tempos.begin(), {0, TempoChange::microsFromBpm(kDefaultBpm)});
    for (const auto& [t, m] : tempos) tl.tempos_.push_back(TempoPoint{t, m});

    // MG-2339: CUE n SECONDS. One tempo at the last section's first bar makes the plan end on the cue; only the span
    // up to the first tempo change inside the last section is rescaled. Range errors are mgl.sem.range (semantic stage).
    if (structural && d.cueSeconds && !d.sections.empty() && *d.cueSeconds > 0.0 && *d.cueSeconds <= 3600.0) {
        const double cue = *d.cueSeconds;
        int lastStart = 1;
        for (std::size_t i = 0; i + 1 < d.sections.size(); ++i) lastStart += std::max(d.sections[i].bars, 0);
        const SectionStmt& last = d.sections.back();
        auto sR = tl.barStart(lastStart);
        auto eR = tl.barStart(lastStart + std::max(last.bars, 0));
        if (sR.ok() && eR.ok() && eR.value() > sR.value()) {
            const Tick S = sR.value(), E = eR.value();
            auto& tp = tl.tempos_;
            const double ppqD = static_cast<double>(tl.ppq_);
            auto secAt = [&](Tick t) {
                double sec = 0;
                for (std::size_t k = 0; k < tp.size() && tp[k].tick < t; ++k) {
                    const Tick b = k + 1 < tp.size() ? std::min(tp[k + 1].tick, t) : t;
                    sec += static_cast<double>(b - tp[k].tick) * tp[k].microsPerQuarter / (ppqD * 1e6);
                }
                return sec;
            };
            std::uint32_t micros0 = tp.front().microsPerQuarter;
            Tick inner = E;
            for (const auto& t : tp) {
                if (t.tick <= S) micros0 = t.microsPerQuarter;
                else if (t.tick < E) { inner = std::min(inner, t.tick); }
            }
            const double t0 = 60'000'000.0 / micros0;
            const double sSec = secAt(S), rest = secAt(E) - secAt(inner), span = secAt(inner) - sSec;
            const double target = cue - sSec - rest;
            // The bar count of the last section whose own fit tempo comes nearest to t0, if one is allowed at all. Bars come or go at the
            // section's end; a count that would drop a tempo change inside the section isn't considered.
            auto fittingBars = [&]() -> std::optional<int> {
                const Tick bar = (E - S) / last.bars;
                std::optional<int> best;
                double bestOff = 0;
                for (int n = 1; bar > 0; ++n) {
                    const Tick end = S + bar * n;
                    if (inner < E && end <= inner) continue;
                    const Tick upTo = inner < E ? inner : end;
                    const double left = cue - sSec - (secAt(end) - secAt(upTo));
                    if (!(left > 0.0)) break;
                    const double ratio = (secAt(upTo) - sSec) / left, off = std::abs(ratio - 1.0);
                    if (ratio > 1.15 + 1e-12) break;  // more bars only need a faster tempo
                    if (off <= 0.15 + 1e-12 && t0 * ratio >= 20.0 && t0 * ratio <= 400.0 && (!best || off < bestOff)) {
                        best = n;
                        bestOff = off;
                    }
                }
                return best;
            };
            auto barsText = [&] {
                const auto n = fittingBars();
                return n ? std::to_string(*n) + " bars in '" + last.name + "' would fit" : "no bar count of '" + last.name + "' would fit";
            };
            auto num3 = [](double v) {
                char b[32];
                std::snprintf(b, sizeof b, "%.3f", v);
                return std::string(b);
            };
            const std::string hint = "change the cue, the bar count of '" + last.name + "' or the tempo";
            if (cue <= sSec + 1e-9) {
                sink.error("mgl.cue.unreachable", "the cue at " + num3(cue) + " s comes before the last section '" + last.name + "' starts (" + num3(sSec) + " s)",
                           "/cue_seconds", d.cueLoc, "shorten the earlier sections or move the cue");
            } else if (!(target > 0.0)) {
                sink.error("mgl.cue.unreachable", "the cue at " + num3(cue) + " s cannot be reached: the music after the tempo change at bar " +
                           std::to_string(tl.tickToPosition(inner).ok() ? tl.tickToPosition(inner).value().bar : lastStart) + " alone ends at " +
                           num3(sSec + rest) + " s; " + barsText(),
                           "/cue_seconds", d.cueLoc, hint);
            } else {
                const double t = t0 * span / target;
                if (t < 20.0 || t > 400.0 || std::abs(t / t0 - 1.0) > 0.15 + 1e-12) {
                    sink.error("mgl.cue.unreachable", "the cue needs " + num3(t) + " BPM from bar " + std::to_string(lastStart) + " (more than 15% from " + num3(t0) +
                               " BPM); " + barsText(),
                               "/cue_seconds", d.cueLoc, hint);
                } else {
                    const std::uint32_t m = static_cast<std::uint32_t>(std::llround(60'000'000.0 / t));
                    auto at = std::find_if(tp.begin(), tp.end(), [&](const TempoPoint& p) { return p.tick == S; });
                    if (at != tp.end()) at->microsPerQuarter = m;
                    else tp.insert(std::upper_bound(tp.begin(), tp.end(), S, [](Tick x, const TempoPoint& p) { return x < p.tick; }), TempoPoint{S, m});
                    CueFit f;
                    f.seconds = cue;
                    f.endSeconds = secAt(E);
                    f.tempoBpm = 60'000'000.0 / m;
                    f.bar = lastStart;
                    tl.cueFit_ = f;
                }
            }
        }
    }

    if (!structural) return finish(std::nullopt);
    return finish(std::move(tl));
}

TimelineResult buildTimeline(const Document& doc) {
    TimelineResult r = TimelineBuilder::build(doc);
    locateAtTokens(doc, r.diagnostics);  // MG-881
    return r;
}

}  // namespace mg::mgl
