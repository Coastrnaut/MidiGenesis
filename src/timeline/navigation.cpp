// Arrangement timeline navigation (MG-436). See include/midigenesis/timeline/navigation.h.
#include "midigenesis/timeline/navigation.h"

#include <algorithm>
#include <limits>
#include <numeric>

namespace mg::tl {

namespace {

roll::Zoom reduce(roll::Zoom z) {
    const std::int64_t g = std::gcd(z.num, z.den);
    if (g > 1) {
        z.num /= g;
        z.den /= g;
    }
    return z;
}

}  // namespace

Tick navEnd(const Timeline& tl) { return tl.endTick() > 0 ? tl.endTick() : tl.timeMap().ticksPerBar(0); }

roll::Zoom fitZoom(Tick span, int usableWidth, bool* fits) {
    const std::int64_t t = std::max<Tick>(1, std::min<Tick>(span, roll::kMaxTick));
    const std::int64_t w = std::clamp<std::int64_t>(usableWidth, 1, roll::kMaxViewportExtent);
    roll::Zoom z;
    bool ok = true;
    if (t <= roll::kMaxZoomDen) {
        z = reduce({w, t});  // w / t exactly; num <= w <= 16,384
    } else {
        z.den = roll::kMaxZoomDen;
        z.num = (w * roll::kMaxZoomDen) / t;  // <= 2^38: no overflow
        if (z.num < 1) {
            z.num = 1;
            ok = false;
        }
        z = reduce(z);
    }
    if (ok) {  // confirm: the span's pixel width does not exceed the usable width
        roll::Viewport v;
        v.zoom = z;
        ok = v.absX(t) <= w;
    }
    if (fits) *fits = ok;
    return z;
}

FitResult fitRange(const roll::Viewport& vp, Tick begin, Tick end) {
    FitResult r;
    r.vp = vp;
    const int usable = std::max(1, vp.width - 2 * kNavMargin);
    r.vp.zoom = fitZoom(end - begin, usable, &r.fits);
    r.vp.scrollX = r.vp.absX(begin) - kNavMargin;
    return r;
}

FitResult fitSong(const roll::Viewport& vp, const Timeline& tl) { return fitRange(vp, 0, navEnd(tl)); }

FitResult fitSection(const roll::Viewport& vp, const Timeline& tl, std::size_t section) {
    if (section >= tl.sections().size()) return fitSong(vp, tl);
    return fitRange(vp, tl.sections()[section].begin, tl.sections()[section].end);
}

ZoomResult zoomStep(const roll::Viewport& vp, int steps, std::int64_t anchorX) {
    ZoomResult r;
    r.vp = vp;
    for (int i = 0; i < std::abs(steps); ++i) {
        roll::Zoom z = r.vp.zoom;
        if (steps > 0) {
            if (z.den % 2 == 0 && z.den > 1) z.den /= 2;
            else if (z.num * 2 <= roll::kMaxZoomNum) z.num *= 2;
            else { r.atLimit = true; break; }
        } else {
            if (z.num % 2 == 0 && z.num > 1) z.num /= 2;
            else if (z.den * 2 <= roll::kMaxZoomDen) z.den *= 2;
            else { r.atLimit = true; break; }
        }
        r.vp = r.vp.zoomedAt(z, anchorX);  // MG-408: the anchor tick stays in the anchor pixel
    }
    return r;
}

std::pair<std::int64_t, std::int64_t> scrollExtent(const roll::Viewport& vp, const Timeline& tl) {
    const std::int64_t lo = -kNavMargin;
    const std::int64_t hi = std::max(lo, vp.absX(navEnd(tl)) - vp.width + kNavMargin);
    return {lo, hi};
}

roll::Viewport clampToSong(const roll::Viewport& vp, const Timeline& tl) {
    roll::Viewport v = vp;
    const auto [lo, hi] = scrollExtent(vp, tl);
    v.scrollX = std::clamp(v.scrollX, lo, hi);
    return v;
}

roll::Viewport scrollBy(const roll::Viewport& vp, const Timeline& tl, std::int64_t dx) {
    roll::Viewport v = vp;
    constexpr std::int64_t kBig = std::int64_t(1) << 60;
    v.scrollX = std::clamp(v.scrollX, -kBig, kBig) + std::clamp(dx, -kBig, kBig);
    return clampToSong(v, tl);
}

Overview overview(const Timeline& tl, const roll::Viewport& main, int width, int height) {
    Overview ov;
    ov.width = std::max(1, width);
    ov.height = std::max(1, height);
    ov.strip.width = ov.width;
    ov.strip.height = ov.height;
    ov.strip.zoom = fitZoom(navEnd(tl), std::max(1, ov.width - 2 * kStripMargin));
    ov.strip.scrollX = -kStripMargin;
    const Tick vb = std::max<Tick>(0, main.firstTickAtX(0));
    const Tick ve = std::min<Tick>(navEnd(tl), main.firstTickAtX(main.width));
    ov.window.x = ov.strip.xOfTick(vb);
    ov.window.w = std::max<std::int64_t>(2, ov.strip.xOfTick(ve) - ov.window.x);
    ov.window.y = 0;
    ov.window.h = ov.height;
    return ov;
}

roll::Viewport overviewJump(const Overview& ov, const roll::Viewport& main, const Timeline& tl, std::int64_t x) {
    const Tick t = std::clamp<Tick>(ov.strip.firstTickAtX(x), 0, navEnd(tl));
    roll::Viewport v = main;
    v.scrollX = v.absX(t) - main.width / 2;
    return clampToSong(v, tl);
}

std::size_t SharedPlayhead::subscribe(Listener l) {
    const std::size_t t = nextToken_++;
    listeners_[t] = std::move(l);
    return t;
}

void SharedPlayhead::unsubscribe(std::size_t token) { listeners_.erase(token); }

void SharedPlayhead::changed() {
    ++serial_;
    const auto ls = listeners_;  // a listener may unsubscribe while notified
    for (const auto& [t, l] : ls)
        if (l) l(*this);
}

bool SharedPlayhead::setTick(Tick t) {
    t = std::clamp<Tick>(t, 0, roll::kMaxTick);
    if (t == tick_) return false;
    tick_ = t;
    changed();
    return true;
}

bool SharedPlayhead::setFollow(bool f) {
    if (f == follow_) return false;
    follow_ = f;
    changed();
    return true;
}

std::optional<std::int64_t> playheadX(const roll::Viewport& vp, Tick t) {
    const std::int64_t x = vp.xOfTick(t);
    if (x < 0 || x >= vp.width) return std::nullopt;
    return x;
}

roll::Viewport followPlayhead(const roll::Viewport& vp, const Timeline& tl, Tick t) {
    if (playheadX(vp, t)) return vp;
    roll::Viewport v = vp;
    v.scrollX = v.absX(t) - vp.width / 10;
    return clampToSong(v, tl);
}

}  // namespace mg::tl
