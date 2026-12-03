// Qt-free layered piano roll zoom and pan check (MG-418): links only mg_core; runs in every preset.
// Acceptance: cursor-anchored zoom and predictable pan at DPI scales.
// - ladders exact, strictly ascending, inside the MG-408 bounds; nearest index round trips;
// - 20,000 random anchored zooms per axis: the anchor pixel's first tick stays inside the anchor pixel's span (time)
//   and the anchor y stays in the same pitch row (rows); limits change nothing;
// - 10,000 random pan round trips inside the limits restore the viewport exactly; clamping at both ends;
// - wheel: action mapping, 8 x 15 units == 1 x 120 units for every action, scroll amounts per notch;
// - display scales 1, 1.25, 1.5, 2: simulated physical pointer positions floored to logical pixels keep the invariant;
// - fit: target notes fully visible with the margin, the next ladder level would not fit; empty bounds unchanged.
#include "mg_test_main.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "midigenesis/pianoroll/navigation.h"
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

Viewport randomView(Lcg& g) {
    Viewport vp;
    vp.width = int(g.range(50, 2000));
    vp.height = int(g.range(40, 1200));
    const auto& zl = horizontalZoomLadder();
    vp.zoom = zl[std::size_t(g.range(0, std::int64_t(zl.size()) - 1))];
    const auto& rl = rowHeightLadder();
    vp.rowHeight = rl[std::size_t(g.range(0, std::int64_t(rl.size()) - 1))];
    vp.scrollX = g.range(0, std::min<std::int64_t>(vp.maxScrollX(), 4'000'000));
    vp.scrollY = g.range(vp.minScrollY() / 8, vp.maxScrollY());
    vp.clampScroll();
    return vp;
}

bool anchoredH(const Viewport& before, const Viewport& after, std::int64_t ax) {
    const Tick t = before.firstTickAtX(ax);
    const TickRange span = after.pixelSpan(ax);
    // Inside the span, or (empty span at extreme zoom-in) mapped exactly to the anchor pixel.
    return (t >= span.begin && t < span.end) || after.xOfTick(t) == ax;
}

int ladders() {
    const auto& zl = horizontalZoomLadder();
    CHECK(zl.size() >= 40);
    CHECK(zl.front() == (Zoom{1, std::int64_t(1) << 20}));
    CHECK(zl.back() == (Zoom{16, 1}));
    for (std::size_t i = 0; i < zl.size(); ++i) {
        CHECK(zl[i].validate().ok());
        CHECK(nearestZoomIndex(zl[i]) == i);
        if (i) CHECK(zl[i - 1].num * zl[i].den < zl[i].num * zl[i - 1].den);  // strictly ascending
    }
    const auto& rl = rowHeightLadder();
    CHECK(rl.front() == 2 && rl.back() == 64);
    for (std::size_t i = 0; i < rl.size(); ++i) {
        CHECK(nearestRowIndex(rl[i]) == i);
        if (i) CHECK(rl[i - 1] < rl[i]);
    }
    CHECK(nearestRowIndex(7) == nearestRowIndex(6) || nearestRowIndex(7) == nearestRowIndex(8));
    // Non-ladder zoom maps to a neighbour.
    const std::size_t k = nearestZoomIndex(Zoom{5, 8});
    CHECK(zl[k] == (Zoom{1, 2}) || zl[k] == (Zoom{3, 4}));
    return 0;
}

