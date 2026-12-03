// Qt-free timeline navigation check (MG-436): links only mg_core and runs in every preset incl. core-only.
// A 160-bar 4/4 song and a 160-bar 100,000-note large fixture with 4/4, 3/4 and 7/8 regions: fit song/section/range
// at widths 200..16384, anchored factor-2 zoom for 40 steps each way inside the MG-408 bounds, scroll clamps, overview
// window exactness and click-to-centre, one shared playhead mapped by two viewports, follow paging, and the full draw
// list (overview strip, playhead, bounded density bars). Timings are printed as measurements only.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/markers.h"
#include "midigenesis/timeline/navigation.h"
#include "midigenesis/timeline/render.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::tl;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

using Clock = std::chrono::steady_clock;
double ms(Clock::time_point a, Clock::time_point b) { return std::chrono::duration<double, std::milli>(b - a).count(); }

Composition song160(bool large) {
    Composition c;
    c.title = large ? "Large fixture" : "160 bars";
    if (large) {
        c.timeMap.setMeter(64, 3, 4);
        c.timeMap.setMeter(112, 7, 8);
    }
    const char* kinds[] = {"intro", "build", "theme", "break", "climax", "outro"};
    for (int i = 0; i < 20; ++i) c.sections.push_back(Section{"S" + std::to_string(i), kinds[i % 6], i * 8, 8, 0.5, 0.5, false});
    const Tick end = c.timeMap.barToTick(160);
    Lcg r{large ? 99u : 7u};
    const int tracks = large ? 20 : 4, notes = large ? 5000 : 200;
    StableId id = 1;
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = 500 + StableId(t);
        tr.name = "T" + std::to_string(t);
        for (int i = 0; i < notes; ++i) {
            Note n;
            n.id = id++;
            n.start = r.range(0, end - 1000);
            n.duration = r.range(20, 960);
            n.pitch = int(r.range(28, 100));
            tr.notes.push_back(n);
        }
        tr.sortEvents();
        c.tracks.push_back(tr);
    }
    c.nextId = id;
    return c;
}

int fits(const Composition& c, const Timeline& tl) {
    const Tick end = c.timeMap.barToTick(160);
    CHECK(tl.endTick() == end && navEnd(tl) == end);
    for (int w : {200, 333, 800, 1920, 4096, 16384}) {
        roll::Viewport vp;
        vp.width = w;
        auto f = fitSong(vp, tl);
        CHECK(f.fits);
        CHECK(f.vp.zoom.validate().ok());
        CHECK(f.vp.xOfTick(0) == kNavMargin);
        CHECK(f.vp.xOfTick(end) <= w - kNavMargin);
        CHECK(f.vp.xOfTick(end) >= w - kNavMargin - 1);  // fills the usable width (exact rational zoom)
        for (int b = 1; b <= 160; ++b) CHECK(f.vp.xOfTick(c.timeMap.barToTick(b)) >= f.vp.xOfTick(c.timeMap.barToTick(b - 1)));
        for (std::size_t s : {std::size_t(0), std::size_t(9), std::size_t(19)}) {
            auto fs = fitSection(vp, tl, s);
            CHECK(fs.fits);
            CHECK(fs.vp.xOfTick(tl.sections()[s].begin) == kNavMargin);
            CHECK(fs.vp.xOfTick(tl.sections()[s].end) <= w - kNavMargin && fs.vp.xOfTick(tl.sections()[s].end) >= w - kNavMargin - 1);
        }
        auto fr = fitRange(vp, 1234, 1235);  // one tick: zoom clamps to the bound, still exact and valid
        CHECK(fr.vp.zoom.validate().ok() && fr.vp.xOfTick(1234) == kNavMargin);
    }
    // a span too long for the smallest zoom reports that it does not fit
    bool ok = true;
    const roll::Zoom z = fitZoom(roll::kMaxTick, 200, &ok);
    CHECK(!ok && z.validate().ok());
    CHECK(fitZoom(0, 100).validate().ok());
    return 0;
}

