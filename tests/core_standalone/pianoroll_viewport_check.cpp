// Qt-free viewport coordinate check (MG-408): links only mg_core and runs in every preset incl. core-only.
// Exact integer mapping against an independent quotient/remainder oracle, pixel spans and inverse round trips over
// many zooms, scrolls and long-song positions near 2^40, vertical rows, anchored zoom (incl. exact restoration),
// variable-meter grid lines, thinning/omission bounds, bar-index overflow guard, validation errors, saturation and
// scene domain rejection.
#include "mg_test_main.h"
#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/grid.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

// Independent oracle: floor(t * num / den) by quotient/remainder decomposition (never forms t * num).
std::int64_t oracleAbsX(std::int64_t t, std::int64_t num, std::int64_t den) {
    const std::int64_t m = t < 0 ? -t : t;
    const std::int64_t q = m / den, r = m % den;
    const std::int64_t whole = q * num;
    const std::int64_t rn = r * num;
    if (t >= 0) return whole + rn / den;
    return -(whole + (rn + den - 1) / den);
}

std::vector<Zoom> zooms() {
    std::vector<Zoom> z;
    for (std::int64_t n : {1, 2, 3, 5, 7, 16, 255, 65536})
        for (std::int64_t d : {std::int64_t(1), std::int64_t(2), std::int64_t(3), std::int64_t(4), std::int64_t(7), std::int64_t(480),
                               std::int64_t(1920), std::int64_t(99991), kMaxZoomDen})
            z.push_back({n, d});
    return z;
}

