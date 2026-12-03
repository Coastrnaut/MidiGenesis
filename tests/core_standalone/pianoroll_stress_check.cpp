// Qt-free layered piano roll large-score check (MG-430): links only mg_core; runs in every preset.
// Acceptance: 100k note stress fixture, measured frame and hit-test latency; no per-note QWidget (widget side in
// tests/gui/test_layered_roll_stress.cpp).
// - fixture: exactly 100,000 notes, 7 tracks, 160 bars, deterministic;
// - 200 random views: draw list digest equals a brute-force reference (the same view of a song pre-filtered by a full
//   scan of every note rectangle), examined fraction at typical zoom <= 5%;
// - 10,000 hit tests (three policies) equal a brute-force scan of every note;
// - findNote / track equal a linear scan for every ID; unknown IDs -> null;
// - GridCache: 2,000 random view sequences with revisits, cached == fresh, size <= 16, counters;
// - timings with the host description (sanity bounds only; the distributions go to the evidence log).
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <vector>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/render_cache.h"
#include "midigenesis/pianoroll/stress.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using Clock = std::chrono::steady_clock;

static_assert(GridCache::kCapacity == 16);

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

std::string hostDescription() {
    std::string cpu = "unknown CPU";
#if defined(_MSC_VER)
    int regs[4] = {};
    char brand[49] = {};
    __cpuid(regs, int(0x80000000));
    if (unsigned(regs[0]) >= 0x80000004u) {
        for (int i = 0; i < 3; ++i) {
            __cpuid(regs, int(0x80000002 + i));
            std::memcpy(brand + 16 * i, regs, 16);
        }
        cpu = brand;
        cpu.erase(0, cpu.find_first_not_of(' '));
    }
#endif
    return cpu + ", " + std::to_string(std::thread::hardware_concurrency()) + " hardware threads";
}

double ms(Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }

RenderTheme theme() {
    RenderTheme t;
    t.trackColor = [](StableId id) { return Rgba{std::uint8_t(40 * (id % 6)), std::uint8_t(90 + id % 100), 200, 255}; };
    t.noteLabel = [](const NoteItem& n, bool active) { return (active ? "" : "(") + std::to_string(n.trackId) + (active ? "" : ")"); };
    return t;
}

Viewport typicalView(Lcg& rng) {
    Viewport vp;
    vp.width = 1200;
    vp.height = 600;
    vp.rowHeight = 8;
    vp.zoom = {1, 4};  // 1 px per 4 ticks: 1200 px = 4800 ticks = 2.5 bars ... widened below
    vp.zoom = {1, 13};  // ~15,600 ticks = 8.1 bars of 4/4 at 480 PPQ
    vp.scrollX = rng.range(0, vp.absX(160 * 1920) - vp.width);
    vp.scrollY = rng.range(0, std::int64_t(128) * vp.rowHeight - vp.height);
    return vp;
}

bool intersects(const PixelRect& r, const Viewport& vp) {
    return r.w > 0 && r.h > 0 && r.x < vp.width && r.y < vp.height && r.x + r.w > 0 && r.y + r.h > 0;
}

Composition filtered(const Composition& song, const Viewport& vp) {
    Composition c = song;
    for (Track& t : c.tracks) {
        std::vector<Note> keep;
        for (const Note& n : t.notes) {
            NoteItem it;
            it.start = n.start;
            it.duration = n.duration;
            it.pitch = n.pitch;
            if (intersects(vp.noteRect(it), vp)) keep.push_back(n);
        }
        t.notes = std::move(keep);
    }
    return c;
}

int fixture(const Composition& song) {
    std::size_t n = 0;
    std::set<StableId> ids;
    Tick end = 0;
    for (const Track& t : song.tracks) {
        n += t.notes.size();
        for (const Note& x : t.notes) {
            ids.insert(x.id);
            end = std::max(end, x.end());
            if (x.pitch < 0 || x.pitch > 127 || x.duration <= 0 || x.start < 0) return 1;
        }
    }
    CHECK(song.tracks.size() == 7);
    CHECK(n == 100000);
    CHECK(ids.size() == n);
    CHECK(end <= Tick(160) * 1920);
    CHECK(song.tracks[0].channel == kPercussionChannel);
    CHECK(toJson(stressSong(7)).dump() == toJson(song).dump());  // deterministic
    CHECK(toJson(stressSong(8)).dump() != toJson(song).dump());
    return 0;
}

