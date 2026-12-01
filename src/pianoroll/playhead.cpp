// Layered piano roll playhead, follow, loop band and conversions (MG-428). Qt-free; never touches the song.
#include "midigenesis/pianoroll/playhead.h"

#include <algorithm>
#include <cmath>

namespace mg::roll {

Tick tickAtSeconds(const TimeMap& map, double seconds) {
    if (!(seconds > 0.0) || !std::isfinite(seconds)) return 0;
    // Floor to the microsecond (the epsilon absorbs binary representation of exact inputs, as MG-513), then to the
    // largest tick whose exact time is not later. Beyond the tick domain: kMaxTick.
    const double us = std::floor(seconds * 1e6 + 1e-6);
    if (us >= 9.0e15) return kMaxTick;
    const Tick t = map.microsToTick(static_cast<std::int64_t>(us));
    return std::clamp<Tick>(t, 0, kMaxTick);
}

double secondsAtTick(const TimeMap& map, Tick tick) {
    // Exact micros rounded UP to the next whole microsecond, so tickAtSeconds(secondsAtTick(t)) == t (seek round trip):
    // the tick's exact time is at most 1 us earlier than the returned time and the next tick is later.
    const Tick t = std::clamp<Tick>(tick, 0, kMaxTick);
    const Rational us = map.tickToMicros(t);
    const std::int64_t whole = us.num / us.den + (us.num % us.den != 0 ? 1 : 0);
    return static_cast<double>(whole) / 1e6;
}

void FollowController::setEnabled(bool on) {
    if (on && !enabled_) jumpArmed_ = true;
    enabled_ = on;
    suspended_ = false;
}

void FollowController::onManualHorizontalNavigation(bool playing) {
    if (playing && enabled_) {
        suspended_ = true;
        jumpArmed_ = false;
    }
}

void FollowController::onPlaybackStarted() {
    suspended_ = false;
    jumpArmed_ = enabled_;
}

void FollowController::onSeek() {
    suspended_ = false;
    jumpArmed_ = enabled_;
}

void FollowController::pressF() {
    if (suspended_) {
        suspended_ = false;
        jumpArmed_ = enabled_;
    } else if (enabled_) {
        enabled_ = false;
        jumpArmed_ = false;
    } else {
        enabled_ = true;
        jumpArmed_ = true;
    }
}

bool FollowController::onUpdate(Viewport& vp, const PlayheadView& p, bool gestureActive) {
    // A playback start resumes follow through onPlaybackStarted() (the transport bridge calls it on the transition);
    // updates alone never resume a suspension.
    if (!enabled_ || suspended_ || gestureActive || !p.visible || p.stale) return false;
    if (!p.playing && !jumpArmed_) return false;
    const std::int64_t x = vp.xOfTick(p.tick);
    const std::int64_t edge = std::int64_t(vp.width) * (100 - kFollowEdgePercent) / 100;
    jumpArmed_ = false;
    if (x >= 0 && x < edge) return false;
    const std::int64_t before = vp.scrollX;
    vp.scrollX = vp.absX(p.tick) - std::int64_t(vp.width) * kFollowEdgePercent / 100;
    vp.clampScroll();
    return vp.scrollX != before;
}

std::string FollowController::text() const {
    if (!enabled_) return "Follow off";
    if (suspended_) return "Follow paused (you scrolled). Press F to follow again.";
    return "Follow on";
}

void appendPlayheadOverlay(DrawList& list, const PlayheadView& p, const Viewport& vp, const RenderTheme& theme) {
    if (!p.visible || p.stale) return;
    const std::int64_t w = list.width, h = list.height;
    if (!p.loop.empty()) {
        const std::int64_t x0 = vp.xOfTick(p.loop.begin), x1 = vp.xOfTick(p.loop.end);
        if (x1 > 0 && x0 < w) {
            const std::int64_t a = std::max<std::int64_t>(x0, -kClipGuardPx), b = std::min<std::int64_t>(x1, w + kClipGuardPx);
            Rgba band = theme.selection;
            band.a = 40;
            list.styles.push_back({band, band, FillPattern::Solid, Outline::None});
            DrawBatch r;
            r.layer = DrawLayer::Grid;
            r.kind = CmdKind::Rects;
            r.style = std::uint32_t(list.styles.size() - 1);
            r.rects.push_back({std::int32_t(a), 0, std::int32_t(b - a), std::int32_t(h), 0});
            list.styles.push_back({theme.selection, theme.selection, FillPattern::Solid, Outline::Dashed});
            DrawBatch e;
            e.layer = DrawLayer::Grid;
            e.kind = CmdKind::Lines;
            e.style = std::uint32_t(list.styles.size() - 1);
            for (std::int64_t x : {x0, x1})
                if (x >= 0 && x < w) e.lines.push_back({std::int32_t(x), 0, std::int32_t(x), std::int32_t(h)});
            // After the existing grid batches, before the note layers.
            auto it = std::find_if(list.batches.begin(), list.batches.end(), [](const DrawBatch& x) {
                return x.layer != DrawLayer::Background && x.layer != DrawLayer::Grid;
            });
            it = list.batches.insert(it, std::move(r));
            if (!e.lines.empty()) list.batches.insert(it + 1, std::move(e));
        }
    }
    const std::int64_t x = vp.xOfTick(p.tick);
    if (x >= 0 && x < w) {
        list.styles.push_back({theme.text, theme.text, FillPattern::Solid, Outline::Thick});
        DrawBatch l;
        l.layer = DrawLayer::Overlay;
        l.kind = CmdKind::Lines;
        l.style = std::uint32_t(list.styles.size() - 1);
        l.lines.push_back({std::int32_t(x), 0, std::int32_t(x), std::int32_t(h)});
        auto it = std::find_if(list.batches.begin(), list.batches.end(), [](const DrawBatch& b) { return b.layer == DrawLayer::Label; });
        list.batches.insert(it, std::move(l));
    }
}

std::string playheadText(const PlayheadView& p, const TimeMap& map) {
    if (p.stale) return "Playhead hidden: playback is out of date with the song";
    if (!p.visible) return "No playhead";
    std::string s = "Playhead " + formatPosition(map.positionAt(p.tick)) + (p.playing ? ", playing" : ", stopped");
    if (!p.loop.empty())
        s += ", loop " + formatPosition(map.positionAt(p.loop.begin)) + "-" + formatPosition(map.positionAt(p.loop.end));
    return s;
}

}  // namespace mg::roll
