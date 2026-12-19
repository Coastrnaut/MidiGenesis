// Whole-song zoom frame and click identity bench (MG-1296). Qt-free, no I/O.
#include "midigenesis/pianoroll/whole_song_bench.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <unordered_map>

namespace mg::roll {

Viewport wholeSongViewport(const Scene& scene) {
    Viewport vp;
    vp.width = kWholeSongWidth;
    vp.height = kWholeSongHeight;
    vp.rowHeight = kWholeSongRowHeight;
    vp.scrollX = 0;
    vp.scrollY = 0;
    const std::int64_t end = std::max<std::int64_t>(1, scene.endTick());
    vp.zoom = Zoom{1, std::max<std::int64_t>(1, (end + kWholeSongWidth - 1) / kWholeSongWidth)};
    return vp;
}

// ---- PixelBackend -------------------------------------------------------------------------------------------------

namespace {
std::uint32_t pack(Rgba c) { return std::uint32_t(c.r) | (std::uint32_t(c.g) << 8) | (std::uint32_t(c.b) << 16) | 0xFF000000u; }
Rgba unpack(std::uint32_t v) { return Rgba{std::uint8_t(v), std::uint8_t(v >> 8), std::uint8_t(v >> 16), 255}; }
}  // namespace

void PixelBackend::begin(int width, int height) {
    w_ = std::max(0, width);
    h_ = std::max(0, height);
    px_.assign(std::size_t(w_) * std::size_t(h_), 0xFFFFFFFFu);
    texts_ = 0;
}

void PixelBackend::fill(std::int64_t x, std::int64_t y, std::int64_t w, std::int64_t h, Rgba c) {
    if (c.a == 0 || w <= 0 || h <= 0) return;
    const std::int64_t x0 = std::max<std::int64_t>(0, x), y0 = std::max<std::int64_t>(0, y);
    const std::int64_t x1 = std::min<std::int64_t>(w_, x + w), y1 = std::min<std::int64_t>(h_, y + h);
    if (x0 >= x1 || y0 >= y1) return;
    for (std::int64_t yy = y0; yy < y1; ++yy) {
        std::uint32_t* row = px_.data() + std::size_t(yy) * std::size_t(w_);
        if (c.a == 255) {
            const std::uint32_t v = pack(c);
            for (std::int64_t xx = x0; xx < x1; ++xx) row[xx] = v;
        } else {
            for (std::int64_t xx = x0; xx < x1; ++xx) row[xx] = pack(blendOver(c, unpack(row[xx])));
        }
    }
}

void PixelBackend::rects(DrawLayer, const DrawStyle& style, std::span<const RectCmd> cmds) {
    const int ow = style.outline == Outline::Thick ? 2 : 1;
    const bool outline = style.outline != Outline::None && style.stroke.a != 0;
    for (const RectCmd& r : cmds) {
        fill(r.x, r.y, r.w, r.h, style.fill);
        if (!outline) continue;
        fill(r.x, r.y, r.w, ow, style.stroke);
        fill(r.x, r.y + r.h - ow, r.w, ow, style.stroke);
        fill(r.x, r.y, ow, r.h, style.stroke);
        fill(r.x + r.w - ow, r.y, ow, r.h, style.stroke);
    }
}

void PixelBackend::lines(DrawLayer, const DrawStyle& style, std::span<const LineCmd> cmds) {
    const Rgba c = style.stroke.a != 0 ? style.stroke : style.fill;
    for (const LineCmd& l : cmds) {
        if (l.x1 == l.x2) fill(l.x1, std::min(l.y1, l.y2), 1, std::abs(l.y2 - l.y1) + 1, c);
        else if (l.y1 == l.y2) fill(std::min(l.x1, l.x2), l.y1, std::abs(l.x2 - l.x1) + 1, 1, c);
        else fill(std::min(l.x1, l.x2), std::min(l.y1, l.y2), 1, 1, c);  // the grid draws axis lines only
    }
}

void PixelBackend::texts(DrawLayer, const DrawStyle&, std::span<const TextCmd> cmds) { texts_ += cmds.size(); }

std::uint64_t PixelBackend::checksum() const {
    std::uint64_t h = 1469598103934665603ull;
    for (std::uint32_t v : px_) {
        h ^= v;
        h *= 1099511628211ull;
    }
    return h;
}

// ---- Product renderer ---------------------------------------------------------------------------------------------

ProductFrameRenderer::ProductFrameRenderer(const Scene& scene) : scene_(scene), order_(LayerOrder::fromScene(scene)) {
    theme_.trackColor = [](StableId id) {
        return Rgba{std::uint8_t(40 + (id * 53) % 180), std::uint8_t(60 + (id * 97) % 160), std::uint8_t(80 + (id * 29) % 150), 255};
    };
}

void ProductFrameRenderer::prepare(const Viewport& vp) {
    vp_ = vp;
    list_ = buildDrawListCached(cache_, scene_, order_, vp_, theme_);
}

void ProductFrameRenderer::draw(RenderBackend& backend) { execute(list_, backend); }

StableId ProductFrameRenderer::hit(std::int64_t x, std::int64_t y) const {
    return hitTest(scene_, order_, vp_, x, y, HitPolicy::Inspect).top.noteId;
}

// ---- Clicks and oracle --------------------------------------------------------------------------------------------

std::vector<std::pair<std::int64_t, std::int64_t>> wholeSongClicks(const DrawList& list, const Scene& scene) {
    std::vector<std::pair<std::int64_t, std::int64_t>> out;
    const std::int64_t w = std::max(1, list.width), h = std::max(1, list.height);
    const std::int64_t n = std::int64_t(kWholeSongGridClicks);
    for (std::int64_t gy = 0; gy < n; ++gy)
        for (std::int64_t gx = 0; gx < n; ++gx) out.emplace_back((2 * gx + 1) * w / (2 * n), (2 * gy + 1) * h / (2 * n));
    const auto drawn = drawnNotes(list, scene);
    const std::size_t take = std::min(drawn.size(), kWholeSongNoteClicks);
    for (std::size_t i = 0; i < take; ++i) {
        const DrawnNote& d = drawn[i * drawn.size() / take];
        const std::int64_t cx = std::int64_t(d.x) + std::int64_t(d.w) / 2, cy = std::int64_t(d.y) + std::int64_t(d.h) / 2;
        if (cx >= 0 && cx < w && cy >= 0 && cy < h) out.emplace_back(cx, cy);
    }
    return out;
}

std::vector<StableId> drawnNotesAt(const DrawList& list, const Scene& scene,
                                   const std::vector<std::pair<std::int64_t, std::int64_t>>& clicks) {
    // Clicks bucketed by column; one pass over the drawn rectangles in paint order, so the last writer is the
    // front-most drawn note.
    std::unordered_map<std::int64_t, std::vector<std::size_t>> byColumn;
    for (std::size_t i = 0; i < clicks.size(); ++i) byColumn[clicks[i].first].push_back(i);
    std::vector<std::int64_t> columns;
    for (const auto& [x, _] : byColumn) columns.push_back(x);
    std::sort(columns.begin(), columns.end());
    std::vector<StableId> out(clicks.size(), 0);
    for (const DrawnNote& d : drawnNotes(list, scene)) {
        auto it = std::lower_bound(columns.begin(), columns.end(), std::int64_t(d.x));
        for (; it != columns.end() && *it < std::int64_t(d.x) + d.w; ++it)
            for (std::size_t i : byColumn[*it])
                if (d.contains(clicks[i].first, clicks[i].second)) out[i] = d.noteId;
    }
    return out;
}

// ---- Bench --------------------------------------------------------------------------------------------------------

double nearestRankPercentile(std::vector<double> values, double q) {
    if (values.empty()) return 0;
    std::sort(values.begin(), values.end());
    const double rank = std::ceil(q * double(values.size()));
    const std::size_t idx = rank < 1 ? 0 : std::min(values.size() - 1, std::size_t(rank) - 1);
    return values[idx];
}

namespace {
double frameMs(FrameRenderer& r, const Viewport& vp, PixelBackend& px) {
    const auto t0 = std::chrono::steady_clock::now();
    r.prepare(vp);
    r.draw(px);
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}
}  // namespace

WholeSongFrameReport measureWholeSong(FrameRenderer& renderer, const Scene& scene, std::string sceneName,
                                      const BenchOptions& options) {
    WholeSongFrameReport r;
    r.scene = std::move(sceneName);
    r.notes = scene.noteCount();
    const Viewport vp = wholeSongViewport(scene);
    r.width = vp.width;
    r.height = vp.height;
    PixelBackend px;
    r.coldMs = frameMs(renderer, vp, px);
    for (int i = 0; i < options.warmFrames; ++i) r.warmMs.push_back(frameMs(renderer, vp, px));
    r.frames = int(r.warmMs.size());
    r.pixelChecksum = px.checksum();
    if (r.frames == 0) r.failures.push_back("bench.no_frames");
    r.p50 = nearestRankPercentile(r.warmMs, 0.50);
    r.p95 = nearestRankPercentile(r.warmMs, 0.95);
    r.max = r.warmMs.empty() ? 0 : *std::max_element(r.warmMs.begin(), r.warmMs.end());
    r.target33 = r.frames > 0 && r.p95 <= kWholeSongTargetMs ? "met" : "missed";
#ifdef NDEBUG
    r.targetEnforced = options.enforceTarget;
#endif
    if (r.targetEnforced && r.target33 != "met") r.failures.push_back("bench.target_missed");

    // Click identity at the same zoom, against the rectangles drawn in the last frame.
    const DrawList& list = renderer.drawList();
    const auto clicks = wholeSongClicks(list, scene);
    const auto drawn = drawnNotesAt(list, scene, clicks);
    r.clicks = clicks.size();
    for (std::size_t i = 0; i < clicks.size(); ++i) {
        const StableId view = renderer.hit(clicks[i].first, clicks[i].second);
        if (drawn[i] != 0) ++r.hits;
        if (view == drawn[i]) continue;
        ++r.mismatches;
        if (r.examples.size() < kWholeSongExamples)
            r.examples.push_back(std::to_string(clicks[i].first) + "," + std::to_string(clicks[i].second) + " view=" +
                                 std::to_string(view) + " drawn=" + std::to_string(drawn[i]));
    }
    if (r.mismatches) r.failures.push_back("bench.hit_mismatch");
    return r;
}

std::string wholeSongReportLine(const WholeSongFrameReport& r) {
    char buf[512];
    std::snprintf(buf, sizeof buf,
                  "%s notes=%zu view=%dx%d cold=%.2f p50=%.2f p95=%.2f max=%.2f frames=%d 33ms=%s%s clicks=%zu hits=%zu "
                  "mismatches=%zu",
                  r.scene.c_str(), r.notes, r.width, r.height, r.coldMs, r.p50, r.p95, r.max, r.frames, r.target33.c_str(),
                  r.targetEnforced ? "" : "(not enforced)", r.clicks, r.hits, r.mismatches);
    std::string s = buf;
    if (r.pass()) {
        s += " pass";
    } else {
        s += " fail:";
        for (const auto& f : r.failures) s += " " + f;
    }
    return s;
}

}  // namespace mg::roll
