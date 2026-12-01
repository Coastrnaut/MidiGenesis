# Contract: navigation.h and additions (MG-436)

```cpp
namespace mg::tl {
inline constexpr int kNavMargin = 8;
Tick navEnd(const Timeline& tl);                                // endTick, or one bar when empty
roll::Zoom fitZoom(Tick span, int usableWidth, bool* fits = nullptr);
struct FitResult { roll::Viewport vp; bool fits = true; };
FitResult fitRange(const roll::Viewport& vp, Tick begin, Tick end);    // vp.width = canvas width
FitResult fitSong(const roll::Viewport& vp, const Timeline& tl);
FitResult fitSection(const roll::Viewport& vp, const Timeline& tl, std::size_t section);
struct ZoomResult { roll::Viewport vp; bool atLimit = false; };
ZoomResult zoomStep(const roll::Viewport& vp, int steps, std::int64_t anchorX);
std::pair<std::int64_t, std::int64_t> scrollExtent(const roll::Viewport& vp, const Timeline& tl);
roll::Viewport clampToSong(const roll::Viewport& vp, const Timeline& tl);
roll::Viewport scrollBy(const roll::Viewport& vp, const Timeline& tl, std::int64_t dx);
struct Overview { int width = 0, height = 0; roll::Viewport strip; roll::PixelRect window; };
Overview overview(const Timeline& tl, const roll::Viewport& main, int width, int height);
roll::Viewport overviewJump(const Overview& ov, const roll::Viewport& main, const Timeline& tl, std::int64_t x);
class SharedPlayhead { public: using Listener = std::function<void(const SharedPlayhead&)>;
    std::size_t subscribe(Listener); void unsubscribe(std::size_t);
    Tick tick() const; bool follow() const; std::uint64_t serial() const;
    bool setTick(Tick t); bool setFollow(bool f); };
std::optional<std::int64_t> playheadX(const roll::Viewport& vp, Tick t);  // nullopt when outside [0, width)
roll::Viewport followPlayhead(const roll::Viewport& vp, const Timeline& tl, Tick t);
// render.h: TimelineFrame gains `std::optional<Tick> playhead;` and layout.minimapHeight > 0 draws the strip.
}
// view: setPlayhead(SharedPlayhead*), fitSong(), followSuspended(), QScrollBar child "timelineScrollBar".
```
