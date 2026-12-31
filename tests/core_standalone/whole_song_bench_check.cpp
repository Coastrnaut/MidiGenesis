// MG-1296 (backlog.cap_0010.ac01..ac03): whole-song zoom on the piano roll. Frames are timed cold and warm from the
// start of preparation to the end of drawing into a software pixel buffer; every sampled click is compared with the
// note drawn front-most under it. Plants: a fast density renderer that maps clicks to another note (ac01), work
// deferred from preparation to drawing (ac02), and a wrong level-of-detail hit grid with unchanged frames (ac03).
// Missing the 33 ms target is printed, not asserted (this host is not a reference host), except in rr16_alone (MG-3082). Qt-free; nothing is sent.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <optional>
#include <string>
#include <thread>

#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/pianoroll/whole_song_bench.h"

using namespace mg;
using namespace mg::roll;

namespace {
int g_fail = 0;
#define EXPECT(cond)                                                    \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)

bool has(const std::vector<std::string>& v, const char* s) {
    for (const auto& x : v)
        if (x == s) return true;
    return false;
}

std::optional<Scene> sceneOf(const char* name) {
    auto song = makeStressCase(name);
    if (!song) {
        std::printf("stress case %s refused: %s\n", name, song.error().code.c_str());
        return std::nullopt;
    }
    auto s = Scene::build(song.value());
    if (!s) return std::nullopt;
    return std::move(s.value());
}

void print(const WholeSongFrameReport& r) {
    std::printf("  %s\n", wholeSongReportLine(r).c_str());
    for (const auto& e : r.examples) std::printf("    mismatch %s\n", e.c_str());
}

// Plant (ac01): the product's frames, but a "density" click shortcut: the note under the pointer is replaced by
// another note drawn in the same column (the first one painted there), as a coarse density map would pick it.
class DensityHitPlant : public ProductFrameRenderer {
public:
    using ProductFrameRenderer::ProductFrameRenderer;
    StableId hit(std::int64_t x, std::int64_t y) const override {
        const StableId real = ProductFrameRenderer::hit(x, y);
        if (real == 0) return 0;
        for (const DrawnNote& d : drawnNotes(drawList(), scene()))
            if (x >= d.x && x < d.x + d.w && d.noteId != real) return d.noteId;
        return real;
    }
};

// Plant (ac02): preparation returns at once; the frame is built only when drawing, plus 40 ms of deferred work.
class DeferredPlant : public FrameRenderer {
public:
    explicit DeferredPlant(const Scene& s, int extraMs = 40) : inner_(s), extraMs_(extraMs) {}
    void prepare(const Viewport& vp) override { vp_ = vp; }
    void draw(RenderBackend& b) override {
        std::this_thread::sleep_for(std::chrono::milliseconds(extraMs_));
        inner_.prepare(vp_);
        inner_.draw(b);
    }
    StableId hit(std::int64_t x, std::int64_t y) const override { return inner_.hit(x, y); }
    const DrawList& drawList() const override { return inner_.drawList(); }

private:
    ProductFrameRenderer inner_;
    Viewport vp_;
    int extraMs_;
};

// Plant (ac03): the product's frames (same timing), but clicks resolved on a 16-pixel level-of-detail grid: the click
// is snapped to its cell's top-left pixel before the hit test.
class LodGridPlant : public ProductFrameRenderer {
public:
    using ProductFrameRenderer::ProductFrameRenderer;
    StableId hit(std::int64_t x, std::int64_t y) const override { return ProductFrameRenderer::hit(x / 16 * 16, y / 16 * 16); }
};

void productCase(const char* name, int warm) {
    auto s = sceneOf(name);
    EXPECT(s.has_value());
    if (!s) return;
    ProductFrameRenderer r(*s);
    BenchOptions o;
    o.warmFrames = warm;
    const auto rep = measureWholeSong(r, *s, name, o);
    print(rep);
    EXPECT(rep.pass());
    EXPECT(rep.mismatches == 0);
    EXPECT(rep.frames == warm);
    EXPECT(rep.p50 <= rep.p95 && rep.p95 <= rep.max);
    EXPECT(rep.hits > 0);
    EXPECT(rep.clicks > kWholeSongGridClicks * kWholeSongGridClicks);  // grid plus note centres
    EXPECT(rep.target33 == "met" || rep.target33 == "missed");
    // Every note fits horizontally.
    const Viewport vp = wholeSongViewport(*s);
    EXPECT(vp.xOfTick(s->endTick()) <= kWholeSongWidth);
}

void ac01() {
    std::printf("ac01: whole-song zoom, cold/warm raster frames and click identity\n");
    productCase("song160", 20);
    productCase("notes100k", 20);
    auto s = sceneOf("song160");
    if (!s) return;
    DensityHitPlant plant(*s);
    BenchOptions o;
    o.warmFrames = 3;
    const auto rep = measureWholeSong(plant, *s, "song160 density-plant", o);
    print(rep);
    EXPECT(!rep.pass());
    EXPECT(has(rep.failures, "bench.hit_mismatch"));
    EXPECT(rep.mismatches > 0);
    EXPECT(!rep.examples.empty() && rep.examples.size() <= kWholeSongExamples);
    // An empty song: the frame is measured and every click is "no note".
    Composition empty;
    auto es = Scene::build(empty);
    EXPECT(es.ok());
    if (es) {
        ProductFrameRenderer er(es.value());
        BenchOptions eo;
        eo.warmFrames = 2;
        const auto erep = measureWholeSong(er, es.value(), "empty", eo);
        print(erep);
        EXPECT(erep.pass());
        EXPECT(erep.hits == 0);
        EXPECT(erep.clicks == kWholeSongGridClicks * kWholeSongGridClicks);
    }
}

void ac02() {
    std::printf("ac02: wall time on the stated 100k and 1M scenes against 33 ms\n");
    productCase("notes100k", 20);
    productCase("notes1m", 5);
    auto s = sceneOf("song160");
    if (!s) return;
    DeferredPlant plant(*s);
    BenchOptions o;
    o.warmFrames = 3;
    const auto rep = measureWholeSong(plant, *s, "song160 deferred-plant", o);
    print(rep);
    EXPECT(rep.p95 >= 40.0);
    EXPECT(rep.coldMs >= 40.0);
    EXPECT(rep.target33 == "missed");
    EXPECT(rep.mismatches == 0);  // the plant hides time, not identity
    // Enforcing the target fails the deferred plant in optimized builds.
    o.enforceTarget = true;
    const auto enforced = measureWholeSong(plant, *s, "song160 deferred-plant enforced", o);
#ifdef NDEBUG
    EXPECT(has(enforced.failures, "bench.target_missed"));
#else
    EXPECT(!enforced.targetEnforced);
#endif
    // A refused stress case fails before anything is measured.
    EXPECT(!makeStressCase("notes-unknown").ok());
    EXPECT(nearestRankPercentile({}, 0.95) == 0);
    EXPECT(nearestRankPercentile({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20}, 0.95) == 19);
}

void ac03() {
    std::printf("ac03: forced raster at whole-song zoom, p95 and independent click identity\n");
    productCase("song160", 20);
    productCase("notes1m", 5);
    auto s = sceneOf("song160");
    if (!s) return;
    BenchOptions o;
    o.warmFrames = 5;
    ProductFrameRenderer product(*s);
    LodGridPlant plant(*s);
    const auto a = measureWholeSong(product, *s, "song160 product", o);
    const auto b = measureWholeSong(plant, *s, "song160 lod-plant", o);
    print(a);
    print(b);
    EXPECT(a.pass());
    EXPECT(has(b.failures, "bench.hit_mismatch"));
    EXPECT(b.mismatches > 0);
    EXPECT(a.pixelChecksum == b.pixelChecksum);  // same frames: only the click mapping differs
    EXPECT(b.target33 == a.target33 || b.frames == a.frames);
}
// MG-3082 (RR16-0007): one warm-up, then five runs of 20 warm frames on notes100k; every p95 is printed and a run at 33 ms or
// more is marked MISSED. Returns how many runs were within the limit: under 33 ms alone, at most 100 ms in the gate.
// Other work on the host can only add time, so the least disturbed run counts. Click identity is required in every run and every build.
constexpr int kRr16Runs = 5;
constexpr double kRr16GateLimitMs = 100.0;  // ruling 571: a loaded gate machine; the 33 ms promise is proven by a run alone
int runsWithin(FrameRenderer& r, const Scene& s, const char* label, bool alone) {
    BenchOptions o;
    o.warmFrames = 1;
    (void)measureWholeSong(r, s, label, o);  // warm-up, not judged
    o.warmFrames = 20;
    int within = 0;
    for (int run = 1; run <= kRr16Runs; ++run) {
        const auto rep = measureWholeSong(r, s, label, o);
        const bool met = rep.frames == 20 && rep.p95 < kWholeSongTargetMs;
        std::printf("  rr16 %s run %d p95=%.2f ms%s\n", label, run, rep.p95, met ? "" : " MISSED");
        EXPECT(rep.pass());
        EXPECT(rep.frames == 20);
        EXPECT(rep.mismatches == 0);
        if (alone ? met : rep.frames == 20 && rep.p95 <= kRr16GateLimitMs) ++within;
    }
    return within;
}

// In the gate (`rr16`) the five values are printed and the test fails in optimized builds only when all five are above
// 100 ms; a planted renderer that prepares while drawing, plus 101 ms in every frame, is above it in all five. The 33 ms
// promise is proven by `rr16_alone`, run by hand with nothing else on the machine: at least one run is under 33 ms, and the
// planted renderer with 40 ms more in every frame misses it in all five.
void rr16(bool alone) {
    const char* rule = alone ? "p95 under 33 ms" : "p95 at most 100 ms (the 33 ms promise: rr16_alone)";
    std::printf("rr16: notes100k at whole-song zoom, %s in one of five runs (optimized builds), 0 mismatches\n", rule);
    productCase("notes100k", 20);
    auto s = sceneOf("notes100k");
    EXPECT(s.has_value());
    if (!s) return;
    ProductFrameRenderer product(*s);
    const int within = runsWithin(product, *s, "notes100k", alone);
    DeferredPlant plant(*s, alone ? 40 : 101);
    const int plantWithin = runsWithin(plant, *s, "notes100k-deferred-plant", alone);
#ifdef NDEBUG
    EXPECT(within >= 1);
#else
    std::printf("  rr16 %d run(s) within the limit (debug build: reported only)\n", within);
#endif
    EXPECT(plantWithin == 0);  // the plant sleeps longer than the limit in every frame, in every build
}
}  // namespace

MG_TEST_MAIN_ARGS(whole_song_bench_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (which == "ac01" || which == "all") ac01();
    if (which == "ac02" || which == "all") ac02();
    if (which == "ac03" || which == "all") ac03();
    if (which == "rr16" || which == "all") rr16(false);
    if (which == "rr16_alone") rr16(true);  // by hand, nothing else running
    if (g_fail) {
        std::printf("whole_song_bench_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("whole_song_bench_check: OK\n");
    return 0;
}