int zooms(const Timeline& tl) {
    roll::Viewport vp;
    vp.width = 1000;
    vp = fitSong(vp, tl).vp;
    for (std::int64_t anchor : {std::int64_t(100), std::int64_t(500), std::int64_t(900)}) {  // anchors over the song
        roll::Viewport v = vp;
        int limitsIn = 0, limitsOut = 0;
        for (int i = 0; i < 40; ++i) {
            const Tick t = v.firstTickAtX(anchor);
            auto z = zoomStep(v, +1, anchor);
            CHECK(z.vp.zoom.validate().ok() && z.vp.validate().ok());
            if (z.atLimit) { ++limitsIn; CHECK(z.vp.zoom == v.zoom); }
            else CHECK(z.vp.xOfTick(t) == anchor);
            v = z.vp;
        }
        for (int i = 0; i < 80; ++i) {
            const Tick t = v.firstTickAtX(anchor);
            auto z = zoomStep(v, -1, anchor);
            CHECK(z.vp.zoom.validate().ok() && z.vp.validate().ok());
            if (z.atLimit) { ++limitsOut; CHECK(z.vp.zoom == v.zoom); }
            else CHECK(z.vp.xOfTick(t) == anchor);
            v = z.vp;
        }
        CHECK(limitsIn > 0 && limitsOut > 0);  // both bounds reached and refused cleanly
    }
    // two steps at once equal two single steps
    auto a = zoomStep(zoomStep(vp, 1, 300).vp, 1, 300).vp;
    auto b = zoomStep(vp, 2, 300).vp;
    CHECK(a.zoom == b.zoom && a.scrollX == b.scrollX);
    return 0;
}

