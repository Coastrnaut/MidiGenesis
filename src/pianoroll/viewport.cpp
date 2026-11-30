// Layered piano roll integer viewport transform (MG-407). Qt-free.
#include "midigenesis/pianoroll/viewport.h"

#include <algorithm>
#include <string>

namespace mg::roll {

std::int64_t floorDiv(std::int64_t a, std::int64_t b) {
    std::int64_t q = a / b;
    if ((a % b != 0) && (a < 0)) --q;
    return q;
}

std::int64_t ceilDiv(std::int64_t a, std::int64_t b) {
    std::int64_t q = a / b;
    if ((a % b != 0) && (a > 0)) ++q;
    return q;
}

std::int64_t Viewport::absX(Tick t) const {
    // MG-408: saturate to the tick domain before multiplying so the product stays below 2^63.
    return floorDiv(std::clamp<Tick>(t, -kMaxTick, kMaxTick) * zoom.num, zoom.den);
}

int Viewport::pitchAtY(std::int64_t y) const {
    const std::int64_t row = floorDiv(y + scrollY, rowHeight);
    return int(std::clamp<std::int64_t>(kMaxPitch - row, -1, kMaxPitch + 1));
}

Tick Viewport::firstTickAtX(std::int64_t x) const {
    // Defensive clamp of the absolute pixel (validated viewports never get near it); keeps the product below 2^63.
    const std::int64_t limit = absX(kMaxTick) + 2 * std::int64_t(kMaxViewportExtent);
    const std::int64_t ax = std::clamp<std::int64_t>(x + std::clamp<std::int64_t>(scrollX, -limit, limit), -limit, limit);
    return ceilDiv(ax * zoom.den, zoom.num);
}

PixelRect Viewport::noteRect(const NoteItem& n) const {
    const std::int64_t x0 = xOfTick(n.start);
    const std::int64_t x1 = xOfTick(n.end());
    return {x0, yOfPitch(n.pitch), std::max<std::int64_t>(1, x1 - x0), std::max(1, rowHeight - 1)};
}

TickRange Viewport::ticksCovering(std::int64_t x0, std::int64_t x1) const {
    return {std::min(firstTickAtX(x0), firstTickAtX(x0 + 1) - 1), firstTickAtX(x1)};
}

PitchRange Viewport::visiblePitches() const {
    return {std::clamp(pitchAtY(height - 1), kMinPitch, kMaxPitch), std::clamp(pitchAtY(0), kMinPitch, kMaxPitch)};
}

Status Zoom::validate() const {
    if (num < 1 || num > kMaxZoomNum || den < 1 || den > kMaxZoomDen)
        return Status::fail("pianoroll.zoom_out_of_range", "zoom " + std::to_string(num) + "/" + std::to_string(den) +
                                                                " outside 1..65536 pixels per 1..16777216 ticks");
    return okStatus();
}

Status Viewport::validate() const {
    if (width < 0 || width > kMaxViewportExtent || height < 0 || height > kMaxViewportExtent)
        return Status::fail("pianoroll.viewport_size", "viewport size outside 0..16384");
    if (rowHeight < 1 || rowHeight > kMaxRowHeight) return Status::fail("pianoroll.row_height", "row height outside 1..256");
    if (auto z = zoom.validate(); !z.ok()) return z;
    if (scrollX < minScrollX() || scrollX > maxScrollX() || scrollY < minScrollY() || scrollY > maxScrollY())
        return Status::fail("pianoroll.scroll_out_of_range", "scroll position outside the song's drawable range");
    return okStatus();
}

void Viewport::clampScroll() {
    scrollX = std::clamp(scrollX, minScrollX(), maxScrollX());
    scrollY = std::clamp(scrollY, minScrollY(), maxScrollY());
}

Viewport Viewport::zoomedAt(Zoom z, std::int64_t anchorX) const {
    const Tick t = firstTickAtX(anchorX);
    Viewport v = *this;
    v.zoom = z;
    v.scrollX = v.absX(t) - anchorX;
    return v;
}

}  // namespace mg::roll

