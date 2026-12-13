// Layered piano roll grid divisions, snapping and quantize preview (MG-417). Qt-free.
#include "midigenesis/pianoroll/snap.h"

#include "midigenesis/pianoroll/gesture.h"  // pitchName

#include <algorithm>
#include <limits>
#include <numeric>

namespace mg::roll {

namespace {

bool powerOfTwo(int v) { return v > 0 && (v & (v - 1)) == 0; }

struct BarSpan {
    int bar = 0;
    Tick start = 0, end = 0;
};

BarSpan barOf(Tick t, const TimeMap& tm) {
    BarSpan b;
    b.bar = tm.tickToBar(std::max<Tick>(0, t)).bar;
    b.start = tm.barToTick(b.bar);
    b.end = tm.barToTick(b.bar + 1);
    return b;
}

Tick posIn(const BarSpan& b, const TickStep& s, std::int64_t k) {
    return std::min(b.end, b.start + floorDiv(k * s.num, s.den));
}

std::int64_t indexAtOrBefore(const BarSpan& b, const TickStep& s, Tick t) {
    return floorDiv((t - b.start) * s.den, s.num);
}

std::string id(StableId v) { return std::to_string(v); }

// MG-1560: grid position k of a bar, with every second one moved to `swing` percent of its pair of steps.
Tick swungIn(const BarSpan& b, const TickStep& s, std::int64_t k, int swing) {
    if (k % 2 == 0) return posIn(b, s, k);
    const Tick from = posIn(b, s, k - 1), to = posIn(b, s, k + 1);
    return from + (to - from) * swing / 100;
}

Tick snapSwung(Tick t, const GridDivision& div, const TimeMap& tm, int swing) {
    if (t <= 0) return 0;
    const BarSpan b = barOf(t, tm);
    const TickStep s = gridStep(div, tm, b.bar);
    const std::int64_t at = std::max<std::int64_t>(0, indexAtOrBefore(b, s, t) - 1);
    Tick best = b.end;
    for (std::int64_t k = at; k <= at + 3; ++k) {
        const Tick p = swungIn(b, s, k, swing);
        const Tick d = p < t ? t - p : p - t, e = best < t ? t - best : best - t;
        if (d < e || (d == e && p < best)) best = p;
    }
    return best;
}

}  // namespace

Status GridDivision::validate() const {
    auto bad = [](std::string m) { return Status::fail("pianoroll.grid_bad_division", std::move(m)); };
    if (kind != Kind::Note) {
        if (tupletActual != 1 || tupletNormal != 1 || dotted) return bad("bar and beat grids have no tuplet or dot");
        return okStatus();
    }
    if (!powerOfTwo(denominator) || denominator > 64) return bad("note value must be 1/1 .. 1/64 (power of two)");
    if (tupletActual < 1 || tupletActual > 15 || tupletNormal < 1 || tupletNormal > 15)
        return bad("tuplet numbers must be 1..15");
    if ((tupletActual == 1) != (tupletNormal == 1)) return bad("a tuplet needs both numbers (e.g. 3:2)");
    if (dotted && tupletActual != 1) return bad("a dotted grid cannot also be a tuplet");
    return okStatus();
}

std::string GridDivision::label() const {
    if (kind == Kind::Bar) return "Bar";
    if (kind == Kind::Beat) return "Beat";
    std::string s = "1/" + std::to_string(denominator);
    if (dotted) return s + " dotted";
    if (tupletActual == 3 && tupletNormal == 2) return s + " triplet";
    if (tupletActual != 1) return s + " " + std::to_string(tupletActual) + ":" + std::to_string(tupletNormal);
    return s;
}

GridDivision barDivision() { GridDivision d; d.kind = GridDivision::Kind::Bar; return d; }
GridDivision beatDivision() { GridDivision d; d.kind = GridDivision::Kind::Beat; return d; }
GridDivision noteDivision(int denominator, int actual, int normal) {
    GridDivision d;
    d.denominator = denominator;
    d.tupletActual = actual;
    d.tupletNormal = normal;
    return d;
}

TickStep gridStep(const GridDivision& div, const TimeMap& tm, int bar) {
    TickStep s;
    switch (div.kind) {
        case GridDivision::Kind::Bar: s = {tm.ticksPerBar(bar), 1}; break;
        case GridDivision::Kind::Beat: s = {tm.ticksPerBeat(bar), 1}; break;
        case GridDivision::Kind::Note:
            // whole note = 4 * ppq; value = whole / denominator; tuplet: x normal / actual; dotted: x 3 / 2.
            s.num = std::int64_t(4) * tm.ppq() * div.tupletNormal * (div.dotted ? 3 : 1);
            s.den = std::int64_t(div.denominator) * div.tupletActual * (div.dotted ? 2 : 1);
            break;
    }
    if (s.num <= 0) s = {1, 1};
    const std::int64_t g = std::gcd(s.num, s.den);
    return {s.num / g, s.den / g};
}

Tick gridPosition(const GridDivision& div, const TimeMap& tm, int bar, std::int64_t k) {
    BarSpan b{bar, tm.barToTick(bar), tm.barToTick(bar + 1)};
    return posIn(b, gridStep(div, tm, bar), std::max<std::int64_t>(0, k));
}

Tick gridFloor(Tick t, const GridDivision& div, const TimeMap& tm) {
    if (t <= 0) return 0;
    const BarSpan b = barOf(t, tm);
    const TickStep s = gridStep(div, tm, b.bar);
    const std::int64_t k = indexAtOrBefore(b, s, t);
    const Tick p1 = posIn(b, s, k + 1);
    return p1 <= t ? p1 : posIn(b, s, k);
}

Tick gridNext(Tick t, const GridDivision& div, const TimeMap& tm) {
    if (t < 0) return 0;
    const BarSpan b = barOf(t, tm);
    const TickStep s = gridStep(div, tm, b.bar);
    std::int64_t k = indexAtOrBefore(b, s, t) + 1;
    Tick p = posIn(b, s, k);
    while (p <= t) p = posIn(b, s, ++k);  // at most a few steps (floor rounding); bar end bounds it
    return p;
}

Tick snapTick(Tick t, const GridDivision& div, const TimeMap& tm) {
    if (t <= 0) return 0;
    const Tick lo = gridFloor(t, div, tm);
    if (lo == t) return t;
    const Tick hi = gridNext(t, div, tm);
    return (t - lo) <= (hi - t) ? lo : hi;  // ties -> earlier
}

DivisionLines divisionLines(const Viewport& vp, const TimeMap& tm, const GridDivision& div, int minPx) {
    DivisionLines out;
    out.base = gridLines(vp, tm);
    if (div.kind != GridDivision::Kind::Note || !div.validate().ok() || out.base.outOfRange) return out;
    const TickRange vis = vp.visibleTicks();
    Tick from = std::max<Tick>(0, vis.begin);
    if (vis.end <= from) return out;
    std::int64_t lastX = std::numeric_limits<std::int64_t>::min() / 2;
    const std::size_t cap = std::size_t(vp.width) + 2;
    int bar = tm.tickToBar(from).bar;
    for (std::size_t iter = 0; iter < cap; ++iter, ++bar) {
        BarSpan b{bar, tm.barToTick(bar), tm.barToTick(bar + 1)};
        if (b.start >= vis.end) return out;
        const TickStep s = gridStep(div, tm, bar);
        // Step in pixels (rounded down); too dense -> no sub lines in this bar.
        const std::int64_t stepPx = (s.num * vp.zoom.num) / (s.den * vp.zoom.den);
        if (stepPx < minPx) {
            out.subOmitted = true;
            continue;
        }
        const Tick beat = tm.ticksPerBeat(bar);
        std::int64_t k = std::max<std::int64_t>(0, indexAtOrBefore(b, s, std::max(from, b.start)));
        for (Tick p = posIn(b, s, k); p < b.end && p < vis.end; p = posIn(b, s, ++k)) {
            if ((p - b.start) % beat == 0) continue;  // drawn as bar/beat line
            const std::int64_t x = vp.xOfTick(p);
            if (x < 0 || x >= vp.width || x - lastX < minPx) continue;
            out.sub.push_back(x);
            lastX = x;
        }
    }
    out.subOmitted = true;  // iteration cap reached (bars narrower than a pixel)
    return out;
}

std::string QuantizePreview::summary() const {
    return std::to_string(changes.size()) + (changes.size() == 1 ? " note moves" : " notes move") + ", " +
           std::to_string(unchanged) + " already on the grid" +
           (outside ? ", " + std::to_string(outside) + " outside the time range" : std::string());
}

Result<QuantizePreview> quantizePreview(const Composition& song, const std::vector<NoteTarget>& targets,
                                        const QuantizeOptions& opt) {
    using R = Result<QuantizePreview>;
    if (Status v = opt.division.validate(); !v.ok()) return R::fail(v.error().code, v.error().message);
    if (opt.strengthPercent < 1 || opt.strengthPercent > 100)
        return R::fail("pianoroll.quantize_bad_strength", "strength must be 1..100 percent");
    if (opt.swingPercent != 0 && (opt.swingPercent < 50 || opt.swingPercent > 75))
        return R::fail("pianoroll.quantize_bad_swing", "swing must be 50..75 percent, or 0 for none");
    const TimeMap& tm = song.timeMap;
    auto toward = [&](Tick from, Tick to) {
        const Tick d = to - from;
        if (d == 0) return from;
        const Tick mag = ((d < 0 ? -d : d) * opt.strengthPercent + 99) / 100;  // rounded toward the grid
        return from + (d < 0 ? -mag : mag);
    };
    auto nearest = [&](Tick t) {
        return opt.swingPercent ? snapSwung(t, opt.division, tm, opt.swingPercent) : snapTick(t, opt.division, tm);
    };
    QuantizePreview p;
    std::vector<NoteTarget> sorted = targets;
    std::sort(sorted.begin(), sorted.end(), [](const NoteTarget& a, const NoteTarget& b) { return a.noteId < b.noteId; });
    for (const NoteTarget& t : sorted) {
        const Note* note = nullptr;
        for (const Track& tr : song.tracks)
            if (tr.id == t.trackId)
                for (const Note& n : tr.notes)
                    if (n.id == t.noteId) note = &n;
        if (!note) return R::fail("pianoroll.note_missing", "note " + id(t.noteId) + " is not in track " + id(t.trackId));
        if (!opt.window.empty() && (note->start < opt.window.begin || note->start >= opt.window.end)) {
            ++p.outside;
            continue;
        }
        QuantizeChange c{t.noteId, t.trackId, note->start, note->start, note->duration, note->duration};
        if (opt.starts) c.newStart = toward(note->start, nearest(note->start));
        if (opt.ends) {
            Tick end = toward(note->start + note->duration, nearest(note->start + note->duration));
            if (end <= c.newStart) end = gridNext(c.newStart, opt.division, tm);
            c.newDuration = std::max<Tick>(1, end - c.newStart);
        }
        if (c.newStart + c.newDuration > kMaxTick) c.newDuration = std::max<Tick>(1, kMaxTick - c.newStart);
        if (c.newStart == c.oldStart && c.newDuration == c.oldDuration) ++p.unchanged;
        else p.changes.push_back(c);
    }
    return p;
}

std::vector<std::string> quantizeReasons(const QuantizePreview& p, const Composition& song, const QuantizeOptions& opt) {
    const std::string line = opt.swingPercent ? "nearest line of the grid with " + std::to_string(opt.swingPercent) + " % swing" : "nearest grid line";
    const std::string way = opt.strengthPercent < 100 ? std::to_string(opt.strengthPercent) + " % of the way to the " + line : "to the " + line;
    const auto ticks = [](Tick n) { return std::to_string(n) + (n == 1 ? " tick" : " ticks"); };
    std::vector<std::string> out;
    for (const QuantizeChange& c : p.changes) {
        const Note* note = nullptr;
        for (const Track& t : song.tracks)
            if (t.id == c.trackId)
                for (const Note& n : t.notes)
                    if (n.id == c.noteId) note = &n;
        if (!note) continue;
        std::string s = pitchName(note->pitch) + " in bar " + std::to_string(song.timeMap.tickToBar(c.oldStart).bar + 1) + ": ";
        const Tick d = c.newStart - c.oldStart;
        if (d != 0) s += ticks(d < 0 ? -d : d) + (d < 0 ? " earlier, " : " later, ") + way;
        if (c.newDuration != c.oldDuration)
            s += (d != 0 ? "; " : "") + ticks(c.newDuration) + " long instead of " + std::to_string(c.oldDuration) + ", so that it ends on the grid";
        out.push_back(std::move(s));
    }
    return out;
}

NoteEdit quantizeEdit(const QuantizePreview& p, const std::string& scopeToken) {
    NoteEdit e;
    e.kind = EditKind::Timing;
    e.scopeToken = scopeToken;
    for (const QuantizeChange& c : p.changes) {
        e.targets.push_back({c.noteId, c.trackId});
        e.timings.push_back({c.noteId, c.newStart, c.newDuration});
    }
    return e;
}

}  // namespace mg::roll
