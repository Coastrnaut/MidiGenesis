// Layered piano roll bar and beat grid lines (MG-408). Qt-free.
#include "midigenesis/pianoroll/grid.h"

#include <algorithm>
#include <climits>

namespace mg::roll {

GridLines gridLines(const Viewport& vp, const TimeMap& tm, int minBarPx, int minBeatPx) {
    GridLines out;
    const TickRange vis = vp.visibleTicks();
    const Tick t0 = std::max<Tick>(0, vis.begin);
    const Tick t1 = std::min<Tick>(vis.end, kMaxTick + 1);
    if (vp.width <= 0 || t1 <= t0) return out;
    // TimeMap bar indices are int: refuse when the last visible bar index could exceed INT_MAX, judged by the
    // song's shortest bar (an upper bound on the bar count up to t1).
    Tick minBarTicks = 0;
    for (const auto& m : tm.meters()) {
        const Tick len = tm.ticksPerBar(m.bar);
        if (len > 0 && (minBarTicks == 0 || len < minBarTicks)) minBarTicks = len;
    }
    minBarTicks = std::max<Tick>(1, minBarTicks);
    if (t1 / minBarTicks >= Tick(INT_MAX) - 2) {
        out.outOfRange = true;
        return out;
    }
    int bar = tm.tickToBar(t0).bar;
    std::int64_t lastBarX = LLONG_MIN;
    const int guardLimit = 2 * vp.width + 8;
    for (int guard = 0; guard < guardLimit; ++guard) {
        const Tick bt = tm.barToTick(bar);
        if (bt >= t1) break;
        const std::int64_t x = vp.xOfTick(bt);
        if (x >= vp.width) break;
        const Tick len = tm.ticksPerBar(bar);
        if (x >= 0) {
            if (lastBarX == LLONG_MIN || x - lastBarX >= minBarPx) {
                out.lines.push_back({GridKind::Bar, bar, bt, x});
                lastBarX = x;
            } else {
                out.barsThinned = true;
            }
        }
        const Tick beat = tm.ticksPerBeat(bar);
        const bool multiBeat = beat > 0 && beat < len;
        if (multiBeat && vp.absX(bt + beat) - vp.absX(bt) >= minBeatPx) {
            for (Tick t = bt + beat; t < bt + len && t < t1; t += beat) {
                const std::int64_t bx = vp.xOfTick(t);
                if (bx >= vp.width) break;
                if (bx >= 0) out.lines.push_back({GridKind::Beat, bar, t, bx});
            }
        } else if (multiBeat) {
            out.beatsOmitted = true;
        }
        int next = bar + 1;
        if (vp.absX(bt + len) - vp.absX(bt) < minBarPx) {
            // Narrow bars: jump to the first bar starting at or after minBarPx beyond the last drawn line.
            const std::int64_t fromX = (lastBarX == LLONG_MIN ? std::max<std::int64_t>(x, 0) : lastBarX) + minBarPx;
            const Tick target = std::max<Tick>(vp.firstTickAtX(fromX), 0);
            if (target >= t1) break;
            const BarPosition bp = tm.tickToBar(target);
            const int jump = bp.tickInBar == 0 ? bp.bar : bp.bar + 1;
            if (jump > next) {
                out.barsThinned = true;
                next = jump;
            }
        }
        bar = next;
    }
    return out;
}

}  // namespace mg::roll
