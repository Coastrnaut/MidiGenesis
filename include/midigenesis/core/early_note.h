#pragma once
// MG-5403: which bar a note belongs to when it was played a little early. Humanizing moves a note by at most kMaxEarlyTicks, so the
// first note of a bar can start before the bar line. This is the only place with that number and with this question; MG-5404 (a bar
// written again) and MG-4346 (a paid section edit, whose lanes give their own reach) use it too.
#include "midigenesis/core/time.h"

namespace mg {

inline constexpr int kMaxEarlyTicks = 20;

// True when a note [start, end) belongs to the bar that begins at `line` although it starts before it: it starts at most `reach`
// ticks early and still sounds after the line. A note that ends before or on the line belongs to the bar before.
constexpr bool startsEarlyFor(Tick start, Tick end, Tick line, Tick reach = kMaxEarlyTicks) {
    return start < line && line - start <= reach && end > line;
}

}  // namespace mg
