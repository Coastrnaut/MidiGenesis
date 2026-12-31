// Whole-song zoom frame and click identity bench (MG-1296). Qt-free, no I/O.
#include "midigenesis/pianoroll/whole_song_bench.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <unordered_set>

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
    // Mixes whole pixels, not bytes, so it is not FNV-1a and doesn't use core/fnv.h: other values would come out (MG-1026).
    std::uint64_t h = 1469598103934665603ull;
    for (std::uint32_t v : px_) {
        h ^= v;
        h *= 1099511628211ull;
    }
    return h;
}

// ---- Product renderer ---------------------------------------------------------------------------------------------

ProductFrameRenderer::ProductFrameRenderer(const Scene& scene, const ProposalDiff* overlay)
    : scene_(scene), overlay_(overlay), order_(LayerOrder::fromScene(scene)) {
    theme_.trackColor = [](StableId id) {
        return Rgba{std::uint8_t(40 + (id * 53) % 180), std::uint8_t(60 + (id * 97) % 160), std::uint8_t(80 + (id * 29) % 150), 255};
    };
}

void ProductFrameRenderer::prepare(const Viewport& vp) {
    vp_ = vp;
    list_ = buildDrawListCached(cache_, scene_, order_, vp_, theme_);
    if (overlay_) appendProposalOverlay(list_, *overlay_, order_, vp_, theme_);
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

// ---- MG-1327: proposal hatching and notes that start off screen ----------------------------------------------------

namespace {
std::uint64_t splitMix64(std::uint64_t& state) {
    std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

// Raises nextId above every track and note id, so allocateId() never repeats one.
void raiseNextId(Composition& c) {
    StableId top = 0;
    for (const Track& t : c.tracks) {
        top = std::max(top, t.id);
        for (const Note& n : t.notes) top = std::max(top, n.id);
    }
    c.nextId = std::max(c.nextId, top + 1);
}
}  // namespace

Composition withSustainedNotes(const Composition& song, std::size_t count, int bars) {
    Composition out = song;
    if (out.tracks.empty() || count == 0 || bars <= 0) return out;
    raiseNextId(out);
    const Tick end = std::max<Tick>(1, song.endTick());
    const Tick length = Tick(bars) * Tick(out.timeMap.ppq()) * 4;
    Track& track = out.tracks.front();
    for (std::size_t k = 0; k < count; ++k) {
        const Tick centre = Tick(2 * k + 1) * end / Tick(2 * count);
        Note n;
        n.id = out.allocateId();
        n.start = std::max<Tick>(0, centre - length / 2);
        n.duration = length;
        n.pitch = 36 + int(k % 80);  // distinct pitches for up to 80 notes
        n.velocity = 80;
        track.notes.push_back(n);
    }
    track.sortEvents();
    return out;
}

Composition benchProposalCandidate(const Composition& base, std::uint64_t seed, std::size_t added, std::size_t removed,
                                   std::size_t changed) {
    Composition c = base;
    raiseNextId(c);
    std::vector<std::pair<std::size_t, std::size_t>> all;  // (track, note) over the whole song
    for (std::size_t t = 0; t < c.tracks.size(); ++t)
        for (std::size_t i = 0; i < c.tracks[t].notes.size(); ++i) all.emplace_back(t, i);
    const std::size_t n = all.size();
    if (n == 0) return c;
    std::uint64_t state = seed;
    // Partial Fisher-Yates: the first `picks` entries are distinct notes, removed first, then changed.
    const std::size_t picks = std::min(n, removed + changed);
    for (std::size_t i = 0; i < picks; ++i) {
        const std::size_t j = i + std::size_t(splitMix64(state) % std::uint64_t(n - i));
        std::swap(all[i], all[j]);
    }
    std::vector<std::vector<char>> drop(c.tracks.size());
    for (std::size_t t = 0; t < c.tracks.size(); ++t) drop[t].assign(c.tracks[t].notes.size(), 0);
    const std::size_t removedCount = std::min(removed, picks);
    for (std::size_t i = 0; i < removedCount; ++i) drop[all[i].first][all[i].second] = 1;
    for (std::size_t i = removedCount; i < picks; ++i) {
        Note& note = c.tracks[all[i].first].notes[all[i].second];
        note.pitch = note.pitch < kMaxPitch ? note.pitch + 1 : note.pitch - 1;
        note.start += Tick(c.timeMap.ppq());
    }
    std::vector<std::vector<Note>> extra(c.tracks.size());
    for (std::size_t i = 0; i < added; ++i) {
        const auto [t, k] = all[std::size_t(splitMix64(state) % std::uint64_t(n))];
        Note note = base.tracks[t].notes[k];
        note.id = c.allocateId();
        note.pitch = note.pitch <= kMaxPitch - 2 ? note.pitch + 2 : note.pitch - 2;
        note.locked = false;
        extra[t].push_back(note);
    }
    for (std::size_t t = 0; t < c.tracks.size(); ++t) {
        std::vector<Note> kept;
        kept.reserve(c.tracks[t].notes.size() + extra[t].size());
        for (std::size_t i = 0; i < c.tracks[t].notes.size(); ++i)
            if (!drop[t][i]) kept.push_back(std::move(c.tracks[t].notes[i]));
        for (Note& note : extra[t]) kept.push_back(std::move(note));
        c.tracks[t].notes = std::move(kept);
        c.tracks[t].sortEvents();
    }
    return c;
}

HatchedFrameTimes measureHatchedFrames(FrameRenderer& renderer, const Viewport& vp, std::string name, int warmFrames,
                                       const ProposalDiff* overlay, bool enforceTarget) {
    HatchedFrameTimes t;
    t.name = std::move(name);
    t.width = vp.width;
    t.height = vp.height;
    PixelBackend px;
    t.coldMs = frameMs(renderer, vp, px);
    for (int i = 0; i < warmFrames; ++i) t.warmMs.push_back(frameMs(renderer, vp, px));
    t.frames = int(t.warmMs.size());
    t.p50 = nearestRankPercentile(t.warmMs, 0.50);
    t.p95 = nearestRankPercentile(t.warmMs, 0.95);
    t.max = t.warmMs.empty() ? 0 : *std::max_element(t.warmMs.begin(), t.warmMs.end());
    t.target33 = t.frames > 0 && t.p95 <= kWholeSongTargetMs ? "met" : "missed";
    if (t.frames == 0) t.failures.push_back("bench.no_frames");
#ifdef NDEBUG
    t.targetEnforced = enforceTarget;
#else
    (void)enforceTarget;
#endif
    if (t.targetEnforced && t.target33 != "met") t.failures.push_back("bench.target_missed");

    std::unordered_map<StableId, ChangeKind> kinds;
    if (overlay)
        for (const ProposalEntry& e : overlay->entries) kinds.emplace(e.noteId, e.kind);
    for (const DrawBatch& b : renderer.drawList().batches) {
        if (b.kind != CmdKind::Rects) continue;
        if (b.layer == DrawLayer::Ghost || b.layer == DrawLayer::Active) {
            for (const RectCmd& r : b.rects)
                if (r.noteId != 0) ++t.notes;
            continue;
        }
        if (b.layer != DrawLayer::Overlay) continue;
        for (const RectCmd& r : b.rects) {
            ++t.overlayMarks;
            const auto it = kinds.find(r.noteId);
            if (it == kinds.end()) continue;
            if (it->second == ChangeKind::Added) ++t.marksByKind.added;
            else if (it->second == ChangeKind::Removed) ++t.marksByKind.removed;
            else ++t.marksByKind.changed;
        }
    }
    return t;
}

std::string hatchedFramesLine(const HatchedFrameTimes& t) {
    char buf[512];
    std::snprintf(buf, sizeof buf,
                  "hatched %s notes=%zu view=%dx%d overlay=%zu added=%zu removed=%zu changed=%zu cold=%.2f p50=%.2f "
                  "p95=%.2f max=%.2f frames=%d 33ms=%s%s",
                  t.name.c_str(), t.notes, t.width, t.height, t.overlayMarks, t.marksByKind.added, t.marksByKind.removed,
                  t.marksByKind.changed, t.coldMs, t.p50, t.p95, t.max, t.frames, t.target33.c_str(), t.targetEnforced ? "" : "(not enforced)");
    std::string s = buf;
    if (!t.pass()) {
        s += " fail:";
        for (const auto& f : t.failures) s += " " + f;
    }
    return s;
}

std::vector<Viewport> crossingWindows(const Scene& scene, std::size_t count, int zoomFactor) {
    std::vector<Viewport> out;
    const Viewport whole = wholeSongViewport(scene);
    const Tick end = std::max<Tick>(1, scene.endTick());
    Zoom zoom = whole.zoom;
    zoom.den = std::max<std::int64_t>(1, whole.zoom.den / std::max(1, zoomFactor));
    for (std::size_t k = 0; k < count; ++k) {
        Viewport vp = whole;
        vp.zoom = zoom;
        const Tick left = Tick(2 * k + 1) * end / Tick(2 * count);
        vp.scrollX = vp.absX(left);
        out.push_back(vp);
    }
    return out;
}

CrossingPresenceReport checkCrossingPresence(const DrawList& drawn, const Scene& scene, const LayerOrder& order,
                                             const ProposalDiff* overlay, const Viewport& vp, std::string viewName,
                                             bool requireCrossing) {
    CrossingPresenceReport r;
    r.view = std::move(viewName);
    const std::int64_t w = vp.width, h = vp.height;
    const Tick first = vp.firstTickAtX(0);
    // Plain geometry: the half-open note rectangle overlaps [0, width) x [0, height).
    auto overlaps = [&](const PixelRect& p) {
        return p.w > 0 && p.h > 0 && p.x < w && p.x + p.w > 0 && p.y < h && p.y + p.h > 0;
    };
    bool missingCrossing = false, missingInside = false;
    auto miss = [&](const char* kind, StableId track, StableId id, Tick start, Tick end) {
        (start < first ? missingCrossing : missingInside) = true;
        r.missing.push_back({kind, track, id, start, end});
        if (r.examples.size() < kCrossingExamples)
            r.examples.push_back(std::string(kind) + " t" + std::to_string(track) + " n" + std::to_string(id) + " " +
                                 std::to_string(start) + ".." + std::to_string(end));
    };

    // Notes: every item of every visible layer, scanned linearly (no interval index, no culling).
    std::unordered_set<StableId> drawnIds;
    for (const DrawnNote& d : drawnNotes(drawn, scene)) drawnIds.insert(d.noteId);
    for (const LayerView& lv : order.layers) {
        if (!lv.visible) continue;
        const TrackItems* t = scene.track(lv.trackId);
        if (!t) continue;
        for (const NoteItem& n : t->items) {
            if (!overlaps(vp.noteRect(n))) continue;
            ++r.expectedNotes;
            if (n.start < first) {
                ++r.crossingExpected;
                ++r.crossingNotes;
            }
            if (drawnIds.count(n.noteId)) ++r.drawnNotes;
            else miss("note", n.trackId, n.noteId, n.start, n.end());
        }
    }

    // Marks: every proposal place, matched to an Overlay rectangle with the same note id on the same row that covers
    // part of the place's visible columns.
    if (overlay) {
        std::unordered_map<StableId, std::vector<RectCmd>> marks;
        for (const DrawBatch& b : drawn.batches) {
            if (b.kind != CmdKind::Rects || b.layer != DrawLayer::Overlay) continue;
            for (const RectCmd& m : b.rects)
                if (m.noteId != 0) marks[m.noteId].push_back(m);
        }
        auto checkPlace = [&](const ProposalEntry& e, const NoteItem& n) {
            const PixelRect p = vp.noteRect(n);
            if (!overlaps(p)) return;
            ++r.expectedMarks;
            if (n.start < first) ++r.crossingExpected;
            const std::int64_t vx0 = std::max<std::int64_t>(p.x, 0), vx1 = std::min<std::int64_t>(p.x + p.w, w);
            bool found = false;
            const auto it = marks.find(e.noteId);
            if (it != marks.end())
                for (const RectCmd& m : it->second)
                    if (std::int64_t(m.y) == p.y && std::int64_t(m.x) < vx1 && std::int64_t(m.x) + m.w > vx0) {
                        found = true;
                        break;
                    }
            if (found) ++r.drawnMarks;
            else miss("mark", e.shownTrack(), e.noteId, n.start, n.end());
        };
        for (const ProposalEntry& e : overlay->entries) {
            const LayerView* lv = order.find(e.shownTrack());
            if (!lv || !lv->visible) continue;
            if (e.kind == ChangeKind::Removed) {
                checkPlace(e, e.before);
            } else if (e.kind == ChangeKind::Added) {
                checkPlace(e, e.after);
            } else {
                checkPlace(e, e.before);
                checkPlace(e, e.after);
            }
        }
    }

    if (missingCrossing) r.failures.push_back("bench.missing_crossing");
    if (missingInside) r.failures.push_back("bench.missing_note");
    if (requireCrossing && r.crossingNotes == 0) r.failures.push_back("bench.no_crossing_note");
    return r;
}

std::string crossingPresenceLine(const CrossingPresenceReport& r) {
    char buf[512];
    std::snprintf(buf, sizeof buf, "crossing %s expected=%zu drawn=%zu marks=%zu/%zu crossing=%zu", r.view.c_str(),
                  r.expectedNotes, r.drawnNotes, r.drawnMarks, r.expectedMarks, r.crossingExpected);
    std::string s = buf;
    if (r.pass()) {
        s += " pass";
    } else {
        s += " fail:";
        for (const auto& f : r.failures) s += " " + f;
    }
    for (const auto& e : r.examples) s += "\n  missing " + e;
    return s;
}

}  // namespace mg::roll
