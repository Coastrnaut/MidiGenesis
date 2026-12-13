#pragma once
// Layered piano roll: zoom and pan (MG-418). Qt-free, part of mg_core.
// All positions are logical (device-independent) pixels, as Qt delivers them at any display scale; the GUI floors
// fractional event positions to the containing logical pixel. Zoom uses fixed ladders so every level is an exact
// rational (horizontal) or integer (vertical) value:
// - horizontal: Zoom{1, 2^k} and Zoom{3, 2^(k+1)} interleaved (factor 1.5 / 1.33 alternately), from 1 px per 2^20
//   ticks up to 16 px per tick;
// - vertical: row heights 2, 3, 4, 5, 6, 8, 10, 12, 14, 16, 20, 24, 28, 32, 40, 48, 56, 64.
// Anchored zoom keeps the tick (and pitch row) under the anchor pixel under it (MG-408 zoomedAt); a pan by +n then -n
// pixels restores the viewport exactly; wheel deltas accumulate so high-resolution wheels behave like notched ones.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

const std::vector<Zoom>& horizontalZoomLadder();
const std::vector<int>& rowHeightLadder();
std::size_t nearestZoomIndex(Zoom z);     // ladder index whose pixels-per-tick is closest (ties -> smaller)
std::size_t nearestRowIndex(int rowHeight);

Viewport zoomHorizontal(const Viewport& vp, int steps, std::int64_t anchorX);  // steps > 0 zooms in; clamped
Viewport zoomVertical(const Viewport& vp, int steps, std::int64_t anchorY);    // keeps the pitch row under anchorY
Viewport panBy(const Viewport& vp, std::int64_t dx, std::int64_t dy);         // clamped to the scroll range

enum class WheelAction : std::uint8_t { ScrollVertical, ScrollHorizontal, ZoomHorizontal, ZoomVertical };
// Plain wheel: vertical scroll; Shift: horizontal scroll; Ctrl: horizontal zoom; Alt: vertical zoom (Ctrl wins over
// Alt, Alt over Shift). A horizontal wheel (dx) always scrolls horizontally.
WheelAction wheelAction(bool ctrl, bool shift, bool alt);

inline constexpr int kWheelNotch = 120;
inline constexpr int kScrollRowsPerNotch = 3;
inline constexpr int kScrollPixelsPerNotch = 48;  // horizontal

// Accumulates wheel deltas (angleDelta units, 120 per notch) and applies them to a viewport.
class WheelNavigator {
public:
    // Returns the new viewport. Zoom moves one ladder step per full notch (remainders accumulate per direction);
    // scrolls move proportionally (remainders accumulate so 8 x 15 units == 1 x 120 units exactly).
    // MG-1562: `continuesScroll` says that this movement belongs to the one before (same touchpad gesture, or no rest in
    // between). If that one scrolled, Ctrl or Alt pressed meanwhile does not zoom; the scroll goes on in its direction.
    Viewport apply(const Viewport& vp, int angleDx, int angleDy, bool ctrl, bool shift, bool alt, std::int64_t anchorX,
                   std::int64_t anchorY, bool continuesScroll = false);
    void reset() {
        lastScroll_.reset();
        zoomAnchor_.reset();
        accZoomH_ = accZoomV_ = 0;
        accScrollX_ = accScrollY_ = 0;
    }

private:
    int accZoomH_ = 0, accZoomV_ = 0;
    std::int64_t accScrollX_ = 0, accScrollY_ = 0;
    std::optional<WheelAction> lastScroll_;  // the last movement when it scrolled; empty after a zoom
    // MG-1566: while zoom steps follow each other at one pointer position, they all keep the tick that was there first.
    // Asking again for "the tick at this pixel" at every level would move it by a pixel or more each time.
    struct ZoomAnchor {
        Tick tick = 0;
        std::int64_t x = 0, scrollX = 0;  // scrollX and zoom as the last step left them
        Zoom zoom{};
    };
    std::optional<ZoomAnchor> zoomAnchor_;
};

// MG-1566: the views before the last zoom steps, to go back one by one. View state, never saved.
class ZoomHistory {
public:
    static constexpr std::size_t kCapacity = 50;
    void record(const Viewport& before, const Viewport& after);  // nothing when they are equal
    // The view before the last recorded step, in the present window size and rows; empty when there is none left.
    std::optional<Viewport> back(const Viewport& now);
    std::size_t size() const { return past_.size(); }
    void clear() { past_.clear(); }

private:
    std::vector<Viewport> past_;  // newest last
};

// Fit: the largest ladder zoom that shows [begin, end) inside the width minus `marginPx` on each side, scrolled so
// the range starts at marginPx; the vertical fit chooses the largest ladder row height showing pitches low..high and
// centres them (MG-1503: with chosen rows, those of them that lie between low and high). Empty ranges leave the viewport unchanged.
Viewport fitTicks(const Viewport& vp, TickRange r, int marginPx = 16);
Viewport fitPitches(const Viewport& vp, int low, int high);
// Bounds of notes: of the given IDs (selection) or of all notes of visible tracks (song). Empty when none.
struct NoteBounds {
    bool empty = true;
    TickRange ticks{};
    int low = 0, high = 0;
};
NoteBounds noteBounds(const Scene& scene, const std::vector<StableId>& ids);
NoteBounds songBounds(const Scene& scene);
Viewport fitBounds(const Viewport& vp, const NoteBounds& b, int marginPx = 16);  // both axes

// Logical pixel containing a fractional logical position (floor), as delivered by Qt at any display scale.
std::int64_t logicalPixel(double logicalPos);
// "Zoom: 1 px per 8 ticks, rows 8 px" / "Zoom: 3 px per 2 ticks, rows 12 px".
std::string zoomDescription(const Viewport& vp);

}  // namespace mg::roll
