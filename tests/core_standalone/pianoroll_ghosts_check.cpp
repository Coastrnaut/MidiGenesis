// Qt-free layered piano roll ghost-notes check (MG-412): links only mg_core and runs in every preset incl. core-only.
// Acceptance: ghosts never hit-test editable in focus mode. Random songs, layer settings (visibility, editable,
// track and note locks, active choice) and every 2nd pixel: focus hit tests return only active-layer candidates;
// inspection reports every visible candidate with context == (not active) and never an editable context candidate.
// Display: ghost outlines drawn in a pass after all ghost fills and before the active layer; optional dimming with a
// visibility floor; context cues identical with dimming on and off; dimmed overlaps blend to a distinct colour.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/pianoroll/scene.h"
#include "pianoroll_multitrack_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using namespace mg::roll::mtfx;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

int checkHitGuarantee() {
    Lcg g{412};
    long contextSeen = 0, activeSeen = 0, pixels = 0;
    for (int round = 0; round < 12; ++round) {
        Composition c;
        const int tracks = int(g.range(2, 6));
        for (int t = 0; t < tracks; ++t) fxTrack(c, "T" + std::to_string(t)).locked = g.range(0, 5) == 0;
        for (int i = 0; i < 600; ++i) {
            Note n = fxNote(c, g.range(0, 4 * 1920), g.range(30, 900), int(g.range(56, 72)));
            n.locked = g.range(0, 9) == 0;
            c.tracks[std::size_t(g.range(0, tracks - 1))].notes.push_back(n);
        }
        auto s = Scene::build(c);
        CHECK(s.ok());
        LayerOrder o = LayerOrder::fromScene(s.value());
        for (auto& l : o.layers) {
            l.visible = g.range(0, 4) != 0;
            l.editable = g.range(0, 3) != 0;
        }
        o.active = round % 4 == 3 ? 0 : o.layers[std::size_t(g.range(0, tracks - 1))].trackId;
        Viewport vp;
        vp.width = 240;
        vp.height = 136;
        vp.zoom = {1, 8};
        vp.scrollY = (127 - 73) * vp.rowHeight;
        const RenderTheme th = multiTrackTheme(MultiTrack{});
        const std::vector<DrawnNote> dn = drawnNotes(buildDrawList(s.value(), o, vp, th), s.value());
        const LayerView* act = o.active ? o.find(o.active) : nullptr;
        for (std::int64_t y = 0; y < vp.height; y += 2)
            for (std::int64_t x = 0; x < vp.width; x += 2) {
                ++pixels;
                const HitResult focus = hitTest(s.value(), o, vp, x, y, HitPolicy::ActiveTrackOnly);
                for (const auto& h : focus.candidates) {
                    CHECK(h.trackId == o.active && !h.context);  // focus: active layer only
                    CHECK(h.editable == (act->editable && !s->findNote(h.noteId)->locked));
                }
                const HitResult insp = hitTest(s.value(), o, vp, x, y, HitPolicy::Inspect);
                std::size_t covering = 0;
                for (const auto& d : dn) covering += d.contains(x, y);
                CHECK(insp.candidates.size() == covering);  // every visible note at the pixel
                bool sawContext = false;
                for (const auto& h : insp.candidates) {
                    CHECK(h.context == (h.trackId != o.active));
                    if (h.context) {
                        CHECK(!h.editable);  // ghosts are never editable
                        sawContext = true;
                        ++contextSeen;
                    } else {
                        CHECK(!sawContext);  // active candidates first
                        CHECK(h.editable == (act->editable && !s->findNote(h.noteId)->locked));
                        ++activeSeen;
                    }
                }
                if (insp.hit()) CHECK(insp.top == insp.candidates.front());
                const HitResult all = hitTest(s.value(), o, vp, x, y, HitPolicy::AllEditable);
                for (const auto& h : all.candidates) CHECK(h.context == (h.trackId != o.active));
            }
    }
    CHECK(contextSeen > 1000 && activeSeen > 1000);
    std::printf("hit guarantee: OK (%ld pixels, %ld context and %ld active inspection candidates, 0 editable ghosts)\n",
                pixels, contextSeen, activeSeen);
    return 0;
}