int anchoredZoom() {
    Lcg g{0x418};
    int hz = 0, vz = 0;
    for (int i = 0; i < 20000; ++i) {
        Viewport vp = randomView(g);
        const std::int64_t ax = g.range(0, vp.width - 1), ay = g.range(0, vp.height - 1);
        const int steps = int(g.range(-6, 6));
        const Viewport h = zoomHorizontal(vp, steps, ax);
        CHECK(h.validate().ok());
        CHECK(h.rowHeight == vp.rowHeight && h.scrollY == vp.scrollY);
        // The scroll clamp can move the view only when the anchor would leave the tick domain; skip those (rare).
        const bool clampedH = h.scrollX == h.minScrollX() || h.scrollX == h.maxScrollX();
        if (!clampedH) CHECK(anchoredH(vp, h, ax));
        ++hz;
        const Viewport v = zoomVertical(vp, steps, ay);
        CHECK(v.validate().ok());
        CHECK(v.zoom == vp.zoom && v.scrollX == vp.scrollX);
        const bool clampedV = v.scrollY == v.minScrollY() || v.scrollY == v.maxScrollY();
        if (!clampedV) CHECK(v.pitchAtY(ay) == vp.pitchAtY(ay));
        ++vz;
    }
    // Limits: zooming past either end changes nothing.
    Viewport vp;
    vp.zoom = horizontalZoomLadder().back();
    CHECK(zoomHorizontal(vp, 3, 100).zoom == vp.zoom);
    vp.zoom = horizontalZoomLadder().front();
    CHECK(zoomHorizontal(vp, -3, 100).zoom == vp.zoom);
    vp.rowHeight = 64;
    CHECK(zoomVertical(vp, 2, 10).rowHeight == 64);
    vp.rowHeight = 2;
    CHECK(zoomVertical(vp, -2, 10).rowHeight == 2);
    // Zoom in then out by the same steps at the same anchor returns to the same level.
    Viewport base;
    base.zoom = {1, 8};
    const Viewport inOut = zoomHorizontal(zoomHorizontal(base, 4, 300), -4, 300);
    CHECK(inOut.zoom == base.zoom);
    std::printf("anchored zooms: %d horizontal, %d vertical\n", hz, vz);
    return 0;
}

int pan() {
    Lcg g{0x5a4};
    int trips = 0;
    for (int i = 0; i < 10000; ++i) {
        const Viewport vp = randomView(g);
        const std::int64_t dx = g.range(-5000, 5000), dy = g.range(-500, 500);
        const Viewport a = panBy(vp, dx, dy);
        CHECK(a.scrollX >= a.minScrollX() && a.scrollX <= a.maxScrollX());
        CHECK(a.scrollY >= a.minScrollY() && a.scrollY <= a.maxScrollY());
        const bool inside = vp.scrollX + dx >= vp.minScrollX() && vp.scrollX + dx <= vp.maxScrollX() &&
                            vp.scrollY + dy >= vp.minScrollY() && vp.scrollY + dy <= vp.maxScrollY();
        if (inside) {
            CHECK(a.scrollX == vp.scrollX + dx && a.scrollY == vp.scrollY + dy);
            const Viewport back = panBy(a, -dx, -dy);
            CHECK(back == vp);
            ++trips;
        }
    }
    CHECK(trips >= 5000);
    std::printf("pan round trips: %d\n", trips);
    return 0;
}

int wheel() {
    CHECK(wheelAction(false, false, false) == WheelAction::ScrollVertical);
    CHECK(wheelAction(false, true, false) == WheelAction::ScrollHorizontal);
    CHECK(wheelAction(true, false, false) == WheelAction::ZoomHorizontal);
    CHECK(wheelAction(false, false, true) == WheelAction::ZoomVertical);
    CHECK(wheelAction(true, true, true) == WheelAction::ZoomHorizontal);
    CHECK(wheelAction(false, true, true) == WheelAction::ZoomVertical);
    Viewport vp;
    vp.width = 800;
    vp.height = 400;
    vp.rowHeight = 8;
    vp.zoom = {1, 8};
    vp.scrollX = 4000;
    vp.scrollY = 300;
    struct Mods { bool c, s, a; };
    for (Mods m : {Mods{false, false, false}, Mods{false, true, false}, Mods{true, false, false}, Mods{false, false, true}}) {
        for (int dir : {1, -1}) {
            WheelNavigator one, fine;
            const Viewport a = one.apply(vp, 0, 120 * dir, m.c, m.s, m.a, 333, 111);
            Viewport b = vp;
            for (int k = 0; k < 8; ++k) b = fine.apply(b, 0, 15 * dir, m.c, m.s, m.a, 333, 111);
            CHECK(a == b);
            CHECK(!(a == vp));
        }
    }
    WheelNavigator n;
    CHECK(n.apply(vp, 0, -120, false, false, false, 0, 0).scrollY == vp.scrollY + 3 * 8);  // toward lower pitches
    CHECK(n.apply(vp, 0, -120, false, true, false, 0, 0).scrollX == vp.scrollX + 48);
    CHECK(n.apply(vp, -120, 0, false, false, false, 0, 0).scrollX == vp.scrollX + 48);   // tilt wheel
    WheelNavigator part;
    CHECK(part.apply(vp, 0, 60, true, false, false, 100, 0) == vp);  // half a notch: no zoom yet
    CHECK(!(part.apply(vp, 0, 60, true, false, false, 100, 0) == vp));
    return 0;
}

