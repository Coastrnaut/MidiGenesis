// Loop region audition (MG-501). See include/midigenesis/core/loop_region.h.
#include "midigenesis/core/loop_region.h"

#include <algorithm>
#include <cstdio>

namespace mg::transport {

namespace {
// The same conversion the transport and the bar-step commands use (MG-525), so loop bounds land on their bar lines.
double secondsAt(const TimeMap& m, Tick t) { return m.tickToSeconds(t); }
}  // namespace

std::string LoopRegion::text() const {
    char buf[256];
    std::snprintf(buf, sizeof(buf), "Loop bars %d-%d with %d bar(s) before and %d after: bars %d-%d, %.3f-%.3f s (ticks %lld-%lld)", fromBar,
                  toBar, fromBar - contextFromBar, contextToBar - toBar, contextFromBar, contextToBar, contextStartSeconds, contextEndSeconds,
                  static_cast<long long>(contextStart), static_cast<long long>(contextEnd));
    return buf;
}

Result<LoopRegion> planLoopRegion(const Composition& song, int fromBar, int toBar, int leadInBars, int leadOutBars) {
    const int bars = std::max(1, song.totalBars());
    if (fromBar < 1 || toBar < fromBar || toBar > bars)
        return Error{"transport.loop_bars", "choose bars between 1 and " + std::to_string(bars) + " with the first not after the last"};
    if (leadInBars < 0 || leadOutBars < 0 || leadInBars > kMaxLeadBars || leadOutBars > kMaxLeadBars)
        return Error{"transport.loop_context", "lead-in and lead-out are 0 to " + std::to_string(kMaxLeadBars) + " bars"};
    LoopRegion r;
    r.fromBar = fromBar;
    r.toBar = toBar;
    r.contextFromBar = std::max(1, fromBar - leadInBars);
    r.contextToBar = std::min(bars, toBar + leadOutBars);
    const TimeMap& m = song.timeMap;
    r.contextStart = m.barToTick(r.contextFromBar - 1);
    r.regionStart = m.barToTick(fromBar - 1);
    r.regionEnd = m.barToTick(toBar);
    r.contextEnd = m.barToTick(r.contextToBar);
    r.contextStartSeconds = secondsAt(m, r.contextStart);
    r.regionStartSeconds = secondsAt(m, r.regionStart);
    r.regionEndSeconds = secondsAt(m, r.regionEnd);
    r.contextEndSeconds = secondsAt(m, r.contextEnd);
    return r;
}

}  // namespace mg::transport
