// MG-1062 motif step and hard register of the context arm (see motif_context.h).
#include "midigenesis/generators/motif_context.h"

#include <algorithm>
#include <cstdlib>

namespace mg::edit {
namespace {

bool isDrums(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

const ChordEvent* chordAt(const std::vector<ChordEvent>& chords, Tick t) {
    const ChordEvent* hit = nullptr;
    for (const auto& ch : chords)
        if (ch.start <= t && t < ch.start + ch.duration && (!hit || ch.start >= hit->start)) hit = &ch;
    return hit;
}

bool chordTone(const ChordEvent& ch, int pitch) {
    const int pc = ((pitch % 12) + 12) % 12;
    return std::find(ch.pitchClasses.begin(), ch.pitchClasses.end(), pc) != ch.pitchClasses.end();
}

std::string where(const TimeMap& tm, Tick t) {
    const auto p = tm.tickToBar(t);
    return std::to_string(p.bar + 1) + "." + std::to_string(p.tickInBar / std::max<Tick>(1, tm.ticksPerBeat(p.bar)) + 1);
}

std::string registerText(int lo, int hi) { return "[" + std::to_string(lo) + "," + std::to_string(hi) + "]"; }

}  // namespace

std::vector<Note> motifHook(const Composition& c, const RegionContext& ctx) {
    std::vector<Note> hook;
    if (!ctx.before.available) return hook;
    for (const auto& t : c.tracks) {
        if (t.id != ctx.track) continue;
        for (const auto& n : t.notes)
            if (n.start >= ctx.before.windowBegin && n.start < ctx.before.windowEnd) hook.push_back(n);
    }
    std::stable_sort(hook.begin(), hook.end(), [](const Note& x, const Note& y) {
        return x.start != y.start ? x.start < y.start : x.pitch < y.pitch;
    });
    return hook;
}

Result<MotifApplication> applyMotifAndRegister(std::vector<Note>& fresh, const std::vector<Note>& hook,
                                               const RegionContext& ctx, const MotifRequest& req,
                                               const TimeMap& timeMap) {
    using R = Result<MotifApplication>;
    MotifApplication app;
    const bool hasRegister = req.registerLow.has_value() && req.registerHigh.has_value();
    const int lo = hasRegister ? *req.registerLow : 0, hi = hasRegister ? *req.registerHigh : 127;
    const bool drums = isDrums(ctx.role);
    const Tick a = ctx.scope.begin, b = ctx.scope.end;
    std::stable_sort(fresh.begin(), fresh.end(), [](const Note& x, const Note& y) { return x.start < y.start; });

    // (1) Motif placement (FR-003/FR-004).
    std::size_t placedCount = 0;
    if (req.motif) {
        if (hook.size() < 2 || fresh.empty()) {
            app.unavailable = !ctx.before.available ? (ctx.before.reason.empty() ? "no_hook" : ctx.before.reason)
                                                    : (hook.size() < 2 ? "no_hook" : "no_fresh_notes");
        } else {
            const std::size_t k = std::min(hook.size(), fresh.size());
            const int anchor = fresh.front().pitch;
            std::vector<Note> placed(fresh.begin(), fresh.begin() + static_cast<std::ptrdiff_t>(k));
            Tick spanEnd = a;
            for (std::size_t i = 0; i < k; ++i) {
                Note& n = placed[i];
                n.start = a + (hook[i].start - ctx.before.windowBegin);
                n.duration = std::max<Tick>(1, std::min(hook[i].duration, b - n.start));
                if (!drums) n.pitch = anchor + (hook[i].pitch - hook.front().pitch);  // drums: rhythm only (own pitch)
                spanEnd = std::max(spanEnd, n.start + 1);
            }
            // Whole-motif octave shift: smallest |shift|, ties upward; only when a register is set or a pitch leaves
            // MIDI range.
            int pmin = 127, pmax = 0;
            for (const auto& n : placed) { pmin = std::min(pmin, n.pitch); pmax = std::max(pmax, n.pitch); }
            if (!drums) {
                const int rlo = std::max(0, lo), rhi = std::min(127, hi);
                std::optional<int> shift;
                for (int m = 0; m <= 10 && !shift; ++m) {
                    for (int s : {m * 12, -m * 12}) {
                        if (pmin + s >= rlo && pmax + s <= rhi) { shift = s; break; }
                    }
                }
                if (!shift)
                    return R::fail("regen.context_conflict",
                                   "the motif from the bar before the region spans pitches " + std::to_string(pmin) + "-" +
                                       std::to_string(pmax) + " and fits register " + registerText(rlo, rhi) +
                                       " in no octave; nothing was changed");
                for (auto& n : placed) n.pitch += *shift;
                app.octaveShift = *shift;
            }
            // Fresh notes after the placed ones that start before the motif's span end are left out.
            Tick motifEnd = a;
            for (const auto& n : placed) motifEnd = std::max(motifEnd, n.start + n.duration);
            std::vector<Note> out = placed;
            for (std::size_t i = k; i < fresh.size(); ++i) {
                if (fresh[i].start < motifEnd) { ++app.leftOut; continue; }
                out.push_back(fresh[i]);
            }
            fresh = std::move(out);
            placedCount = k;
            app.placed = static_cast<int>(k);
        }
    }

    // (2) Register fold of the other fresh notes.
    if (hasRegister && !drums) {
        std::vector<Note> out;
        for (std::size_t i = 0; i < fresh.size(); ++i) {
            Note n = fresh[i];
            if (i < placedCount || (n.pitch >= lo && n.pitch <= hi)) { out.push_back(n); continue; }
            int best = -1;
            for (int p = n.pitch % 12; p <= 127; p += 12)
                if (p >= lo && p <= hi && (best < 0 || std::abs(p - n.pitch) < std::abs(best - n.pitch))) best = p;
            if (best < 0) { ++app.leftOut; continue; }
            n.pitch = best;
            ++app.folded;
            out.push_back(n);
        }
        fresh = std::move(out);
    }

    // (3) Final-beat chord check against the register (FR-005).
    if (hasRegister && !drums && !fresh.empty()) {
        Note& last = *std::max_element(fresh.begin(), fresh.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
        if (last.start >= ctx.finalBeatBegin && last.start >= a && last.start < b) {
            const ChordEvent* ch = chordAt(ctx.finalBeatChords, last.start);
            if (ch && !ch->pitchClasses.empty() && !chordTone(*ch, last.pitch)) {
                int target = -1;
                for (int d = 1; d <= 6 && target < 0; ++d) {
                    if (last.pitch - d >= lo && last.pitch - d <= hi && chordTone(*ch, last.pitch - d)) target = last.pitch - d;
                    else if (last.pitch + d >= lo && last.pitch + d <= hi && chordTone(*ch, last.pitch + d)) target = last.pitch + d;
                }
                if (target < 0)
                    return R::fail("regen.context_conflict",
                                   "chord " + (ch->symbol.empty() ? std::string("(unnamed)") : ch->symbol) + " at " +
                                       where(timeMap, last.start) + " has no tone within 6 semitones of pitch " +
                                       std::to_string(last.pitch) + " inside register " + registerText(lo, hi) +
                                       "; nothing was changed");
                last.pitch = target;
                ++app.retargeted;
            }
        }
    }
    return app;
}

}  // namespace mg::edit
