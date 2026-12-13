// Layered piano roll zoom and pan (MG-418). Qt-free.
#include "midigenesis/pianoroll/navigation.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <utility>

namespace mg::roll {

namespace {
// Compare a/b < c/d for positive denominators without overflow concerns at ladder sizes.
bool lessRatio(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d) { return a * d < c * b; }
std::int64_t clampI(std::int64_t v, std::int64_t lo, std::int64_t hi) { return std::max(lo, std::min(v, hi)); }
}  // namespace

const std::vector<Zoom>& horizontalZoomLadder() {
    static const std::vector<Zoom> ladder = [] {
        // For e = -20 .. 4: 2^e px per tick, then 1.5 x 2^e (except after 16 px per tick). Exact rationals.
        std::vector<Zoom> z;
        for (int e = -20; e <= 4; ++e) {
            const Zoom pow2 = e >= 0 ? Zoom{std::int64_t(1) << e, 1} : Zoom{1, std::int64_t(1) << -e};
            z.push_back(pow2);
            if (e == 4) break;
            const Zoom half = e >= 1 ? Zoom{3 * (std::int64_t(1) << (e - 1)), 1} : Zoom{3, std::int64_t(1) << (1 - e)};
            z.push_back(half);
        }
        return z;
    }();
    return ladder;
}

const std::vector<int>& rowHeightLadder() {
    static const std::vector<int> ladder = {2, 3, 4, 5, 6, 8, 10, 12, 14, 16, 20, 24, 28, 32, 40, 48, 56, 64};
    return ladder;
}

std::size_t nearestZoomIndex(Zoom z) {
    const auto& l = horizontalZoomLadder();
    // Ladder is ascending; find the first entry >= z, compare with the previous one (log distance via cross ratios).
    std::size_t i = 0;
    while (i < l.size() && lessRatio(l[i].num, l[i].den, z.num, z.den)) ++i;
    if (i == 0) return 0;
    if (i == l.size()) return l.size() - 1;
    // Closer in ratio terms: z / lower vs upper / z  ->  z^2 vs lower * upper.
    const double zv = double(z.num) / double(z.den);
    const double lo = double(l[i - 1].num) / double(l[i - 1].den), hi = double(l[i].num) / double(l[i].den);
    return (zv * zv <= lo * hi) ? i - 1 : i;
}

std::size_t nearestRowIndex(int rowHeight) {
    const auto& l = rowHeightLadder();
    std::size_t best = 0;
    for (std::size_t i = 1; i < l.size(); ++i)
        if (std::abs(l[i] - rowHeight) < std::abs(l[best] - rowHeight)) best = i;
    return best;
}

Viewport zoomHorizontal(const Viewport& vp, int steps, std::int64_t anchorX) {
    const auto& l = horizontalZoomLadder();
    const std::int64_t i = clampI(std::int64_t(nearestZoomIndex(vp.zoom)) + steps, 0, std::int64_t(l.size()) - 1);
    Viewport v = vp.zoomedAt(l[std::size_t(i)], anchorX);
    v.clampScroll();
    return v;
}

Viewport zoomVertical(const Viewport& vp, int steps, std::int64_t anchorY) {
    const auto& l = rowHeightLadder();
    const std::int64_t i = clampI(std::int64_t(nearestRowIndex(vp.rowHeight)) + steps, 0, std::int64_t(l.size()) - 1);
    const int rh = l[std::size_t(i)];
    Viewport v = vp;
    // Keep the row (and the relative position inside it) under anchorY.
    const std::int64_t abs = anchorY + vp.scrollY;            // absolute pixel under the anchor
    const std::int64_t row = floorDiv(abs, vp.rowHeight);      // row index from pitch 127
    const std::int64_t within = abs - row * vp.rowHeight;      // 0 .. rowHeight-1
    v.rowHeight = rh;
    v.scrollY = row * rh + (within * rh) / vp.rowHeight - anchorY;
    v.clampScroll();
    return v;
}

Viewport panBy(const Viewport& vp, std::int64_t dx, std::int64_t dy) {
    Viewport v = vp;
    v.scrollX = clampI(vp.scrollX + dx, vp.minScrollX(), vp.maxScrollX());
    v.scrollY = clampI(vp.scrollY + dy, vp.minScrollY(), vp.maxScrollY());
    return v;
}

WheelAction wheelAction(bool ctrl, bool shift, bool alt) {
    if (ctrl) return WheelAction::ZoomHorizontal;
    if (alt) return WheelAction::ZoomVertical;
    if (shift) return WheelAction::ScrollHorizontal;
    return WheelAction::ScrollVertical;
}

Viewport WheelNavigator::apply(const Viewport& vp, int angleDx, int angleDy, bool ctrl, bool shift, bool alt,
                               std::int64_t anchorX, std::int64_t anchorY, bool continuesScroll) {
    Viewport v = vp;
    WheelAction a = wheelAction(ctrl, shift, alt);
    const bool zoom = a == WheelAction::ZoomHorizontal || a == WheelAction::ZoomVertical;
    if (zoom && continuesScroll && lastScroll_) {  // MG-1562: what is left of a scroll never becomes a zoom
        a = *lastScroll_;
        if (alt && angleDy == 0) std::swap(angleDx, angleDy);  // Alt turns the axis on Windows; turn it back
    }
    lastScroll_.reset();
    if (a == WheelAction::ScrollVertical || a == WheelAction::ScrollHorizontal) lastScroll_ = a;
    // Qt reports Alt+wheel on Windows as a horizontal delta; treat the larger axis as the wheel for zoom actions.
    const int primary = (angleDy != 0) ? angleDy : angleDx;
    switch (a) {
        case WheelAction::ZoomHorizontal: {
            accZoomH_ += primary;
            const int steps = accZoomH_ / kWheelNotch;
            accZoomH_ -= steps * kWheelNotch;
            if (!steps) return v;
            const bool same = zoomAnchor_ && zoomAnchor_->x == anchorX && zoomAnchor_->scrollX == vp.scrollX && zoomAnchor_->zoom == vp.zoom;
            const Tick keep = same ? zoomAnchor_->tick : vp.firstTickAtX(anchorX);
            v = zoomHorizontal(v, steps, anchorX);
            v.scrollX = v.absX(keep) - anchorX;
            v.clampScroll();
            zoomAnchor_ = ZoomAnchor{keep, anchorX, v.scrollX, v.zoom};
            return v;
        }
        case WheelAction::ZoomVertical: {
            accZoomV_ += primary;
            const int steps = accZoomV_ / kWheelNotch;
            accZoomV_ -= steps * kWheelNotch;
            if (steps) v = zoomVertical(v, steps, anchorY);
            return v;
        }
        case WheelAction::ScrollHorizontal: {
            accScrollX_ += -std::int64_t(primary) * kScrollPixelsPerNotch;
            const std::int64_t px = accScrollX_ / kWheelNotch;
            accScrollX_ -= px * kWheelNotch;
            return panBy(v, px, 0);
        }
        case WheelAction::ScrollVertical: {
            std::int64_t dx = 0;
            if (angleDx != 0) {  // tilt wheel / touchpad horizontal motion
                accScrollX_ += -std::int64_t(angleDx) * kScrollPixelsPerNotch;
                dx = accScrollX_ / kWheelNotch;
                accScrollX_ -= dx * kWheelNotch;
            }
            accScrollY_ += -std::int64_t(angleDy) * kScrollRowsPerNotch * vp.rowHeight;
            const std::int64_t py = accScrollY_ / kWheelNotch;
            accScrollY_ -= py * kWheelNotch;
            return panBy(v, dx, py);
        }
    }
    return v;
}

Viewport fitTicks(const Viewport& vp, TickRange r, int marginPx) {
    if (r.end <= r.begin) return vp;
    const std::int64_t avail = std::max<std::int64_t>(1, std::int64_t(vp.width) - 2 * std::int64_t(marginPx));
    const auto& l = horizontalZoomLadder();
    std::size_t best = 0;
    for (std::size_t i = 0; i < l.size(); ++i) {
        Viewport t = vp;
        t.zoom = l[i];
        if (t.absX(r.end) - t.absX(r.begin) <= avail) best = i;
    }
    Viewport v = vp;
    v.zoom = l[best];
    v.scrollX = v.absX(r.begin) - marginPx;
    v.clampScroll();
    return v;
}

Viewport fitPitches(const Viewport& vp, int low, int high) {
    low = std::clamp(low, 0, kMaxPitch);
    high = std::clamp(high, 0, kMaxPitch);
    if (high < low) return vp;
    std::int64_t topRow = kMaxPitch - high;
    int rows = high - low + 1;
    if (!vp.rows.empty()) {
        const auto first = std::find_if(vp.rows.begin(), vp.rows.end(), [&](int p) { return p <= high; });
        rows = int(std::count_if(first, vp.rows.end(), [&](int p) { return p >= low; }));
        topRow = first - vp.rows.begin();
        if (rows == 0) return vp;
    }
    const auto& l = rowHeightLadder();
    int rh = l.front();
    for (int h : l)
        if (std::int64_t(h) * rows <= vp.height) rh = h;
    Viewport v = vp;
    v.rowHeight = rh;
    const std::int64_t top = topRow * rh;
    v.scrollY = top - (std::int64_t(vp.height) - std::int64_t(rows) * rh) / 2;
    v.clampScroll();
    return v;
}

NoteBounds noteBounds(const Scene& scene, const std::vector<StableId>& ids) {
    NoteBounds b;
    for (StableId nid : ids) {
        const NoteItem* n = scene.findNote(nid);
        if (!n) continue;
        if (b.empty) {
            b = {false, {n->start, n->end()}, n->pitch, n->pitch};
            continue;
        }
        b.ticks.begin = std::min(b.ticks.begin, n->start);
        b.ticks.end = std::max(b.ticks.end, n->end());
        b.low = std::min(b.low, n->pitch);
        b.high = std::max(b.high, n->pitch);
    }
    return b;
}

NoteBounds songBounds(const Scene& scene) {
    std::vector<StableId> ids;
    for (const auto& t : scene.tracks())
        for (const auto& n : t.items) ids.push_back(n.noteId);
    return noteBounds(scene, ids);
}

Viewport fitBounds(const Viewport& vp, const NoteBounds& b, int marginPx) {
    if (b.empty) return vp;
    return fitPitches(fitTicks(vp, b.ticks, marginPx), b.low, b.high);
}

void ZoomHistory::record(const Viewport& before, const Viewport& after) {
    if (before == after) return;
    if (past_.size() == kCapacity) past_.erase(past_.begin());
    past_.push_back(before);
}

std::optional<Viewport> ZoomHistory::back(const Viewport& now) {
    while (!past_.empty()) {
        Viewport v = std::move(past_.back());
        past_.pop_back();
        v.width = now.width;
        v.height = now.height;
        if (v.rows != now.rows) {  // MG-1503: other rows are shown now, so the old height and place mean nothing
            v.rows = now.rows;
            v.rowHeight = now.rowHeight;
            v.scrollY = now.scrollY;
        }
        v.clampScroll();
        if (!(v == now)) return v;
    }
    return std::nullopt;
}

std::int64_t logicalPixel(double logicalPos) { return std::int64_t(std::floor(logicalPos)); }

std::string zoomDescription(const Viewport& vp) {
    std::string h = vp.zoom.den == 1 ? std::to_string(vp.zoom.num) + " px per tick"
                                     : std::to_string(vp.zoom.num) + " px per " + std::to_string(vp.zoom.den) + " ticks";
    return "Zoom: " + h + ", rows " + std::to_string(vp.rowHeight) + " px";
}

}  // namespace mg::roll