int scrolls(const Timeline& tl) {
    roll::Viewport vp;
    vp.width = 640;
    vp.zoom = {1, 8};
    const auto [lo, hi] = scrollExtent(vp, tl);
    CHECK(lo == -kNavMargin && hi == vp.absX(navEnd(tl)) - 640 + kNavMargin);
    CHECK(scrollBy(vp, tl, -1'000'000).scrollX == lo);
    CHECK(scrollBy(vp, tl, 1'000'000'000).scrollX == hi);
    roll::Viewport mid = vp;
    mid.scrollX = 1000;
    CHECK(scrollBy(mid, tl, 37).scrollX == 1037);
    CHECK(clampToSong(mid, tl).scrollX == 1000);
    roll::Viewport wide = vp;
    wide.zoom = {1, 100000};  // whole song narrower than the view: extent collapses to the left margin
    CHECK(scrollExtent(wide, tl).second == -kNavMargin);
    return 0;
}

int overviews(const Timeline& tl) {
    for (int w : {120, 300, 777}) {
        for (std::int64_t den : {std::int64_t(2), std::int64_t(16), std::int64_t(200)}) {
            for (std::int64_t sx : {std::int64_t(-8), std::int64_t(0), std::int64_t(4000), std::int64_t(20000)}) {
                roll::Viewport main;
                main.width = 640;
                main.zoom = {1, den};
                main.scrollX = sx;
                main = clampToSong(main, tl);
                const Overview ov = overview(tl, main, w, 14);
                CHECK(ov.width == w && ov.height == 14 && ov.strip.width == w);
                CHECK(ov.strip.xOfTick(0) == kStripMargin);
                CHECK(ov.strip.xOfTick(navEnd(tl)) <= w - kStripMargin);
                const Tick vb = std::max<Tick>(0, main.firstTickAtX(0));
                const Tick ve = std::min<Tick>(navEnd(tl), main.firstTickAtX(main.width));
                CHECK(ov.window.x == ov.strip.xOfTick(vb));
                CHECK(ov.window.w == std::max<std::int64_t>(2, ov.strip.xOfTick(ve) - ov.window.x));
                CHECK(ov.window.y == 0 && ov.window.h == 14);
                // clicking any strip column centres the main view on that column's tick (unless clamped at the ends)
                for (std::int64_t x = 0; x < w; x += 13) {
                    const roll::Viewport j = overviewJump(ov, main, tl, x);
                    const Tick t = std::clamp<Tick>(ov.strip.firstTickAtX(x), 0, navEnd(tl));
                    const auto [lo, hi] = scrollExtent(j, tl);
                    if (j.scrollX != lo && j.scrollX != hi) CHECK(j.xOfTick(t) == main.width / 2);
                    CHECK(j.scrollX >= lo && j.scrollX <= hi && j.zoom == main.zoom);
                }
            }
        }
    }
    return 0;
}

int playheads(const Timeline& tl) {
    SharedPlayhead ph;
    int a = 0, b = 0;
    ph.subscribe([&](const SharedPlayhead&) { ++a; });
    const auto tb = ph.subscribe([&](const SharedPlayhead&) { ++b; });
    roll::Viewport v1, v2;
    v1.width = 800;
    v1.zoom = {1, 16};
    v2.width = 300;
    v2.zoom = {3, 7};
    v2.scrollX = 2000;
    for (Tick t : {Tick(0), Tick(479), Tick(5000), Tick(60000), Tick(232319)}) {
        const int a0 = a;
        CHECK(ph.setTick(t) || t == 0);
        CHECK(a - a0 == (t == 0 ? 0 : 1));
        for (const auto* v : {&v1, &v2}) {
            const auto x = playheadX(*v, ph.tick());
            const std::int64_t want = v->xOfTick(t);
            if (want >= 0 && want < v->width) CHECK(x && *x == want);
            else CHECK(!x);
        }
    }
    CHECK(!ph.setTick(232319));  // no-op: silent
    CHECK(ph.setTick(-50) && ph.tick() == 0);
    CHECK(ph.setFollow(false) && !ph.follow() && !ph.setFollow(false));
    ph.unsubscribe(tb);
    const int b0 = b;
    ph.setTick(10);
    CHECK(b == b0);
    // follow pages only when the playhead leaves the view, to width / 10
    roll::Viewport f = v1;
    f.scrollX = 0;
    const Tick inside = f.firstTickAtX(400);
    CHECK(followPlayhead(f, tl, inside).scrollX == f.scrollX);
    const Tick outside = f.firstTickAtX(900);
    const roll::Viewport p = followPlayhead(f, tl, outside);
    CHECK(p.xOfTick(outside) == f.width / 10);
    const roll::Viewport back = followPlayhead(p, tl, 0);
    CHECK(back.scrollX == -kNavMargin);  // clamped to the song start
    return 0;
}

int drawLarge(const Composition& c, const Timeline& tl0) {
    (void)tl0;
    const std::string before = toJson(c).dump();
    auto t0 = Clock::now();
    auto tl = Timeline::build(c).take();
    auto t1 = Clock::now();
    auto ms0 = buildMarkers(tl).take();
    auto sc = roll::Scene::build(c).take();
    auto t2 = Clock::now();
    TimelineLayout l;
    l.width = 1920;
    l.height = 14 + 22 + 28 * 20;
    l.minimapHeight = 14;
    roll::Viewport vp;
    vp.width = l.canvasWidth();
    vp = fitSong(vp, tl).vp;
    TimelineFrame f;
    f.timeline = &tl;
    f.markers = &ms0;
    f.scene = &sc;
    f.playhead = c.timeMap.barToTick(100);
    const auto th = timelineTheme(roll::TrackPalette::builtin(), roll::Theme::Dark);
    auto t3 = Clock::now();
    const auto fit = buildTimelineDrawList(f, l, vp, th);
    auto t4 = Clock::now();
    roll::Viewport deep = zoomStep(vp, 8, 900).vp;
    const auto zoomed = buildTimelineDrawList(f, l, deep, th);
    auto t5 = Clock::now();
    for (const auto* dl : {&fit, &zoomed}) {
        std::size_t bars = 0, strip = 0, playhead = 0;
        for (const auto& b : dl->batches) {
            if (b.layer == roll::DrawLayer::Overlay) {
                for (const auto& r : b.rects) {
                    if (r.w == 1 && r.y == l.markerRowY() && r.h > l.markerRowHeight) ++playhead;
                    else ++bars;
                }
            }
            if (b.layer == roll::DrawLayer::Grid)
                for (const auto& r : b.rects) if (r.y >= 0 && r.y + r.h <= l.minimapHeight && r.h > 1) ++strip;
        }
        CHECK(bars <= std::size_t(l.canvasWidth()) * 20);  // at most one bar per column per lane
        CHECK(strip == tl.sections().size());               // every section in the overview strip
        CHECK(playhead <= 1);
    }
    std::size_t ph = 0;
    for (const auto& b : fit.batches)
        if (b.layer == roll::DrawLayer::Overlay)
            for (const auto& r : b.rects)
                if (r.w == 1 && r.y == l.markerRowY() && r.h > l.markerRowHeight && r.x == vp.xOfTick(*f.playhead) + l.headerWidth) ++ph;
    CHECK(ph == 1);
    CHECK(toJson(c).dump() == before);
    std::printf("large fixture (160 bars, mixed meters, %zu notes, 20 lanes): timeline %.1f ms, markers+scene %.1f ms, "
                "draw list fit %.1f ms (%zu commands), deep zoom %.1f ms (%zu commands) [measurements only]\n",
                tl.noteCount(), ms(t0, t1), ms(t1, t2), ms(t3, t4), fit.commandCount(), ms(t4, t5), zoomed.commandCount());
    return 0;
}

}  // namespace

MG_TEST_MAIN(timeline_navigation_check) {
    const Composition plain = song160(false);
    const auto tp = Timeline::build(plain).take();
    const Composition large = song160(true);
    const auto tl = Timeline::build(large).take();
    CHECK(tl.noteCount() == 100'000);
    if (fits(plain, tp) || fits(large, tl)) return 1;
    if (zooms(tl)) return 1;
    if (scrolls(tl)) return 1;
    if (overviews(tl)) return 1;
    if (playheads(tl)) return 1;
    if (drawLarge(large, tl)) return 1;
    // empty song: one default bar, still valid
    Composition e;
    auto te = Timeline::build(e).take();
    CHECK(navEnd(te) == e.timeMap.ticksPerBar(0));
    roll::Viewport v;
    CHECK(fitSong(v, te).vp.zoom.validate().ok());
    std::printf("timeline_navigation_check: OK\n");
    return 0;
}