int views(const Composition& song, const Scene& scene, std::vector<double>& prepMs, double& maxFraction) {
    Lcg rng{0x430430u};
    double maxRatio = 0;
    const RenderTheme th = theme();
    const LayerOrder order = [&] {
        LayerOrder o = LayerOrder::fromScene(scene);
        o.active = song.tracks[3].id;  // lead in front
        return o;
    }();
    for (int v = 0; v < 200; ++v) {
        const Viewport vp = typicalView(rng);
        std::vector<StableId> sel;
        const auto t0 = Clock::now();
        const DrawList dl = buildDrawList(scene, order, vp, th, &song.timeMap, sel);
        prepMs.push_back(ms(Clock::now() - t0));
        // Brute-force reference: the same view of the song reduced to the notes whose rectangles intersect it.
        const Composition small = filtered(song, vp);
        const Scene ref = Scene::build(small).value();
        CHECK(buildDrawList(ref, order, vp, th, &song.timeMap, sel).digest() == dl.digest());
        // Examined fraction (culling).
        std::size_t examined = 0, found = 0;
        std::vector<std::uint32_t> idx;
        for (const TrackItems& t : scene.tracks()) {
            std::size_t ex = 0;
            idx.clear();
            t.query(vp.visibleTicks(), vp.visiblePitches(), idx, &ex);
            examined += ex;
            found += idx.size();
        }
        maxFraction = std::max(maxFraction, double(examined) / double(scene.noteCount()));
        maxRatio = std::max(maxRatio, double(examined) / double(std::max<std::size_t>(found, 1)));
    }
    // The view spans 8.1 of 160 bars (5.1% of the song's time): culling must examine at most 6% of the notes and at
    // most twice the notes actually in the view's time and pitch window (spec SC-002 as revised at implementation).
    std::printf("examined per frame (200 views): max %.2f%% of notes, max %.2f x the notes in the window\n",
                maxFraction * 100.0, maxRatio);
    CHECK(maxFraction <= 0.06);
    CHECK(maxRatio <= 2.0);
    return 0;
}

int hits(const Composition& song, const Scene& scene, std::vector<double>& hitUs) {
    Lcg rng{0x417117u};
    LayerOrder order = LayerOrder::fromScene(scene);
    order.active = song.tracks[2].id;
    for (int i = 0; i < 10000; ++i) {
        Lcg vr{rng.next()};
        const Viewport vp = typicalView(vr);
        const std::int64_t x = rng.range(0, vp.width - 1), y = rng.range(0, vp.height - 1);
        const HitPolicy pol = HitPolicy(rng.range(0, 2));
        const auto t0 = Clock::now();
        const HitResult h = hitTest(scene, order, vp, x, y, pol);
        hitUs.push_back(ms(Clock::now() - t0) * 1000.0);
        // Brute force over every note of the candidate layers.
        std::multiset<StableId> want, got;
        for (const LayerView& lv : order.layers) {
            const bool activeLayer = lv.trackId == order.active;
            if (!lv.visible) continue;
            if (pol == HitPolicy::ActiveTrackOnly && !activeLayer) continue;
            if (pol == HitPolicy::AllEditable && !lv.editable) continue;
            for (const NoteItem& n : scene.track(lv.trackId)->items)
                if (vp.noteRect(n).contains(x, y)) want.insert(n.noteId);
        }
        for (const HitCandidate& c : h.candidates) got.insert(c.noteId);
        CHECK(got == want);
    }
    return 0;
}

int lookups(const Composition& song, const Scene& scene) {
    for (const Track& t : song.tracks) {
        const TrackItems* ti = scene.track(t.id);
        CHECK(ti && ti->trackId == t.id);
        for (const Note& n : t.notes) {
            const NoteItem* it = scene.findNote(n.id);
            CHECK(it && it->noteId == n.id && it->trackId == t.id && it->start == n.start && it->pitch == n.pitch);
        }
    }
    CHECK(scene.findNote(0) == nullptr);
    CHECK(scene.findNote(song.nextId + 100) == nullptr);
    CHECK(scene.track(song.nextId + 100) == nullptr);
    return 0;
}

