#pragma once
// Layered piano roll: layer order and hit testing (MG-407). Qt-free.
// Hit testing uses the same note rectangle as the draw list, so what is drawn is what is hit.
#include <cstdint>
#include <vector>

#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

struct LayerView {
    StableId trackId = 0;
    bool visible = true;
    bool editable = true;
    bool operator==(const LayerView&) const = default;
};

// Render/hit order of track layers, back to front. The active layer is drawn in front of all others.
struct LayerOrder {
    std::vector<LayerView> layers;
    StableId active = 0;  // 0 = no active layer
    // Default: every scene track visible and editable, song order, first track active.
    static LayerOrder fromScene(const Scene& scene);
    const LayerView* find(StableId trackId) const;
};

// ActiveTrackOnly = focus mode (MG-412/MG-413): only the active layer; AllEditable = explicit multi-track editing
// (MG-414); Inspect (MG-412) = every visible layer for identification, context candidates never editable.
enum class HitPolicy : std::uint8_t { ActiveTrackOnly, AllEditable, Inspect };
// MG-421: ResizeStart (appended) = the start handle of a note at least kStartHandleMinWidthPx wide.
enum class HitPart : std::uint8_t { None, Body, ResizeEnd, ResizeStart };

inline constexpr int kResizeHandlePx = 4;
// Notes this wide (or wider) have a start and an end handle of kResizeHandlePx each; narrower notes keep the MG-407
// rule (an end handle of min(kResizeHandlePx, w / 2) pixels when w >= 2, otherwise body only).
inline constexpr int kStartHandleMinWidthPx = 2 * kResizeHandlePx;
static_assert(kStartHandleMinWidthPx == 8);

struct HitCandidate {
    StableId noteId = 0;
    StableId trackId = 0;
    HitPart part = HitPart::None;
    bool editable = false;
    bool context = false;  // MG-412: from a non-active (ghost) layer
    bool operator==(const HitCandidate&) const = default;
};

struct HitResult {
    HitCandidate top;                       // front-most candidate (part None when nothing was hit)
    std::vector<HitCandidate> candidates;   // every candidate, front to back
    bool hit() const { return top.part != HitPart::None; }
};

// Candidate layers: ActiveTrackOnly -> the active layer if visible; AllEditable -> visible and editable layers.
// Order: active layer first, then the others from front (last in `layers`) to back; within a layer later items first.
HitResult hitTest(const Scene& scene, const LayerOrder& order, const Viewport& vp, std::int64_t x, std::int64_t y,
                  HitPolicy policy = HitPolicy::ActiveTrackOnly);

}  // namespace mg::roll
