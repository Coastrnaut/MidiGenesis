#pragma once
// Loop region audition (MG-501). Contract: specs/501-mg-501-loop-region-audition/contracts/loop-region.md.
// The exact time window for listening to selected bars with musical context: the region is bars [fromBar, toBar]
// (1-based, inclusive), the lead-in is the `leadInBars` bars before it and the lead-out the `leadOutBars` bars after
// it, both clamped to the song (bar 1 .. last bar). Ticks come from the song's meter map (barToTick), seconds from its
// tempo map (exact microseconds, MG-513), so a tempo or meter change inside the window is honoured. The audition loops
// the whole window [leadIn start, leadOut end) on the transport; nothing about the song, the mixer or the material
// changes (the same render is reused). Pure: no Qt, no audio device, no network; part of mg_core.
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::transport {

inline constexpr int kMaxLeadBars = 8;  // lead-in and lead-out are 0..8 bars each

struct LoopRegion {
    int fromBar = 1, toBar = 1;          // the selected bars (1-based, inclusive)
    int contextFromBar = 1, contextToBar = 1;  // with lead-in/out, clamped
    Tick contextStart = 0, regionStart = 0, regionEnd = 0, contextEnd = 0;  // half-open ranges
    double contextStartSeconds = 0, regionStartSeconds = 0, regionEndSeconds = 0, contextEndSeconds = 0;
    std::string text() const;  // "Loop bars 5-8 with 1 bar before and 1 after: bars 4-9, 6.000-18.000 s"
};
// Errors: transport.loop_bars (fromBar < 1, toBar < fromBar or beyond the song), transport.loop_context (negative
// lead-in/out or more than 8 bars each).
Result<LoopRegion> planLoopRegion(const Composition& song, int fromBar, int toBar, int leadInBars = 1, int leadOutBars = 1);

}  // namespace mg::transport
