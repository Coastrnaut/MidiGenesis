#pragma once
// Layered piano roll: bar and beat grid lines from the song's meter map (MG-408). Qt-free.
// Bar lines sit at exact bar-start ticks (variable meter); the count is bounded by the viewport width.
#include <cstdint>
#include <vector>

#include "midigenesis/core/time.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

enum class GridKind : std::uint8_t { Bar, Beat };

struct GridLine {
    GridKind kind = GridKind::Bar;
    int bar = 0;
    Tick tick = 0;
    std::int64_t x = 0;  // viewport-relative, 0 <= x < width
    bool operator==(const GridLine&) const = default;
};

struct GridLines {
    std::vector<GridLine> lines;  // left to right
    bool barsThinned = false;     // some bars narrower than minBarPx were skipped
    bool beatsOmitted = false;    // beats narrower than minBeatPx were not drawn
    bool outOfRange = false;      // bar index could exceed INT_MAX: no lines produced
};

// Walks bars left to right. A bar line is drawn when it is at least minBarPx right of the previous drawn line;
// after a narrow bar the walk jumps to the first bar starting at or after firstTickAtX(lastX + minBarPx).
// Beat lines are drawn inside a bar only when a beat is at least minBeatPx wide.
GridLines gridLines(const Viewport& vp, const TimeMap& tm, int minBarPx = 2, int minBeatPx = 6);

}  // namespace mg::roll