int checkOutlinePass() {
    const MultiTrack f = multiTrack();
    auto s = Scene::build(f.song);
    CHECK(s.ok());
    for (int variant = 0; variant < 2; ++variant) {
        Composition song = f.song;
        song.tracks[2].notes[0].locked = true;  // C's first ghost: dashed outline with the palette theme
        auto sc = Scene::build(song);
        CHECK(sc.ok());
        auto layers = TrackLayerModel::fromSong(song).value();
        CHECK(layers.setActive(f.b).ok());
        CHECK(layers.setVisible(f.d, false).ok());
        const RenderTheme th = variant == 0 ? multiTrackTheme(f) : makeRenderTheme(TrackPalette::builtin(), Theme::Light, &layers);
        const DrawList dl = buildDrawList(sc.value(), layers.renderOrder(), multiTrackView(), th);
        // Order: all Ghost batches, then all GhostEdge batches, then Active.
        int phase = 0;
        std::vector<RectCmd> fills, edges;
        bool sawDashed = false;
        for (const auto& b : dl.batches) {
            const DrawStyle& st = dl.styles[b.style];
            if (b.layer == DrawLayer::Ghost) {
                CHECK(phase <= 1);
                phase = 1;
                CHECK(st.outline == Outline::None);
                fills.insert(fills.end(), b.rects.begin(), b.rects.end());
            } else if (b.layer == DrawLayer::GhostEdge) {
                CHECK(phase >= 1 && phase <= 2);
                phase = 2;
                CHECK(st.fill.a == 0 && st.outline != Outline::None && st.stroke.a == 255);
                sawDashed = sawDashed || st.outline == Outline::Dashed;
                edges.insert(edges.end(), b.rects.begin(), b.rects.end());
            } else if (b.layer == DrawLayer::Active) {
                CHECK(phase == 2);
                phase = 3;
            }
        }
        CHECK(phase == 3);
        CHECK(!fills.empty() && fills == edges);  // one outline per ghost, same rectangle, note and order
        if (variant == 1) CHECK(sawDashed);
        // The MG-411 identity view is unchanged by the outline pass.
        CHECK(drawnNotes(dl, sc.value()).size() == fills.size() + song.tracks[1].notes.size());
    }
    std::puts("outline pass: OK");
    return 0;
}

int checkDimming() {
    const MultiTrack f = multiTrack();
    auto s = Scene::build(f.song);
    CHECK(s.ok());
    auto layers = TrackLayerModel::fromSong(f.song).value();
    CHECK(layers.setActive(f.b).ok());
    RenderTheme base = makeRenderTheme(TrackPalette::builtin(), Theme::Light, &layers);
    Viewport vp = multiTrackView();
    vp.rowHeight = 14;  // room for labels
    vp.zoom = {1, 2};
    vp.height = 240;
    vp.scrollY = (127 - 70) * 14;
    struct Seen { std::vector<std::uint8_t> ghostA, activeA; std::vector<Outline> edgeOutlines; std::vector<std::string> labels; };
    auto observe = [&](const RenderTheme& th) {
        Seen r;
        const DrawList dl = buildDrawList(s.value(), layers.renderOrder(), vp, th);
        for (const auto& b : dl.batches) {
            const DrawStyle& st = dl.styles[b.style];
            for (std::size_t i = 0; i < b.rects.size(); ++i) {
                if (b.layer == DrawLayer::Ghost) r.ghostA.push_back(st.fill.a);
                if (b.layer == DrawLayer::Active) r.activeA.push_back(st.fill.a);
                if (b.layer == DrawLayer::GhostEdge) r.edgeOutlines.push_back(st.outline);
            }
            for (const auto& t : b.texts) r.labels.push_back(t.text + "@" + std::to_string(t.x) + "," + std::to_string(t.y));
        }
        // Label batches are grouped by ink, which follows the displayed fill; compare the labels as a set.
        std::sort(r.labels.begin(), r.labels.end());
        return r;
    };
    RenderTheme on = base, off = base, low = base;
    on.dimGhosts = true;
    on.ghostAlpha = 96;
    off.dimGhosts = false;
    low.dimGhosts = true;
    low.ghostAlpha = 10;
    CHECK(effectiveGhostAlpha(on) == 96 && effectiveGhostAlpha(off) == 255 && effectiveGhostAlpha(low) == kGhostAlphaFloor);
    const Seen a = observe(on), b = observe(off), c = observe(low);
    CHECK(!a.ghostA.empty() && !a.activeA.empty() && !a.labels.empty());
    for (auto v : a.ghostA) CHECK(v == 96);
    for (auto v : b.ghostA) CHECK(v == 255);
    for (auto v : c.ghostA) CHECK(v == kGhostAlphaFloor);
    for (const Seen* x : {&a, &b, &c})
        for (auto v : x->activeA) CHECK(v == 255);
    // Context cues (outline styles, label text incl. bracketed context labels) identical in every setting.
    CHECK(a.edgeOutlines == b.edgeOutlines && a.edgeOutlines == c.edgeOutlines);
    CHECK(a.labels == b.labels && a.labels == c.labels);
    bool bracketed = false;
    for (const auto& l : a.labels) bracketed = bracketed || l.find('(') != std::string::npos;
    CHECK(bracketed);
    // Dimmed overlap of two different ghost colours differs from either alone (A over C region at pitch 60).
    const Rgba bg = base.background;
    Rgba ca = base.trackColor(f.a), cc = base.trackColor(f.c);
    ca.a = cc.a = effectiveGhostAlpha(on);
    const Rgba onlyA = blendOver(ca, bg), onlyC = blendOver(cc, bg), both = blendOver(cc, blendOver(ca, bg));
    CHECK(!(both == onlyA) && !(both == onlyC));
    std::puts("dimming: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_ghosts_check) {
    if (checkHitGuarantee() || checkOutlinePass() || checkDimming()) return 1;
    std::puts("pianoroll_ghosts_check: OK");
    return 0;
}
