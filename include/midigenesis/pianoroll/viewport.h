#pragma once
// Layered piano roll: integer viewport transform (MG-407; exact inverse, validation and grids in MG-408).
// Musical positions are integer ticks and pitch rows; drawing positions are integer device-independent pixels
// relative to the viewport's top-left corner. Zoom is a rational number of pixels per tick (num/den).
#include <cstdint>
#include <vector>

#include "midigenesis/core/time.h"
#include "midigenesis/pianoroll/scene.h"

namespace mg::roll {

// MG-408 bounds: every intermediate product stays below 2^63 (tick x num <= 2^56).
inline constexpr int kMaxViewportExtent = 16384;
inline constexpr int kMaxRowHeight = 256;
inline constexpr std::int64_t kMaxZoomNum = 65536;
inline constexpr std::int64_t kMaxZoomDen = std::int64_t(1) << 24;

struct Zoom {
    std::int64_t num = 1;  // pixels
    std::int64_t den = 4;  // per this many ticks
    bool operator==(const Zoom&) const = default;
    Status validate() const;  // pianoroll.zoom_out_of_range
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
    // MG-1503: the pitch rows shown, highest pitch first; empty = all 128. A pitch without a row lies far outside the view.
    std::vector<int> rows{};

    int rowCount() const { return rows.empty() ? kMaxPitch + 1 : int(rows.size()); }
    std::int64_t rowOfPitch(int pitch) const;                  // row index from the top; -1 when the pitch has no row
    int shownPitch(int pitch, bool upwards) const;             // the pitch, or the nearest one with a row that way (else the other way)

    std::int64_t absX(Tick t) const;                  // floor(clamp(t, -kMaxTick, kMaxTick) * num / den)
    std::int64_t xOfTick(Tick t) const { return absX(t) - scrollX; }
    std::int64_t yOfPitch(int pitch) const;
    int pitchAtY(std::int64_t y) const;               // may fall outside 0..127 above/below the keyboard
    int dragPitchAtY(std::int64_t y) const;           // as pitchAtY; with chosen rows, the first or last of them outside
    Tick firstTickAtX(std::int64_t x) const;          // smallest t with xOfTick(t) >= x
    PixelRect noteRect(const NoteItem& n) const;      // x0 = x(start), w = max(1, x(end) - x0), h = max(1, rowHeight-1)
    // Tick range guaranteed to contain every note whose rectangle intersects columns [x0, x1) (a superset;
    // callers filter by noteRect): begin = min(firstTickAtX(x0), firstTickAtX(x0 + 1) - 1), end = firstTickAtX(x1).
    TickRange ticksCovering(std::int64_t x0, std::int64_t x1) const;
    TickRange visibleTicks() const { return ticksCovering(0, width); }
    PitchRange visiblePitches() const;                // clamped to 0..127

    // MG-408: exact inverse, anchored zoom and bounds.
    TickRange pixelSpan(std::int64_t x) const { return {firstTickAtX(x), firstTickAtX(x + 1)}; }  // may be empty
    Tick tickAtX(std::int64_t x) const { return firstTickAtX(x + 1) - 1; }  // largest t with xOfTick(t) <= x
    // Keeps the anchor tick (first tick of the anchor pixel) inside the anchor pixel's span at the new zoom.
    Viewport zoomedAt(Zoom z, std::int64_t anchorX) const;
    std::int64_t minScrollX() const { return -kMaxViewportExtent; }
    std::int64_t maxScrollX() const { return absX(kMaxTick); }
    std::int64_t minScrollY() const { return -kMaxViewportExtent; }
    std::int64_t maxScrollY() const { return std::int64_t(rowCount()) * rowHeight; }
    // Errors: pianoroll.viewport_size, pianoroll.row_height, pianoroll.zoom_out_of_range, pianoroll.scroll_out_of_range.
    Status validate() const;
    void clampScroll();
    bool operator==(const Viewport&) const = default;  // MG-418: exact pan round trips
};

}  // namespace mg::roll
