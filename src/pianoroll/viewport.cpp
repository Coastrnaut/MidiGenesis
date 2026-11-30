// Layered piano roll integer viewport transform (MG-407). Qt-free.
#include "midigenesis/pianoroll/viewport.h"

#include <algorithm>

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

std::int64_t Viewport::absX(Tick t) const { return floorDiv(t * zoom.num, zoom.den); }

int Viewport::pitchAtY(std::int64_t y) const {
    const std::int64_t row = floorDiv(y + scrollY, rowHeight);
    return int(std::clamp<std::int64_t>(kMaxPitch - row, -1, kMaxPitch + 1));
}

Tick Viewport::firstTickAtX(std::int64_t x) const { return ceilDiv((x + scrollX) * zoom.den, zoom.num); }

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

}  // namespace mg::roll
