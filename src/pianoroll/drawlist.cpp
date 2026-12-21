// Layered piano roll draw list, execution and recording backend (MG-407). Qt-free.
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/grid.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <tuple>

namespace mg::roll {

namespace {

bool isBlackKey(int pitch) {
    const int pc = pitch % 12;
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

class Builder {
public:
    explicit Builder(DrawList& dl) : dl_(dl) {
        // MG-430: continuing after a copied prefix behaves exactly like continuing a fresh build (merge runs start at
        // the first batch of the last layer).
        if (!dl_.batches.empty()) {
            std::size_t k = dl_.batches.size() - 1;
            while (k > 0 && dl_.batches[k - 1].layer == dl_.batches.back().layer) --k;
            firstOfLayer_ = k;
        }
    }

    std::uint32_t style(const DrawStyle& s) {
        for (std::uint32_t i = 0; i < dl_.styles.size(); ++i)
            if (dl_.styles[i] == s) return i;
        dl_.styles.push_back(s);
        return std::uint32_t(dl_.styles.size() - 1);
    }

    DrawBatch& batch(DrawLayer layer, CmdKind kind, const DrawStyle& s) {
        // MG-551 follow-up: consecutive commands of one layer usually share a style; the batch found last is reused
        // while nothing could have changed the answer of the searches below (same layer, kind, style and merge run,
        // no batch added since). Same draw list as the full search.
        if (memo_ && memo_->layer == layer && memo_->kind == kind && memo_->style == s && memo_->first == firstOfLayer_ &&
            memo_->batches == dl_.batches.size())
            return dl_.batches[memo_->index];
        const std::uint32_t si = style(s);
        for (std::size_t i = firstOfLayer_; i < dl_.batches.size(); ++i) {
            DrawBatch& b = dl_.batches[i];
            if (b.layer == layer && b.kind == kind && b.style == si) {
                memo_ = Memo{layer, kind, s, firstOfLayer_, dl_.batches.size(), i};
                return b;
            }
        }
        if (dl_.batches.empty() || dl_.batches.back().layer != layer) firstOfLayer_ = dl_.batches.size();
        DrawBatch b;
        b.layer = layer;
        b.kind = kind;
        b.style = si;
        if (kind == CmdKind::Rects) b.rects.reserve(expected_);
        dl_.batches.push_back(std::move(b));
        memo_ = Memo{layer, kind, s, firstOfLayer_, dl_.batches.size(), dl_.batches.size() - 1};
        return dl_.batches.back();
    }

    // Drops rectangles that do not intersect the viewport, then clips to the guard band.
    bool rect(DrawLayer layer, const DrawStyle& s, PixelRect r, StableId noteId) {
        const std::int64_t w = dl_.width, h = dl_.height;
        if (r.w <= 0 || r.h <= 0 || r.x >= w || r.y >= h || r.x + r.w <= 0 || r.y + r.h <= 0) return false;
        const std::int64_t x0 = std::max<std::int64_t>(r.x, -kClipGuardPx), y0 = std::max<std::int64_t>(r.y, -kClipGuardPx);
        const std::int64_t x1 = std::min<std::int64_t>(r.x + r.w, w + kClipGuardPx);
        const std::int64_t y1 = std::min<std::int64_t>(r.y + r.h, h + kClipGuardPx);
        last_ = {std::int32_t(x0), std::int32_t(y0), std::int32_t(x1 - x0), std::int32_t(y1 - y0), noteId};
        batch(layer, CmdKind::Rects, s).rects.push_back(last_);
        return true;
    }
    const RectCmd& last() const { return last_; }  // the rectangle that rect() added last

    // MG-3081: adds rectangles that rect() clipped before, in order.
    void rects(DrawLayer layer, const DrawStyle& s, std::span<const RectCmd> r) {
        auto& to = batch(layer, CmdKind::Rects, s).rects;
        to.insert(to.end(), r.begin(), r.end());
    }
    // MG-3081: room for this many rectangles in each new batch of rectangles.
    void expect(std::size_t rectsPerBatch) { expected_ = rectsPerBatch; }

    // MG-411: start a new merge run (per track in the note layers) so stacking follows layer order even when two
    // tracks share a style.
    void barrier() { firstOfLayer_ = dl_.batches.size(); }

    void text(DrawLayer layer, const DrawStyle& s, TextCmd t) { batch(layer, CmdKind::Texts, s).texts.push_back(std::move(t)); }

    void vline(DrawLayer layer, const DrawStyle& s, std::int64_t x) {
        if (x < 0 || x >= dl_.width) return;
        batch(layer, CmdKind::Lines, s).lines.push_back({std::int32_t(x), 0, std::int32_t(x), std::int32_t(dl_.height)});
    }

private:
    struct Memo {
        DrawLayer layer;
        CmdKind kind;
        DrawStyle style;
        std::size_t first;    // firstOfLayer_ when found
        std::size_t batches;  // batch count when found
        std::size_t index;
    };
    DrawList& dl_;
    std::size_t firstOfLayer_ = 0;
    std::size_t expected_ = 0;
    RectCmd last_{};
    std::optional<Memo> memo_;
};

void grid(Builder& b, const Viewport& vp, const RenderTheme& th, const TimeMap& tm) {
    // MG-408: exact, bounded bar/beat lines (variable meter) from gridLines().
    const DrawStyle barStyle{th.gridBar, th.gridBar, FillPattern::Solid, Outline::Thin};
    const DrawStyle beatStyle{th.gridBeat, th.gridBeat, FillPattern::Solid, Outline::Thin};
    for (const auto& l : gridLines(vp, tm).lines) b.vline(DrawLayer::Grid, l.kind == GridKind::Bar ? barStyle : beatStyle, l.x);
}

std::string hex(Rgba c) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02x%02x%02x%02x", c.r, c.g, c.b, c.a);
    return buf;
}

std::string header(DrawLayer layer, CmdKind kind, const DrawStyle& s, std::size_t n) {
    char buf[160];
    std::snprintf(buf, sizeof buf, "L%d K%d fill=%s stroke=%s p%d o%d n=%zu\n", int(layer), int(kind), hex(s.fill).c_str(),
                  hex(s.stroke).c_str(), int(s.pattern), int(s.outline), n);
    return buf;
}

}  // namespace

std::size_t DrawList::commandCount() const {
    std::size_t n = 0;
    for (const auto& b : batches) n += b.rects.size() + b.lines.size() + b.texts.size();
    return n;
}

std::size_t DrawList::noteRectCount() const {
    std::size_t n = 0;
    for (const auto& b : batches)
        if (b.layer == DrawLayer::Ghost || b.layer == DrawLayer::Active)
            for (const auto& r : b.rects) n += r.noteId != 0;
    return n;
}

std::string DrawList::digest() const {
    RecordingBackend rec;
    execute(*this, rec);
    return rec.log();
}

DrawList buildDrawListBackground(const Viewport& vp, const RenderTheme& theme, const TimeMap* timeMap) {
    DrawList dl;
    dl.width = std::max(0, vp.width);
    dl.height = std::max(0, vp.height);
    Builder b(dl);
    b.rect(DrawLayer::Background, {theme.background, theme.background, FillPattern::Solid, Outline::None},
           {0, 0, dl.width, dl.height}, 0);
    const PitchRange pitches = vp.visiblePitches();
    const DrawStyle rowStyle{theme.rowAlt, theme.rowAlt, FillPattern::Solid, Outline::None};
    for (int p = pitches.high; p >= pitches.low; --p)
        if (isBlackKey(p)) b.rect(DrawLayer::Background, rowStyle, {0, vp.yOfPitch(p), dl.width, vp.rowHeight}, 0);
    if (timeMap) grid(b, vp, theme, *timeMap);
    return dl;
}

DrawList buildDrawList(const Scene& scene, const LayerOrder& order, const Viewport& vp, const RenderTheme& theme,
                       const TimeMap* timeMap, const std::vector<StableId>& selectedNotes) {
    return buildDrawListAfter(buildDrawListBackground(vp, theme, timeMap), scene, order, vp, theme, selectedNotes);
}

DrawList buildDrawListAfter(const DrawList& background, const Scene& scene, const LayerOrder& order, const Viewport& vp,
                            const RenderTheme& theme, const std::vector<StableId>& selectedNotes) {
    DrawList dl = background;
    Builder b(dl);
    const PitchRange pitches = vp.visiblePitches();

    std::vector<StableId> sel = selectedNotes;
    std::sort(sel.begin(), sel.end());
    std::vector<std::pair<PixelRect, StableId>> selRects;
    struct Label { Rgba ink; TextCmd cmd; };
    // The ghost outlines, drawn after all ghost fills: runs of notes of one track and style, over the notes' rectangles.
    struct EdgeRun { StableId track; DrawStyle style; std::size_t first, count; };
    std::vector<EdgeRun> edges;
    std::vector<RectCmd> edgeRects;
    std::vector<Label> labels;
    const TickRange ticks = vp.visibleTicks();
    std::vector<std::uint32_t> idx;
    auto drawLayer = [&](const LayerView& lv, bool active) {
        const TrackItems* t = scene.track(lv.trackId);
        if (!t || !lv.visible || t->items.empty()) return;
        b.barrier();
        idx.clear();
        t->query(ticks, pitches, idx);
        b.expect(idx.size());
        if (!active && edgeRects.size() + idx.size() > edgeRects.capacity()) edgeRects.reserve(2 * (edgeRects.size() + idx.size()));
        const Rgba base = theme.trackColor ? theme.trackColor(lv.trackId) : theme.text;
        DrawStyle st{base, base, FillPattern::Solid, active ? Outline::None : Outline::Thin};
        if (!active) st.fill.a = effectiveGhostAlpha(theme);
        const DrawLayer layer = active ? DrawLayer::Active : DrawLayer::Ghost;
        for (std::uint32_t i : idx) {
            const NoteItem& n = t->items[i];
            const PixelRect r = vp.noteRect(n);
            DrawStyle s = theme.noteStyle ? theme.noteStyle(n, active, st) : st;
            if (!active) {
                // MG-412: ghost fill without outline now; its outline goes to the GhostEdge pass after all ghost fills.
                DrawStyle edge{{0, 0, 0, 0}, s.stroke, FillPattern::Solid, s.outline};
                edge.stroke.a = 255;
                s.outline = Outline::None;
                if (!b.rect(layer, s, r, n.noteId)) continue;
                if (edge.outline != Outline::None) {
                    if (edges.empty() || edges.back().track != lv.trackId || !(edges.back().style == edge))
                        edges.push_back({lv.trackId, edge, edgeRects.size(), 0});
                    edgeRects.push_back(b.last());
                    ++edges.back().count;
                }
            } else if (!b.rect(layer, s, r, n.noteId)) {
                continue;
            }
            if (!sel.empty() && std::binary_search(sel.begin(), sel.end(), n.noteId)) selRects.push_back({r, n.noteId});
            // MG-410: label (track number and state badges) when the visible part of the note is large enough.
            const std::int64_t vx0 = std::max<std::int64_t>(r.x, 0), vx1 = std::min<std::int64_t>(r.x + r.w, dl.width);
            if (theme.noteLabel && vx1 - vx0 >= theme.labelMinWidth && vp.rowHeight >= theme.labelMinRowHeight) {
                std::string text = theme.noteLabel(n, active);
                if (!text.empty()) {
                    const Rgba shown = blendOver(s.fill, theme.background);
                    const Rgba ink = theme.labelInk ? theme.labelInk(shown) : theme.text;
                    labels.push_back({ink, {std::int32_t(vx0 + 2), std::int32_t(r.y), std::move(text)}});
                }
            }
        }
    };
    for (const auto& lv : order.layers)
        if (lv.trackId != order.active) drawLayer(lv, false);
    StableId edgeTrack = 0;
    for (const auto& e : edges) {
        if (e.track != edgeTrack) b.barrier();
        edgeTrack = e.track;
        b.expect(e.count);
        b.rects(DrawLayer::GhostEdge, e.style, std::span<const RectCmd>(edgeRects).subspan(e.first, e.count));
    }
    if (const LayerView* a = order.active ? order.find(order.active) : nullptr) drawLayer(*a, true);
    b.expect(0);
    const DrawStyle selStyle{{0, 0, 0, 0}, theme.selection, FillPattern::Solid, Outline::Thick};
    for (const auto& [r, id] : selRects) b.rect(DrawLayer::Selection, selStyle, r, id);
    for (auto& l : labels) b.text(DrawLayer::Label, {l.ink, l.ink, FillPattern::Solid, Outline::None}, std::move(l.cmd));
    return dl;
}

std::uint8_t effectiveGhostAlpha(const RenderTheme& theme) {
    return theme.dimGhosts ? std::max(theme.ghostAlpha, kGhostAlphaFloor) : std::uint8_t(255);
}

std::vector<DrawnNote> drawnNotes(const DrawList& list, const Scene& scene) {
    std::vector<DrawnNote> out;
    for (const auto& b : list.batches) {
        if (b.kind != CmdKind::Rects || (b.layer != DrawLayer::Ghost && b.layer != DrawLayer::Active)) continue;
        for (const auto& r : b.rects) {
            if (r.noteId == 0) continue;
            const NoteItem* n = scene.findNote(r.noteId);
            out.push_back({std::uint32_t(out.size()), b.layer, n ? n->trackId : 0, r.noteId, r.x, r.y, r.w, r.h});
        }
    }
    return out;
}

std::optional<DrawnNote> topDrawnNoteAt(const std::vector<DrawnNote>& notes, std::int64_t x, std::int64_t y) {
    for (auto it = notes.rbegin(); it != notes.rend(); ++it)
        if (it->contains(x, y)) return *it;
    return std::nullopt;
}

std::string drawnNotesText(const DrawList& list, const Scene& scene, StableId active) {
    std::string s = "mg.drawnNotes v1 " + std::to_string(list.width) + "x" + std::to_string(list.height) +
                    " active=" + std::to_string(active) + "\n";
    for (const auto& d : drawnNotes(list, scene)) {
        char buf[160];
        std::snprintf(buf, sizeof buf, "%u %c t%llu n%llu %d %d %d %d\n", d.paintIndex, d.layer == DrawLayer::Active ? 'A' : 'G',
                      static_cast<unsigned long long>(d.trackId), static_cast<unsigned long long>(d.noteId), d.x, d.y, d.w, d.h);
        s += buf;
    }
    return s;
}

void execute(const DrawList& list, RenderBackend& backend) {
    backend.begin(list.width, list.height);
    for (const auto& b : list.batches) {
        const DrawStyle& s = list.styles[b.style];
        switch (b.kind) {
            case CmdKind::Rects: backend.rects(b.layer, s, b.rects); break;
            case CmdKind::Lines: backend.lines(b.layer, s, b.lines); break;
            case CmdKind::Texts: backend.texts(b.layer, s, b.texts); break;
        }
    }
    backend.end();
}

void RecordingBackend::begin(int width, int height) {
    log_ += "begin " + std::to_string(width) + " " + std::to_string(height) + "\n";
}

void RecordingBackend::rects(DrawLayer layer, const DrawStyle& style, std::span<const RectCmd> cmds) {
    log_ += header(layer, CmdKind::Rects, style, cmds.size());
    for (const auto& c : cmds) {
        char buf[96];
        std::snprintf(buf, sizeof buf, " r %d %d %d %d %llu\n", c.x, c.y, c.w, c.h, static_cast<unsigned long long>(c.noteId));
        log_ += buf;
    }
    commands_ += cmds.size();
}

void RecordingBackend::lines(DrawLayer layer, const DrawStyle& style, std::span<const LineCmd> cmds) {
    log_ += header(layer, CmdKind::Lines, style, cmds.size());
    for (const auto& c : cmds) {
        char buf[64];
        std::snprintf(buf, sizeof buf, " l %d %d %d %d\n", c.x1, c.y1, c.x2, c.y2);
        log_ += buf;
    }
    commands_ += cmds.size();
}

void RecordingBackend::texts(DrawLayer layer, const DrawStyle& style, std::span<const TextCmd> cmds) {
    log_ += header(layer, CmdKind::Texts, style, cmds.size());
    for (const auto& c : cmds) log_ += " t " + std::to_string(c.x) + " " + std::to_string(c.y) + " " + c.text + "\n";
    commands_ += cmds.size();
}

void RecordingBackend::end() { log_ += "end\n"; }

}  // namespace mg::roll
