// Layered piano roll layer order and hit testing (MG-407). Qt-free.
#include "midigenesis/pianoroll/hittest.h"

#include <algorithm>

namespace mg::roll {

LayerOrder LayerOrder::fromScene(const Scene& scene) {
    LayerOrder o;
    for (const auto& t : scene.tracks()) o.layers.push_back({t.trackId, true, true});
    o.active = o.layers.empty() ? 0 : o.layers.front().trackId;
    return o;
}

const LayerView* LayerOrder::find(StableId trackId) const {
    for (const auto& l : layers)
        if (l.trackId == trackId) return &l;
    return nullptr;
}

namespace {
// `context` marks a non-active layer; `contextEditable` decides whether such candidates may be editable (only the
// explicit multi-track policy allows it; inspection never does).
void collect(const TrackItems& t, const LayerView& lv, const Viewport& vp, std::int64_t x, std::int64_t y,
             bool context, bool contextEditable, std::vector<HitCandidate>& out) {
    const int pitch = vp.pitchAtY(y);
    if (pitch < kMinPitch || pitch > kMaxPitch) return;
    std::vector<std::uint32_t> idx;
    t.query(vp.ticksCovering(x, x + 1), {pitch, pitch}, idx);
    for (auto it = idx.rbegin(); it != idx.rend(); ++it) {  // later items are drawn on top
        const NoteItem& n = t.items[*it];
        const PixelRect r = vp.noteRect(n);
        if (!r.contains(x, y)) continue;
        HitPart part = HitPart::Body;
        if (r.w >= kStartHandleMinWidthPx) {  // MG-421: start and end handles
            if (x < r.x + kResizeHandlePx) part = HitPart::ResizeStart;
            else if (x >= r.x + r.w - kResizeHandlePx) part = HitPart::ResizeEnd;
        } else {
            const std::int64_t handle = std::min<std::int64_t>(kResizeHandlePx, r.w / 2);
            if (r.w >= 2 && x >= r.x + r.w - handle) part = HitPart::ResizeEnd;
        }
        const bool editable = lv.editable && !n.locked && (!context || contextEditable);
        out.push_back({n.noteId, n.trackId, part, editable, context});
    }
}
}  // namespace

HitResult hitTest(const Scene& scene, const LayerOrder& order, const Viewport& vp, std::int64_t x, std::int64_t y,
                  HitPolicy policy) {
    HitResult res;
    auto visit = [&](const LayerView& lv) {
        if (!lv.visible) return;
        const bool context = lv.trackId != order.active;
        if (const TrackItems* t = scene.track(lv.trackId))
            collect(*t, lv, vp, x, y, context, policy == HitPolicy::AllEditable, res.candidates);
    };
    const LayerView* active = order.active ? order.find(order.active) : nullptr;
    if (policy == HitPolicy::ActiveTrackOnly) {
        if (active) visit(*active);
    } else if (policy == HitPolicy::Inspect) {
        // MG-412: every visible layer, active first then front to back; ghosts reported as context, never editable.
        if (active) visit(*active);
        for (auto it = order.layers.rbegin(); it != order.layers.rend(); ++it)
            if (it->trackId != order.active) visit(*it);
    } else {
        if (active && active->editable) visit(*active);
        for (auto it = order.layers.rbegin(); it != order.layers.rend(); ++it)
            if (it->trackId != order.active && it->editable) visit(*it);
    }
    if (!res.candidates.empty()) res.top = res.candidates.front();
    return res;
}

}  // namespace mg::roll
