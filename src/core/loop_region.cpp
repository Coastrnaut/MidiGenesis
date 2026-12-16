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

Result<std::vector<LoopPass>> planLoopPasses(const LoopRegion& region, int passes) {
    if (passes < 1 || passes > kMaxLoopPasses)
        return Error{"transport.loop_passes", "choose 1 to " + std::to_string(kMaxLoopPasses) + " passes"};
    std::vector<LoopPass> out;
    for (int n = 1; n <= passes; ++n) {
        LoopPass p;
        p.number = n;
        p.start = n == 1 ? region.contextStart : region.regionStart;
        p.startSeconds = n == 1 ? region.contextStartSeconds : region.regionStartSeconds;
        p.end = region.contextEnd;
        p.endSeconds = region.contextEndSeconds;
        out.push_back(p);
    }
    return out;
}

Result<Composition> transposedAudition(const Composition& song, const LoopRegion& region, int semitones) {
    if (semitones < -kMaxLoopTranspose || semitones > kMaxLoopTranspose)
        return Error{"transport.loop_transpose", "choose a shift of " + std::to_string(-kMaxLoopTranspose) + " to " +
                                                     std::to_string(kMaxLoopTranspose) + " semitones"};
    Composition out = song;
    if (semitones == 0) return out;
    for (Track& t : out.tracks) {
        if (t.channel == kPercussionChannel || t.role == TrackRole::Drums) continue;
        for (Note& n : t.notes) {
            if (n.start < region.regionStart || n.start >= region.regionEnd) continue;
            const int shifted = n.pitch + semitones;
            if (shifted < 0 || shifted > 127)
                return Error{"transport.loop_transpose_range", "track '" + t.name + "', bar " + std::to_string(song.timeMap.tickToBar(n.start).bar + 1) +
                                                                   ": note " + std::to_string(n.pitch) + " shifted by " + std::to_string(semitones) +
                                                                   " would leave the MIDI range 0 to 127"};
            n.pitch = shifted;
        }
    }
    return out;
}

}  // namespace mg::transport
