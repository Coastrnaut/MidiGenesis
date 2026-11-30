#pragma once
// Layered piano roll: integer viewport transform (MG-407; exact inverse, validation and grids in MG-408).
// Musical positions are integer ticks and pitch rows; drawing positions are integer device-independent pixels
// relative to the viewport's top-left corner. Zoom is a rational number of pixels per tick (num/den).
#include <cstdint>

#include "midigenesis/core/time.h"
#include "midigenesis/pianoroll/scene.h"

namespace mg::roll {

struct Zoom {
    std::int64_t num = 1;  // pixels
    std::int64_t den = 4;  // per this many ticks
    bool operator==(const Zoom&) const = default;
};

struct PixelRect {  // half-open: x <= px < x + w, y <= py < y + h
    std::int64_t x = 0, y = 0, w = 0, h = 0;
    bool contains(std::int64_t px, std::int64_t py) const { return px >= x && px < x + w && py >= y && py < y + h; }
    bool operator==(const PixelRect&) const = default;
};

std::int64_t floorDiv(std::int64_t a, std::int64_t b);  // b > 0
std::int64_t ceilDiv(std::int64_t a, std::int64_t b);   // b > 0

struct Viewport {
    int width = 800;               // logical pixels
    int height = 400;
    std::int64_t scrollX = 0;      // absolute pixel at the viewport's left edge
    std::int64_t scrollY = 0;      // absolute pixel at the viewport's top edge (row of pitch 127 starts at 0)
    int rowHeight = 8;             // pixels per pitch row
    Zoom zoom{};

    std::int64_t absX(Tick t) const;                  // floor(t * num / den)
    std::int64_t xOfTick(Tick t) const { return absX(t) - scrollX; }
    std::int64_t yOfPitch(int pitch) const { return std::int64_t(kMaxPitch - pitch) * rowHeight - scrollY; }
    int pitchAtY(std::int64_t y) const;               // may fall outside 0..127 above/below the keyboard
    Tick firstTickAtX(std::int64_t x) const;          // smallest t with xOfTick(t) >= x
    PixelRect noteRect(const NoteItem& n) const;      // x0 = x(start), w = max(1, x(end) - x0), h = max(1, rowHeight-1)
    // Tick range guaranteed to contain every note whose rectangle intersects columns [x0, x1) (a superset;
    // callers filter by noteRect): begin = min(firstTickAtX(x0), firstTickAtX(x0 + 1) - 1), end = firstTickAtX(x1).
    TickRange ticksCovering(std::int64_t x0, std::int64_t x1) const;
    TickRange visibleTicks() const { return ticksCovering(0, width); }
    PitchRange visiblePitches() const;                // clamped to 0..127
};

}  // namespace mg::roll
