# Contract: MG-418 zoom and pan (mg_core, Qt-free)

```cpp
namespace mg::roll {
const std::vector<Zoom>& horizontalZoomLadder();   // ascending exact px/tick, 1/2^20 .. 16
const std::vector<int>& rowHeightLadder();          // 2 .. 64
std::size_t nearestZoomIndex(Zoom z);
std::size_t nearestRowIndex(int rowHeight);
Viewport zoomHorizontal(const Viewport& vp, int steps, std::int64_t anchorX);  // + in, - out; clamped to the ladder
Viewport zoomVertical(const Viewport& vp, int steps, std::int64_t anchorY);    // keeps the anchor's pitch row
Viewport panBy(const Viewport& vp, std::int64_t dx, std::int64_t dy);         // clamped
enum class WheelAction : std::uint8_t { ScrollVertical, ScrollHorizontal, ZoomHorizontal, ZoomVertical };
WheelAction wheelAction(bool ctrl, bool shift, bool alt);  // Ctrl > Alt > Shift > plain
class WheelNavigator { public: Viewport apply(const Viewport&, int angleDx, int angleDy, bool ctrl, bool shift,
                                              bool alt, std::int64_t anchorX, std::int64_t anchorY); void reset(); };
Viewport fitTicks(const Viewport& vp, TickRange r, int marginPx = 16);
Viewport fitPitches(const Viewport& vp, int low, int high);
struct NoteBounds { bool empty; TickRange ticks; int low, high; };
NoteBounds noteBounds(const Scene& scene, const std::vector<StableId>& ids);
NoteBounds songBounds(const Scene& scene);
Viewport fitBounds(const Viewport& vp, const NoteBounds& b, int marginPx = 16);
std::int64_t logicalPixel(double logicalPos);       // floor (Qt delivers logical floating positions)
std::string zoomDescription(const Viewport& vp);    // "Zoom: 1 px per 8 ticks, rows 8 px"
}
```

Widget (LayeredRollWidget): `wheelEvent`; keys Ctrl+= / Ctrl+- (time zoom), Ctrl+Shift+= / Ctrl+Shift+- (rows),
Page Up/Down (octave), Ctrl+Page Up/Down (view width), Z (fit selection, else song), X (fit song); slots
`fitSelection()`, `fitSong()`; mouse positions floored; zoom text in the accessible description.