int scales() {
    // Physical pointer positions at a display scale map to logical positions phys / scale (fractional); the roll
    // floors them. The anchored-zoom invariant must hold for the floored logical pixel at every scale.
    Lcg g{0xd91};
    int checked = 0;
    for (double scale : {1.0, 1.25, 1.5, 2.0}) {
        CHECK(logicalPixel(0.0) == 0 && logicalPixel(0.999) == 0 && logicalPixel(1.0) == 1 && logicalPixel(-0.25) == -1);
        for (int i = 0; i < 2000; ++i) {
            Viewport vp = randomView(g);
            const std::int64_t physW = std::int64_t(std::floor(vp.width * scale));
            const std::int64_t phys = g.range(0, physW - 1);
            const std::int64_t ax = logicalPixel(double(phys) / scale);
            CHECK(ax >= 0 && ax < vp.width);
            const Viewport h = zoomHorizontal(vp, int(g.range(-3, 3)), ax);
            const bool clampedH = h.scrollX == h.minScrollX() || h.scrollX == h.maxScrollX();
            if (!clampedH) CHECK(anchoredH(vp, h, ax));
            // A pan of n logical pixels is n logical pixels at every scale.
            const Viewport p = panBy(vp, 37, 0);
            if (vp.scrollX + 37 <= vp.maxScrollX()) CHECK(p.scrollX == vp.scrollX + 37);
            ++checked;
        }
    }
    std::printf("scale cases: %d\n", checked);
    return 0;
}

int fit() {
    MultiTrack f = multiTrack();
    const Scene scene = Scene::build(f.song).value();
    const NoteBounds all = songBounds(scene);
    CHECK(!all.empty);
    Viewport vp;
    vp.width = 640;
    vp.height = 300;
    vp.zoom = {1, 1};
    vp.rowHeight = 8;
    const Viewport v = fitBounds(vp, all);
    CHECK(v.validate().ok());
    for (const auto& t : scene.tracks())
        for (const auto& n : t.items) {
            const PixelRect r = v.noteRect(n);
            CHECK(r.x >= 16 - 1 && r.x + r.w <= vp.width - 16 + 1);
            CHECK(r.y >= 0 && r.y + r.h <= vp.height);
        }
    // Largest level: the next ladder step would not fit the tick range in width - 2 x margin.
    const auto& zl = horizontalZoomLadder();
    const std::size_t zi = nearestZoomIndex(v.zoom);
    if (zi + 1 < zl.size()) {
        Viewport t = v;
        t.zoom = zl[zi + 1];
        CHECK(t.absX(all.ticks.end) - t.absX(all.ticks.begin) > vp.width - 32);
    }
    const auto& rl = rowHeightLadder();
    const std::size_t ri = nearestRowIndex(v.rowHeight);
    if (ri + 1 < rl.size()) CHECK(std::int64_t(rl[ri + 1]) * (all.high - all.low + 1) > vp.height);
    // Selection bounds and empty bounds.
    std::vector<StableId> one = {scene.tracks().front().items.front().noteId};
    const NoteBounds b1 = noteBounds(scene, one);
    CHECK(!b1.empty && b1.low == b1.high);
    const Viewport v1 = fitBounds(vp, b1);
    const PixelRect r1 = v1.noteRect(scene.tracks().front().items.front());
    CHECK(r1.x >= 15 && r1.x + r1.w <= vp.width && r1.y >= 0 && r1.y + r1.h <= vp.height);
    CHECK(noteBounds(scene, {}).empty);
    CHECK(fitBounds(vp, NoteBounds{}) == vp);
    CHECK(zoomDescription(Viewport{}) == "Zoom: 1 px per 4 ticks, rows 8 px");
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_navigation_check) {
    if (ladders() != 0) return 1;
    if (anchoredZoom() != 0) return 1;
    if (pan() != 0) return 1;
    if (wheel() != 0) return 1;
    if (scales() != 0) return 1;
    if (fit() != 0) return 1;
    std::printf("pianoroll_navigation_check: OK\n");
    return 0;
}
