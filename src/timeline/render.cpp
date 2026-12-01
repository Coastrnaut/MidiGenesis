// Arrangement timeline layout and draw list (MG-433..MG-436). See include/midigenesis/timeline/render.h.
#include "midigenesis/timeline/render.h"

#include <algorithm>

#include "midigenesis/timeline/cues.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/navigation.h"

namespace mg::tl {

namespace {

using roll::DrawBatch;
using roll::DrawLayer;
using roll::DrawList;
using roll::DrawStyle;
using roll::Outline;
using roll::Rgba;

struct Builder {
    DrawList dl;
    std::uint32_t style(const DrawStyle& s) {
        for (std::size_t i = 0; i < dl.styles.size(); ++i)
            if (dl.styles[i] == s) return static_cast<std::uint32_t>(i);
        dl.styles.push_back(s);
        return static_cast<std::uint32_t>(dl.styles.size() - 1);
    }
    DrawBatch& batch(DrawLayer layer, roll::CmdKind kind, const DrawStyle& s) {
        DrawBatch b;
        b.layer = layer;
        b.kind = kind;
        b.style = style(s);
        dl.batches.push_back(std::move(b));
        return dl.batches.back();
    }
    void rect(DrawLayer layer, const DrawStyle& s, std::int64_t x, std::int64_t y, std::int64_t w, std::int64_t h) {
        batch(layer, roll::CmdKind::Rects, s).rects.push_back({std::int32_t(x), std::int32_t(y), std::int32_t(w), std::int32_t(h), 0});
    }
    void text(DrawLayer layer, Rgba ink, std::int64_t x, std::int64_t y, std::string t) {
        DrawStyle s;
        s.stroke = ink;
        batch(layer, roll::CmdKind::Texts, s).texts.push_back({std::int32_t(x), std::int32_t(y), std::move(t)});
    }
};

DrawStyle fill(Rgba c, Rgba stroke = {}, Outline o = Outline::None) {
    DrawStyle s;
    s.fill = c;
    s.stroke = stroke;
    s.outline = o;
    return s;
}

// MG-436 overview strip (layout.minimapHeight > 0): the whole song in the canvas width, section blocks, and the
// visible window outline. The strip has its own linear mapping (navigation.h overview()); never distorted.
void drawOverview(Builder& b, const TimelineFrame& f, const TimelineLayout& l, const roll::Viewport& cv, const TimelineTheme& th) {
    if (l.minimapHeight <= 0 || !f.timeline) return;
    const Overview ov = overview(*f.timeline, cv, l.canvasWidth(), l.minimapHeight);
    b.rect(DrawLayer::Background, fill(th.header), l.headerWidth, 0, l.canvasWidth(), l.minimapHeight);
    b.text(DrawLayer::Label, th.text, 4, 1, "Overview");
    for (const auto& s : f.timeline->sections()) {
        const std::int64_t x0 = ov.strip.xOfTick(s.begin);
        const std::int64_t x1 = std::max(x0 + 1, ov.strip.xOfTick(s.end));
        b.rect(DrawLayer::Grid, fill(th.markerFill, th.grid, Outline::Thin), l.headerWidth + x0, 2, x1 - x0, std::max(2, l.minimapHeight - 4));
    }
    b.rect(DrawLayer::Selection, fill(Rgba{0, 0, 0, 0}, th.focus, Outline::Thick), l.headerWidth + ov.window.x, 0, ov.window.w,
           l.minimapHeight);
}

// MG-436 shared playhead: a one-pixel line from the marker row to the last lane, at the view's own exact x.
void drawPlayhead(Builder& b, const TimelineFrame& f, const TimelineLayout& l, const roll::Viewport& cv, const TimelineTheme& th) {
    if (!f.playhead) return;
    const auto x = playheadX(cv, *f.playhead);
    if (!x) return;
    const std::size_t lanes = f.timeline ? f.timeline->lanes().size() : 0;
    const std::int64_t bottom = std::min<std::int64_t>(l.height, l.lanesY() + std::int64_t(lanes) * l.laneHeight);
    const std::int64_t h = std::max<std::int64_t>(l.markerRowHeight + 1, bottom - l.markerRowY());
    b.rect(DrawLayer::Overlay, fill(th.text), *x + l.headerWidth, l.markerRowY(), 1, h);
}

// MG-435 visible scope: translucent focus band plus a Thick outline over the marker row and each scoped lane, and the
// scope text in the marker-row header cell (fitted; the full text is the view's status/accessible text).
void drawRange(Builder& b, const TimelineFrame& f, const TimelineLayout& l, const roll::Viewport& cv, const TimelineTheme& th) {
    if (!f.range) return;
    const roll::PixelRect band = rangeBand(*f.range, cv);
    const std::int64_t x0 = std::max<std::int64_t>(band.x, -1), x1 = std::min<std::int64_t>(band.x + band.w, cv.width + 1);
    Rgba tint = th.focus;
    tint.a = 56;
    auto row = [&](std::int64_t y, std::int64_t h) {
        if (x1 <= x0 || y >= l.height) return;
        b.rect(DrawLayer::Selection, fill(tint), band.x + l.headerWidth, y, band.w, h);
        b.rect(DrawLayer::Selection, fill(Rgba{0, 0, 0, 0}, th.focus, Outline::Thick), band.x + l.headerWidth, y, band.w, h);
    };
    row(l.markerRowY(), l.markerRowHeight - 1);
    if (f.timeline)
        for (std::size_t i = 0; i < f.timeline->lanes().size(); ++i)
            if (std::binary_search(f.range->tracks.begin(), f.range->tracks.end(), f.timeline->lanes()[i].trackId))
                row(l.lanesY() + std::int64_t(i) * l.laneHeight, l.laneHeight);
    const std::string t = fitLabel(f.rangeText, l.headerWidth - 8);
    if (!t.empty()) b.text(DrawLayer::Label, th.text, 4, l.markerRowY() + 4, t);
}

}  // namespace

roll::Viewport TimelineLayout::canvasViewport(const roll::Viewport& vp) const {
    roll::Viewport c = vp;
    c.width = std::clamp(canvasWidth(), 1, roll::kMaxViewportExtent);
    c.height = std::clamp(height, 1, roll::kMaxViewportExtent);
    return c;
}

TimelineTheme timelineTheme(const roll::TrackPalette& p, roll::Theme t) {
    TimelineTheme th;
    th.background = p.themeColor(t, "canvas");
    th.header = p.themeColor(t, "canvasAlt");
    th.text = p.themeColor(t, "text");
    th.grid = p.themeColor(t, "gridBar");
    th.focus = p.themeColor(t, "focus");
    th.markerFill = p.themeColor(t, "canvasAlt");
    return th;
}

std::string fitLabel(const std::string& text, int px) {
    if (px < kMinLabelPx) return {};
    const std::size_t maxChars = static_cast<std::size_t>(px / kApproxCharPx);
    if (text.size() <= maxChars) return text;
    if (maxChars <= 3) return {};
    return text.substr(0, maxChars - 3) + "...";
}

std::string markerLabel(const SectionMarker& m) {
    return m.label + " (" + std::string(sectionKindName(m.kind)) + ", " + std::to_string(m.bars) + (m.bars == 1 ? " bar)" : " bars)");
}

roll::DrawList buildTimelineDrawList(const TimelineFrame& f, const TimelineLayout& l, const roll::Viewport& vp,
                                     const TimelineTheme& th) {
    Builder b;
    b.dl.width = l.width;
    b.dl.height = l.height;
    const roll::Viewport cv = l.canvasViewport(vp);
    const std::int64_t hx = l.headerWidth;
    b.rect(DrawLayer::Background, fill(th.background), 0, 0, l.width, l.height);
    b.rect(DrawLayer::Background, fill(th.header), 0, 0, l.headerWidth, l.height);
    drawOverview(b, f, l, cv, th);
    // marker row
    const int my = l.markerRowY();
    b.rect(DrawLayer::Grid, fill(th.grid), 0, my + l.markerRowHeight - 1, l.width, 1);
    if (!f.range) b.text(DrawLayer::Label, th.text, 4, my + 4, "Sections");  // the scope text replaces it (MG-435)
    if (f.markers && !f.markers->empty()) {
        const auto& ms = *f.markers;
        for (std::size_t i : markerDrawOrder(ms)) {
            const roll::PixelRect r = markerRect(ms[i], cv, my, l.markerRowHeight - 1);
            const std::int64_t x0 = std::max<std::int64_t>(r.x, -1), x1 = std::min<std::int64_t>(r.x + r.w, cv.width + 1);
            if (x1 <= x0) continue;
            const Outline o = markerOutline(ms[i].locked);  // MG-532: one source with the cue catalogue
            b.rect(DrawLayer::Active, fill(th.markerFill, th.grid, o), x0 + hx, r.y, x1 - x0, r.h);
            const std::int64_t visible = std::min<std::int64_t>(x1, cv.width) - std::max<std::int64_t>(x0, 0);
            const std::string lab = fitLabel(markerLabel(ms[i]), static_cast<int>(std::max<std::int64_t>(0, visible - 6)));
            if (!lab.empty()) b.text(DrawLayer::Label, th.text, std::max<std::int64_t>(x0, 0) + hx + 3, my + 4, lab);
        }
        if (f.focusedMarker && *f.focusedMarker < ms.size()) {
            const roll::PixelRect r = markerRect(ms[*f.focusedMarker], cv, my, l.markerRowHeight - 1);
            const std::int64_t x0 = std::max<std::int64_t>(r.x, -1), x1 = std::min<std::int64_t>(r.x + r.w, cv.width + 1);
            if (x1 > x0) {
                DrawStyle s = fill(Rgba{0, 0, 0, 0}, th.focus, Outline::Thick);
                b.rect(DrawLayer::Selection, s, x0 + hx, r.y, x1 - x0, r.h);
            }
        }
    } else {
        b.text(DrawLayer::Label, th.text, hx + 4, my + 4, "No sections");
    }

    // MG-434 track lanes.
    const std::vector<TrackLane>* lanes = f.timeline ? &f.timeline->lanes() : nullptr;
    if (!lanes || lanes->empty()) {
        b.text(DrawLayer::Label, th.text, hx + 4, l.lanesY() + 4, "No tracks");
        drawRange(b, f, l, cv, th);
        drawPlayhead(b, f, l, cv, th);
        return b.dl;
    }
    const roll::TrackPalette& pal = f.palette ? *f.palette : roll::TrackPalette::builtin();
    const bool solo = anySolo(*f.timeline);
    Rgba barInk = th.text;
    barInk.a = 160;
    for (std::size_t i = 0; i < lanes->size(); ++i) {
        const TrackLane& lane = (*lanes)[i];
        const int top = laneTop(l, i);
        if (top >= l.height) break;  // lanes below the visible height are not drawn (still keyboard-selectable)
        const roll::TrackStyle st = laneStyle(pal, lane.trackId, f.theme, f.layers);
        b.rect(DrawLayer::Grid, fill(th.grid), 0, top + l.laneHeight - 1, l.width, 1);
        const LaneCues cues = laneCues(lane, solo);
        const std::string head = cues.badges.empty() ? lane.name : lane.name + "  " + cues.badges;
        const std::string fitted = fitLabel(head, l.headerWidth - 8);
        if (!fitted.empty()) b.text(DrawLayer::Label, th.text, 4, top + 6, fitted);
        // clip blocks in the piano roll's colour and pattern for this track ID
        for (const Clip& c : lane.clips) {
            const roll::PixelRect r = clipRect(c, cv, top, l.laneHeight);
            const std::int64_t x0 = std::max<std::int64_t>(r.x, -1), x1 = std::min<std::int64_t>(r.x + r.w, cv.width + 1);
            if (x1 <= x0) continue;
            DrawStyle s;
            s.fill = st.color;
            s.stroke = roll::labelInk(st.color);
            s.pattern = st.pattern;
            s.outline = clipOutline(lane.locked || c.lockedNotes > 0);  // MG-532: locked clips carry a noncolour cue
            b.rect(DrawLayer::Ghost, s, x0 + hx, r.y, x1 - x0, r.h);
        }
        // density thumbnail: one bar per non-empty column, scaled to the lane maximum
        if (f.scene) {
            const DensityStrip d = densityStrip(f.scene->track(lane.trackId), cv);
            if (d.max > 0) {
                DrawBatch& bars = b.batch(DrawLayer::Overlay, roll::CmdKind::Rects, fill(barInk));
                const std::int64_t span = std::max(1, l.laneHeight - 6);
                for (std::size_t x = 0; x < d.counts.size(); ++x) {
                    if (d.counts[x] == 0) continue;
                    const std::int64_t h = std::max<std::int64_t>(1, std::int64_t(d.counts[x]) * span / d.max);
                    bars.rects.push_back({std::int32_t(std::int64_t(x) + hx), std::int32_t(top + l.laneHeight - 3 - h), 1, std::int32_t(h), 0});
                }
            }
        }
        // shared selection: active lane Thick, other selected lanes Thin (outline only)
        const bool selected = std::find(f.selectedTracks.begin(), f.selectedTracks.end(), lane.trackId) != f.selectedTracks.end();
        if (lane.trackId == f.activeTrack && f.activeTrack != 0)
            b.rect(DrawLayer::Selection, fill(Rgba{0, 0, 0, 0}, th.focus, Outline::Thick), 0, top, l.width, l.laneHeight);
        else if (selected)
            b.rect(DrawLayer::Selection, fill(Rgba{0, 0, 0, 0}, th.focus, Outline::Thin), 0, top, l.width, l.laneHeight);
    }
    drawRange(b, f, l, cv, th);
    drawPlayhead(b, f, l, cv, th);
    return b.dl;
}

}  // namespace mg::tl