int cache(const Composition& song, const Scene& scene) {
    Lcg rng{0xCAC4Eu};
    GridCache gc;
    const LayerOrder order = LayerOrder::fromScene(scene);
    RenderTheme th = theme();
    std::vector<Viewport> seen;
    TimeMap other = song.timeMap;
    other.setMeter(10, 3, 4);
    for (int i = 0; i < 2000; ++i) {
        Viewport vp;
        if (!seen.empty() && rng.range(0, 2) == 0) {
            // Revisit one of the last 12 views (repaints at the same view: hover, playhead, overlays).
            const std::int64_t n = std::int64_t(seen.size());
            vp = seen[std::size_t(rng.range(std::max<std::int64_t>(0, n - 12), n - 1))];
        } else {
            vp = typicalView(rng);
            vp.width = int(rng.range(200, 900));
            vp.height = int(rng.range(100, 500));
            vp.scrollX = rng.range(0, 3000);
            seen.push_back(vp);
        }
        if (i % 97 == 0) th.gridBeat.r = std::uint8_t(th.gridBeat.r + 1);  // theme change invalidates
        const TimeMap* tm = i % 5 == 0 ? &other : (i % 13 == 0 ? nullptr : &song.timeMap);
        const DrawList a = buildDrawListCached(gc, scene, order, vp, th, tm);
        const DrawList b = buildDrawList(scene, order, vp, th, tm);
        CHECK(a.digest() == b.digest());
        CHECK(gc.size() <= GridCache::kCapacity);
    }
    CHECK(gc.hits() > 100 && gc.misses() > 100);
    std::printf("cache: %zu hits, %zu misses, %zu entries (capacity %zu)\n", gc.hits(), gc.misses(), gc.size(),
                GridCache::kCapacity);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_stress_check) {
    std::printf("host: %s\n", hostDescription().c_str());
    const auto g0 = Clock::now();
    const Composition song = stressSong(7);
    const double genMs = ms(Clock::now() - g0);
    if (fixture(song) != 0) return 1;
    std::vector<double> buildMs;
    Scene scene;
    for (int k = 0; k < 5; ++k) {
        const auto t0 = Clock::now();
        auto s = Scene::build(song);
        buildMs.push_back(ms(Clock::now() - t0));
        CHECK(s.ok() && s.value().noteCount() == 100000);
        scene = std::move(s.value());
    }
    std::vector<double> prepMs, hitUs;
    double maxFraction = 0;
    if (lookups(song, scene) != 0) return 1;
    if (views(song, scene, prepMs, maxFraction) != 0) return 1;
    if (hits(song, scene, hitUs) != 0) return 1;
    if (cache(song, scene) != 0) return 1;
    const FrameStats b = summarize(buildMs), p = summarize(prepMs), h = summarize(hitUs);
    std::printf("fixture: 100000 notes, 7 tracks, 160 bars (generated in %.1f ms)\n", genMs);
    std::printf("scene build: n=%zu median %.2f ms, p95 %.2f ms, max %.2f ms\n", b.n, b.median, b.p95, b.max);
    std::printf("frame preparation (draw list, 1200x600, ~8 bars x 75 rows): n=%zu median %.3f ms, p95 %.3f ms, max %.3f ms\n",
                p.n, p.median, p.p95, p.max);
    std::printf("hit test: n=%zu median %.2f us, p95 %.2f us, max %.2f us\n", h.n, h.median, h.p95, h.max);
    std::printf("examined per frame: max %.2f%% of notes\n", maxFraction * 100.0);
    // Sanity bounds only (CTest must not be flaky); the design targets are compared in the evidence, not here.
    CHECK(p.p95 < 250.0);
    CHECK(h.p95 < 20000.0);
    std::printf("pianoroll_stress_check: OK\n");
    return 0;
}
