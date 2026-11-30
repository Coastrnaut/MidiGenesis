# Contract: viewport coordinates (MG-408)

```cpp
namespace mg::roll {
inline constexpr Tick kMaxTick = Tick(1) << 40;
inline constexpr int kMaxViewportExtent = 16384, kMaxRowHeight = 256;
inline constexpr std::int64_t kMaxZoomNum = 65536, kMaxZoomDen = std::int64_t(1) << 24;

struct Zoom { std::int64_t num, den; Status validate() const; };
struct Viewport {
  // MG-407: absX, xOfTick, yOfPitch, pitchAtY, firstTickAtX, noteRect, ticksCovering, visibleTicks, visiblePitches
  Status validate() const;
  void clampScroll();
  TickRange pixelSpan(std::int64_t x) const;      // [firstTickAtX(x), firstTickAtX(x + 1))
  Tick tickAtX(std::int64_t x) const;             // firstTickAtX(x + 1) - 1: largest t with xOfTick(t) <= x
  Viewport zoomedAt(Zoom z, std::int64_t anchorX) const;
};

enum class GridKind : std::uint8_t { Bar, Beat };
struct GridLine { GridKind kind; int bar; Tick tick; std::int64_t x; };
struct GridLines { std::vector<GridLine> lines; bool barsThinned, beatsOmitted, outOfRange; };
GridLines gridLines(const Viewport&, const TimeMap&, int minBarPx = 2, int minBeatPx = 6);
}
```

Invariants (tested):

1. `absX(t) = floor(clamp(t, -2^40, 2^40) * num / den)`.
2. For all t: `t ∈ pixelSpan(xOfTick(t))`.
3. For all x with non-empty span: `xOfTick(pixelSpan(x).begin) == x`.
4. If `num >= den`: `tickAtX(xOfTick(t)) == t`.
5. `zoomedAt(z, a)`: anchor tick `t = firstTickAtX(a)`; new `scrollX = absX'(t) - a`; `t ∈ pixelSpan'(a)`.
6. Overview (num <= den) -> detail (num >= den) -> overview at the same anchor restores `scrollX`.
7. Vertical: for all y, `yOfPitch(pitchAtY(y)) <= y < yOfPitch(pitchAtY(y)) + rowHeight` (within -1..128).
8. Grid bar line: `tick == barToTick(bar)`, `x == xOfTick(tick)`, `tickToBar(tick).bar == bar`, `0 <= x < width`.
