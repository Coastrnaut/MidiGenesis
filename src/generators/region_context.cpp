// MG-1061 region context, context step and join diagnostic (see region_context.h).
#include "midigenesis/generators/region_context.h"

#include <algorithm>

namespace mg::edit {
namespace {

Tick songEnd(const Composition& c) {
    Tick end = c.endTick();
    for (const auto& ch : c.chords) end = std::max(end, ch.start + ch.duration);
    return end;
}

const Track* trackOf(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

const ChordEvent* chordAt(const std::vector<ChordEvent>& chords, Tick t) {
    const ChordEvent* hit = nullptr;
    for (const auto& ch : chords)
        if (ch.start <= t && t < ch.start + ch.duration && (!hit || ch.start >= hit->start)) hit = &ch;
    return hit;
}

bool chordTone(const ChordEvent* ch, int pitch) {
    if (!ch) return false;
    const int pc = ((pitch % 12) + 12) % 12;
    return std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc) != ch->pitchClasses.end();
}

// One beat (4 x PPQ / denominator) of the bar containing `tick`.
Tick beatAt(const TimeMap& tm, Tick tick) { return tm.ticksPerBeat(tm.tickToBar(std::max<Tick>(0, tick)).bar); }

bool isDrums(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

void fillSide(const Composition& c, const Track* own, StableId track, ContextSide& side, Tick wb, Tick we) {
    side.windowBegin = wb;
    side.windowEnd = we;
    bool anyNote = false;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) {
            if (n.start < wb || n.start >= we) continue;
            anyNote = true;
            if (t.id != track) side.otherOnsets.push_back(n.start);
        }
    std::sort(side.otherOnsets.begin(), side.otherOnsets.end());
    side.otherOnsets.erase(std::unique(side.otherOnsets.begin(), side.otherOnsets.end()), side.otherOnsets.end());
    bool chordInWindow = false;
    for (const auto& ch : c.chords)
        if (ch.start < we && wb < ch.start + ch.duration) chordInWindow = true;
    (void)own;
    if (!anyNote && !chordInWindow) {
        side.available = false;
        side.reason = "empty_window";
    } else {
        side.available = true;
    }
}

}  // namespace

RegionContext buildRegionContext(const Composition& c, const RegenScope& scope, StableId track) {
    return buildRegionContext(c, scope, track, ContextWindows{});
}

RegionContext buildRegionContext(const Composition& c, const RegenScope& scope, StableId track, const ContextWindows& windows) {
    RegionContext ctx;
    ctx.scope = scope;
    ctx.track = track;
    const Track* own = trackOf(c, track);
    if (own) ctx.role = own->role;
    const Tick a = scope.begin, b = scope.end, end = songEnd(c);
    const auto& tm = c.timeMap;
    // Before: from the start of the bar holding a - 1 up to a.
    if (a <= 0) {
        ctx.before.reason = "song_start";
    } else {
        const Tick wb = windows.before ? windows.before->first : tm.barToTick(tm.tickToBar(a - 1).bar);
        const Tick wbEnd = windows.before ? windows.before->second : a;  // MG-2208: the chosen section
        fillSide(c, own, track, ctx.before, wb, wbEnd);
        if (const ChordEvent* ch = chordAt(c.chords, a)) ctx.before.chord = *ch;
        if (own)
            for (const auto& n : own->notes)
                if (n.start >= wb && n.start < wbEnd && (!ctx.before.nearestNote || n.start >= ctx.before.nearestNote->start))
                    ctx.before.nearestNote = n;
    }
    // After: from b to the end of the bar starting at or holding b, clamped to the song end.
    if (b >= end) {
        ctx.after.reason = "song_end";
    } else {
        const auto bp = tm.tickToBar(b);
        const Tick ab = windows.after ? windows.after->first : b;  // MG-2208: the chosen section
        const Tick we = std::min(end, windows.after ? windows.after->second : tm.barToTick(bp.bar + 1));
        fillSide(c, own, track, ctx.after, ab, we);
        if (const ChordEvent* ch = chordAt(c.chords, b)) ctx.after.chord = *ch;
        if (own)
            for (const auto& n : own->notes)
                if (n.start >= ab && n.start < we && (!ctx.after.nearestNote || n.start < ctx.after.nearestNote->start))
                    ctx.after.nearestNote = n;
    }
    if (b > a) {
        ctx.finalBeatBegin = std::max(a, b - beatAt(tm, b - 1));
        for (const auto& ch : c.chords)
            if (ch.start < b && ctx.finalBeatBegin < ch.start + ch.duration) ctx.finalBeatChords.push_back(ch);
    }
    return ctx;
}

ContextApplication applyContext(std::vector<Note>& fresh, const RegionContext& ctx, int low, int high,
                                const std::vector<Note>& retained) {
    ContextApplication app;
    if (ctx.unavailable()) {
        app.unavailable = true;
        return app;
    }
    std::stable_sort(fresh.begin(), fresh.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
    const Tick a = ctx.scope.begin, b = ctx.scope.end;
    // (a) Pickup: the latest end of a retained note of the track that starts before a and sounds past a.
    Tick pickupEnd = -1;
    for (const auto& n : retained)
        if (n.start < a && n.start + n.duration > a) pickupEnd = std::max(pickupEnd, n.start + n.duration);
    if (pickupEnd > a) {
        std::vector<Note> out;
        for (std::size_t i = 0; i < fresh.size(); ++i) {
            Note n = fresh[i];
            if (n.start >= pickupEnd || n.start < a) { out.push_back(n); continue; }
            const Tick next = i + 1 < fresh.size() ? fresh[i + 1].start : b;
            if (next - pickupEnd >= kMinCollisionRemainder) {
                const Tick end = std::min(n.start + n.duration, next);
                n.duration = std::max<Tick>(end - pickupEnd, kMinCollisionRemainder);
                n.duration = std::min(n.duration, next - pickupEnd);
                n.start = pickupEnd;
                out.push_back(n);
                ++app.delayed;
            } else {
                ++app.dropped;
            }
        }
        fresh = std::move(out);
    }
    // (b) Final-beat retarget of the last fresh note.
    if (!isDrums(ctx.role) && !fresh.empty()) {
        auto last = std::max_element(fresh.begin(), fresh.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
        Note& n = *last;
        if (n.start >= ctx.finalBeatBegin && n.start >= a && n.start < b) {
            const ChordEvent* ch = chordAt(ctx.finalBeatChords, n.start);
            if (ch && !ch->pitchClasses.empty() && !chordTone(ch, n.pitch)) {
                int target = -1;
                for (int d = 1; d <= 6 && target < 0; ++d) {
                    if (chordTone(ch, n.pitch - d)) target = n.pitch - d;  // ties go to the lower pitch
                    else if (chordTone(ch, n.pitch + d)) target = n.pitch + d;
                }
                bool ok = target >= low && target <= high && target >= 0 && target <= 127;
                if (ok)
                    for (const auto& r : retained)
                        if (r.pitch == target && n.start < r.start + std::max<Tick>(r.duration, 1) &&
                            r.start < n.start + std::max<Tick>(n.duration, 1))
                            ok = false;
                if (ok) n.pitch = target;
                else ++app.targetSkipped;
            }
        }
    }
    return app;
}

JoinDiagnostic joinDiagnostic(const Composition& c, const RegenScope& scope, StableId track) {
    JoinDiagnostic d;
    const RegionContext ctx = buildRegionContext(c, scope, track);
    d.contextUnavailable = ctx.unavailable();
    const Track* own = trackOf(c, track);
    if (!own) return d;
    const Tick a = scope.begin, b = scope.end;
    if (ctx.after.chord) d.chordAtEnd = ctx.after.chord->symbol.empty() ? "no_chord" : ctx.after.chord->symbol;
    const Note* first = nullptr;
    const Note* last = nullptr;
    for (const auto& n : own->notes) {
        if (n.start < a || n.start >= b) continue;
        if (!first || n.start < first->start) first = &n;
        if (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch)) last = &n;
    }
    if (last) {
        d.lastNote = *last;
        d.prepared = chordTone(chordAt(c.chords, last->start), last->pitch);
    }
    if (ctx.after.nearestNote) {
        d.nextNote = ctx.after.nearestNote;
        d.resolved = chordTone(chordAt(c.chords, d.nextNote->start), d.nextNote->pitch);
    }
    if (d.lastNote && d.nextNote) d.interval = d.nextNote->pitch - d.lastNote->pitch;
    if (first) {
        d.entryOffset = first->start - a;
        for (const auto& n : own->notes)
            if (n.start < a && n.start + n.duration > a && first->start < n.start + n.duration) d.overlapsPickup = true;
    }
    const Tick beat = beatAt(c.timeMap, b);
    for (const auto& t : c.tracks) {
        if (t.id == track) continue;
        for (const auto& n : t.notes)
            if (n.start >= b && n.start < b + beat && (!d.accentTick || n.start < *d.accentTick)) d.accentTick = n.start;
    }
    if (d.accentTick && last) d.accentDistance = *d.accentTick - last->start;
    return d;
}

std::string joinDiagnosticText(const JoinDiagnostic& d) {
    auto note = [](const std::optional<Note>& n, const char* none) {
        return n ? std::to_string(n->start) + " " + std::to_string(n->pitch) : std::string(none);
    };
    auto opt = [](const std::optional<Tick>& t) { return t ? std::to_string(*t) : std::string("none"); };
    std::string o;
    o += "chord_at_end: " + d.chordAtEnd + "\n";
    o += "last_note: " + note(d.lastNote, "none") + "\n";
    o += std::string("prepared: ") + (d.prepared ? "yes" : "no") + "\n";
    o += "next_note: " + note(d.nextNote, "no_following_note") + "\n";
    o += std::string("resolved: ") + (d.resolved ? "yes" : "no") + "\n";
    o += "interval: " + (d.interval ? std::to_string(*d.interval) : std::string("none")) + "\n";
    o += "entry_offset: " + opt(d.entryOffset) + "\n";
    o += std::string("overlaps_pickup: ") + (d.overlapsPickup ? "yes" : "no") + "\n";
    o += "accent_tick: " + opt(d.accentTick) + "\n";
    o += "accent_distance: " + opt(d.accentDistance) + "\n";
    o += std::string("context_unavailable: ") + (d.contextUnavailable ? "yes" : "no") + "\n";
    return o;
}

}  // namespace mg::edit
