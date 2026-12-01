#pragma once
// Arrangement timeline navigation: fit, anchored zoom, clamped scroll, overview strip and the shared playhead
// (MG-436). Qt-free. Contract: specs/436-mg-436-timeline-navigation/contracts/navigation-contract.md.
// All mapping uses the MG-408 integer viewport (rational zoom num/den within its proven bounds), so the same tick maps
// exactly in every view; navigation never touches the song.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <utility>

#include "midigenesis/pianoroll/viewport.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::tl {

inline constexpr int kNavMargin = 8;    // pixels left/right when fitting and scrolling
inline constexpr int kStripMargin = 2;  // overview strip inner margin

Tick navEnd(const Timeline& tl);  // endTick, or one bar of the first meter for an empty song

// Largest zoom with span ticks fitting usableWidth pixels (reduced fraction; den <= 2^24, num <= 65,536).
// *fits = false when even the smallest zoom cannot fit the span.
roll::Zoom fitZoom(Tick span, int usableWidth, bool* fits = nullptr);

struct FitResult {
    roll::Viewport vp;
    bool fits = true;
};
FitResult fitRange(const roll::Viewport& vp, Tick begin, Tick end);  // vp.width = canvas width
FitResult fitSong(const roll::Viewport& vp, const Timeline& tl);
FitResult fitSection(const roll::Viewport& vp, const Timeline& tl, std::size_t section);

struct ZoomResult {
    roll::Viewport vp;
    bool atLimit = false;
};
// steps > 0 zoom in, < 0 zoom out, each a factor of 2, anchored at anchorX (the anchor tick stays in that pixel).
ZoomResult zoomStep(const roll::Viewport& vp, int steps, std::int64_t anchorX);

std::pair<std::int64_t, std::int64_t> scrollExtent(const roll::Viewport& vp, const Timeline& tl);
roll::Viewport clampToSong(const roll::Viewport& vp, const Timeline& tl);
roll::Viewport scrollBy(const roll::Viewport& vp, const Timeline& tl, std::int64_t dx);

struct Overview {
    int width = 0;
    int height = 0;
    roll::Viewport strip;   // maps the whole song into [kStripMargin, width - kStripMargin)
    roll::PixelRect window; // the main view's visible tick range in strip pixels (w >= 2), y = 0, h = height
};
Overview overview(const Timeline& tl, const roll::Viewport& main, int width, int height);
// Main viewport centred on the tick at strip column x, clamped to the song.
roll::Viewport overviewJump(const Overview& ov, const roll::Viewport& main, const Timeline& tl, std::int64_t x);

// One playhead shared by every view (Qt-free view/transport state; never persisted).
class SharedPlayhead {
public:
    using Listener = std::function<void(const SharedPlayhead&)>;
    std::size_t subscribe(Listener l);
    void unsubscribe(std::size_t token);
    Tick tick() const { return tick_; }
    bool follow() const { return follow_; }
    std::uint64_t serial() const { return serial_; }
    bool setTick(Tick t);    // clamped to >= 0; notifies once when it changes
    bool setFollow(bool f);  // notifies once when it changes

private:
    void changed();
    Tick tick_ = 0;
    bool follow_ = true;
    std::uint64_t serial_ = 0;
    std::size_t nextToken_ = 1;
    std::map<std::size_t, Listener> listeners_;
};

std::optional<std::int64_t> playheadX(const roll::Viewport& vp, Tick t);  // nullopt outside [0, width)
// Pages when t is outside the view: scrollX = absX(t) - width / 10, clamped to the song; unchanged otherwise.
roll::Viewport followPlayhead(const roll::Viewport& vp, const Timeline& tl, Tick t);

}  // namespace mg::tl