int checkRoundTrips() {
    Lcg g{408};
    std::size_t tickTrips = 0, pixelTrips = 0;
    const auto zs = zooms();
    CHECK(zs.size() >= 40);
    for (const Zoom& z : zs) {
        CHECK(z.validate().ok());
        for (int s = 0; s < 20; ++s) {
            Viewport vp;
            vp.width = 1600;
            vp.zoom = z;
            if (s == 0) vp.scrollX = vp.minScrollX();
            else if (s == 1) vp.scrollX = vp.maxScrollX() - vp.width;
            else if (s == 2) vp.scrollX = 0;
            else vp.scrollX = g.range(vp.minScrollX(), vp.maxScrollX());
            CHECK(vp.validate().ok());
            for (int i = 0; i < 2000; ++i) {
                Tick t;
                if (i % 4 == 0) t = g.range(0, 10'000);
                else if (i % 4 == 1) t = g.range(kMaxTick - 10'000, kMaxTick);
                else t = g.range(0, kMaxTick);
                const std::int64_t x = vp.xOfTick(t);
                CHECK(x == oracleAbsX(t, z.num, z.den) - vp.scrollX);
                const TickRange sp = vp.pixelSpan(x);
                CHECK(sp.begin <= t && t < sp.end);
                CHECK(vp.xOfTick(sp.begin) == x);
                if (z.num >= z.den) CHECK(vp.tickAtX(x) == t);
                CHECK(vp.tickAtX(x) >= t);
                ++tickTrips;
            }
            for (int i = 0; i < 200; ++i) {
                const std::int64_t x = g.range(-100, 2000);
                const TickRange sp = vp.pixelSpan(x);
                if (sp.begin < 0 || sp.end > kMaxTick) continue;  // outside the tick domain
                if (!sp.empty()) {
                    CHECK(vp.xOfTick(sp.begin) == x && vp.xOfTick(sp.end - 1) == x);
                    CHECK(vp.tickAtX(x) == sp.end - 1);
                } else {
                    CHECK(vp.xOfTick(sp.begin) > x);
                }
                if (sp.begin > 0) CHECK(vp.xOfTick(sp.begin - 1) < x);
                CHECK(vp.xOfTick(sp.end) > x);
                ++pixelTrips;
            }
        }
    }
    // Vertical rows.
    std::size_t rows = 0;
    for (int rh : {1, 2, 5, 8, 13, 64, 256}) {
        for (std::int64_t sy : {std::int64_t(-300), std::int64_t(0), std::int64_t(77), std::int64_t(rh) * 60}) {
            Viewport vp;
            vp.rowHeight = rh;
            vp.scrollY = sy;
            CHECK(vp.validate().ok());
            for (int p = 0; p <= 127; ++p) {
                CHECK(vp.pitchAtY(vp.yOfPitch(p)) == p);
                CHECK(vp.pitchAtY(vp.yOfPitch(p) + rh - 1) == p);
                ++rows;
            }
            for (std::int64_t y = -50; y < 600; ++y) {
                const int p = vp.pitchAtY(y);
                if (p < 0 || p > 127) continue;
                CHECK(vp.yOfPitch(p) <= y && y < vp.yOfPitch(p) + rh);
            }
        }
    }
    std::printf("round trips: OK (%zu tick, %zu pixel, %zu row checks over %zu zooms)\n", tickTrips, pixelTrips, rows, zs.size());
    return 0;
}

Zoom randomZoom(Lcg& g, int kind) {  // kind 0 any, 1 overview (num <= den), 2 detail (num >= den)
    for (;;) {
        Zoom z{g.range(1, kMaxZoomNum), g.range(1, kMaxZoomDen)};
        if (g.next() % 2) z = {g.range(1, 64), g.range(1, 64)};
        if (kind == 1 && z.num > z.den) continue;
        if (kind == 2 && z.num < z.den) continue;
        return z;
    }
}

int checkZoom() {
    Lcg g{2026};
    for (int i = 0; i < 1000; ++i) {
        Viewport vp;
        vp.width = 1200;
        vp.zoom = randomZoom(g, 0);
        vp.scrollX = g.range(0, std::max<std::int64_t>(0, vp.maxScrollX() - vp.width));
        const std::int64_t a = g.range(0, vp.width - 1);
        const Tick t = vp.firstTickAtX(a);
        const Viewport v2 = vp.zoomedAt(randomZoom(g, 0), a);
        CHECK(v2.validate().ok());
        const TickRange sp = v2.pixelSpan(a);
        CHECK(sp.begin <= t && t < sp.end);
        CHECK(v2.width == vp.width && v2.scrollY == vp.scrollY);
    }
    for (int i = 0; i < 1000; ++i) {
        Viewport vp;
        vp.width = 1200;
        vp.zoom = randomZoom(g, 1);
        vp.scrollX = g.range(0, std::max<std::int64_t>(0, vp.maxScrollX() - vp.width));
        const std::int64_t a = g.range(0, vp.width - 1);
        const Viewport detail = vp.zoomedAt(randomZoom(g, 2), a);
        const Viewport back = detail.zoomedAt(vp.zoom, a);
        CHECK(back.scrollX == vp.scrollX);
        CHECK(back.zoom == vp.zoom);
    }
    std::puts("zoom: OK (1000 anchored zooms keep the anchor tick; 1000 overview->detail->overview restore scroll exactly)");
    return 0;
}

TimeMap variableMeter() {
    TimeMap tm(480);
    tm.setMeter(0, 4, 4);
    tm.setMeter(4, 3, 4);
    tm.setMeter(9, 7, 8);
    tm.setMeter(15, 5, 4);
    tm.setMeter(20, 6, 8);
    return tm;
}

int checkGrid() {
    const TimeMap tm = variableMeter();
    std::size_t barLines = 0;
    bool sawThinned = false, sawOmitted = false;
    const Zoom zs[] = {{3, 1}, {1, 1}, {1, 2}, {1, 4}, {1, 8}, {1, 16}, {1, 48}, {1, 240}, {1, 960}, {1, 3840}};
    for (const Zoom& z : zs) {
        for (std::int64_t sx : {std::int64_t(-40), std::int64_t(0), std::int64_t(333), std::int64_t(5000)}) {
            Viewport vp;
            vp.width = 1000;
            vp.zoom = z;
            vp.scrollX = sx;
            const GridLines gl = gridLines(vp, tm);
            CHECK(!gl.outOfRange);
            sawThinned |= gl.barsThinned;
            sawOmitted |= gl.beatsOmitted;
            std::size_t bars = 0, beats = 0;
            std::int64_t lastX = LLONG_MIN, lastBarX = LLONG_MIN;
            std::set<int> drawnBars;
            for (const auto& l : gl.lines) {
                CHECK(l.x >= 0 && l.x < vp.width);
                CHECK(l.x == vp.xOfTick(l.tick));
                CHECK(l.x >= lastX);
                lastX = l.x;
                if (l.kind == GridKind::Bar) {
                    ++bars;
                    CHECK(l.tick == tm.barToTick(l.bar));
                    const BarPosition bp = tm.tickToBar(l.tick);
                    CHECK(bp.bar == l.bar && bp.tickInBar == 0);
                    if (lastBarX != LLONG_MIN) CHECK(l.x - lastBarX >= 2);
                    lastBarX = l.x;
                    drawnBars.insert(l.bar);
                } else {
                    ++beats;
                    const Tick bt = tm.barToTick(l.bar);
                    CHECK(l.tick > bt && l.tick < bt + tm.ticksPerBar(l.bar));
                    CHECK((l.tick - bt) % tm.ticksPerBeat(l.bar) == 0);
                    CHECK(vp.absX(bt + tm.ticksPerBeat(l.bar)) - vp.absX(bt) >= 6);
                }
            }
            CHECK(bars <= std::size_t(vp.width) + 2 && beats <= std::size_t(vp.width));
            if (!gl.barsThinned) {  // completeness: every bar starting inside the viewport is drawn
                const Tick t0 = std::max<Tick>(0, vp.firstTickAtX(0)), t1 = vp.firstTickAtX(vp.width);
                for (int b = tm.tickToBar(t0).bar; tm.barToTick(b) < t1; ++b)
                    if (vp.xOfTick(tm.barToTick(b)) >= 0) CHECK(drawnBars.count(b) == 1);
            }
            barLines += bars;
        }
    }
    CHECK(sawThinned && sawOmitted);
    // Bar index overflow guard: 1/64 bars (30 ticks) near 2^40 would exceed INT_MAX.
    TimeMap tiny(480);
    tiny.setMeter(0, 1, 64);
    Viewport far;
    far.zoom = {1, 1};
    far.scrollX = far.maxScrollX() - far.width;
    const GridLines gf = gridLines(far, tiny);
    CHECK(gf.outOfRange && gf.lines.empty());
    // A 4/4 song keeps exact bar lines near 2^40 (bar index about 5.7e8 fits an int).
    TimeMap common(480);
    Viewport farBars;
    farBars.zoom = {1, 64};
    farBars.scrollX = farBars.maxScrollX() - farBars.width;
    const GridLines gc = gridLines(farBars, common);
    CHECK(!gc.outOfRange && !gc.lines.empty());
    for (const auto& l : gc.lines)
        if (l.kind == GridKind::Bar) CHECK(l.tick == common.barToTick(l.bar) && l.x == farBars.xOfTick(l.tick) && l.bar > 500'000'000);
    // The draw list uses exactly these grid lines.
    Composition c;
    auto s = Scene::build(c);
    CHECK(s.ok());
    Viewport vp;
    vp.width = 900;
    vp.zoom = {1, 8};
    RenderTheme th;
    DrawList dl = buildDrawList(s.value(), LayerOrder::fromScene(s.value()), vp, th, &tm);
    std::vector<std::int64_t> fromList, fromGrid;
    for (const auto& b : dl.batches)
        if (b.layer == DrawLayer::Grid)
            for (const auto& l : b.lines) fromList.push_back(l.x1);
    for (const auto& l : gridLines(vp, tm).lines) fromGrid.push_back(l.x);
    std::sort(fromList.begin(), fromList.end());
    std::sort(fromGrid.begin(), fromGrid.end());
    CHECK(!fromGrid.empty() && fromList == fromGrid);
    std::printf("grid: OK (%zu bar lines at exact bar starts over 5 meter changes and 10 zooms; thinning, omission and overflow guard)\n", barLines);
    return 0;
}

int checkBounds() {
    Viewport ok;
    CHECK(ok.validate().ok());
    struct Case { Viewport vp; const char* code; };
    std::vector<Case> cases;
    auto add = [&](auto mutate, const char* code) { Viewport v; mutate(v); cases.push_back({v, code}); };
    add([](Viewport& v) { v.width = -1; }, "pianoroll.viewport_size");
    add([](Viewport& v) { v.width = kMaxViewportExtent + 1; }, "pianoroll.viewport_size");
    add([](Viewport& v) { v.height = -5; }, "pianoroll.viewport_size");
    add([](Viewport& v) { v.height = kMaxViewportExtent + 1; }, "pianoroll.viewport_size");
    add([](Viewport& v) { v.rowHeight = 0; }, "pianoroll.row_height");
    add([](Viewport& v) { v.rowHeight = kMaxRowHeight + 1; }, "pianoroll.row_height");
    add([](Viewport& v) { v.zoom = {0, 1}; }, "pianoroll.zoom_out_of_range");
    add([](Viewport& v) { v.zoom = {1, 0}; }, "pianoroll.zoom_out_of_range");
    add([](Viewport& v) { v.zoom = {-3, 4}; }, "pianoroll.zoom_out_of_range");
    add([](Viewport& v) { v.zoom = {kMaxZoomNum + 1, 1}; }, "pianoroll.zoom_out_of_range");
    add([](Viewport& v) { v.zoom = {1, kMaxZoomDen + 1}; }, "pianoroll.zoom_out_of_range");
    add([](Viewport& v) { v.scrollX = v.minScrollX() - 1; }, "pianoroll.scroll_out_of_range");
    add([](Viewport& v) { v.scrollX = v.maxScrollX() + 1; }, "pianoroll.scroll_out_of_range");
    add([](Viewport& v) { v.scrollY = v.minScrollY() - 1; }, "pianoroll.scroll_out_of_range");
    add([](Viewport& v) { v.scrollY = v.maxScrollY() + 1; }, "pianoroll.scroll_out_of_range");
    for (const auto& c : cases) {
        const Status st = c.vp.validate();
        CHECK(!st.ok() && st.error().code == c.code);
    }
    // Clamping brings scroll into range.
    Viewport cl;
    cl.scrollX = LLONG_MAX / 4;
    cl.scrollY = -LLONG_MAX / 4;
    CHECK(!cl.validate().ok());
    cl.clampScroll();
    CHECK(cl.validate().ok() && cl.scrollX == cl.maxScrollX() && cl.scrollY == cl.minScrollY());
    // Saturation: positions outside the domain map like the domain edge; no overflow.
    Viewport vs;
    vs.zoom = {kMaxZoomNum, 1};
    CHECK(vs.absX(kMaxTick * 64) == vs.absX(kMaxTick));
    CHECK(vs.absX(-kMaxTick * 64) == vs.absX(-kMaxTick));
    CHECK(vs.absX(LLONG_MAX) == oracleAbsX(kMaxTick, kMaxZoomNum, 1));
    CHECK(vs.absX(LLONG_MIN + 1) == oracleAbsX(-kMaxTick, kMaxZoomNum, 1));
    // Scene rejects notes outside 0..2^40; a note ending exactly at 2^40 is kept.
    Composition c;
    Track t;
    t.id = c.allocateId();
    auto note = [&](Tick start, Tick dur) { Note n; n.id = c.allocateId(); n.start = start; n.duration = dur; n.pitch = 60; return n; };
    t.notes = {note(-10, 20), note(kMaxTick - 5, 10), note(kMaxTick - 10, 10), note(0, 10)};
    c.tracks.push_back(t);
    auto s = Scene::build(c);
    CHECK(s.ok() && s.value().rejected() == 2 && s.value().noteCount() == 2 && s.value().endTick() == kMaxTick);
    std::printf("bounds: OK (%zu invalid viewports refused with typed errors; clamp, saturation, scene domain)\n", cases.size());
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_viewport_check) {
    if (checkRoundTrips() || checkZoom() || checkGrid() || checkBounds()) return 1;
    std::puts("pianoroll_viewport_check: OK");
    return 0;
}
