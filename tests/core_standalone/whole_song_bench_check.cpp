// MG-1296 (backlog.cap_0010.ac01..ac03): whole-song zoom on the piano roll. Frames are timed cold and warm from the
// start of preparation to the end of drawing into a software pixel buffer; every sampled click is compared with the
// note drawn front-most under it. Plants: a fast density renderer that maps clicks to another note (ac01), work
// deferred from preparation to drawing (ac02), and a wrong level-of-detail hit grid with unchanged frames (ac03).
// Missing the 33 ms target is printed, not asserted (this host is not a reference host). Qt-free; nothing is sent.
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
    explicit DeferredPlant(const Scene& s) : inner_(s) {}
    void prepare(const Viewport& vp) override { vp_ = vp; }
    void draw(RenderBackend& b) override {
        std::this_thread::sleep_for(std::chrono::milliseconds(40));
        inner_.prepare(vp_);
        inner_.draw(b);
    }
    StableId hit(std::int64_t x, std::int64_t y) const override { return inner_.hit(x, y); }
    const DrawList& drawList() const override { return inner_.drawList(); }

private:
    ProductFrameRenderer inner_;
    Viewport vp_;
};

// Plant (ac03): the product's frames (same timing), but clicks resolved on a 16-pixel level-of-detail grid: the click
// is snapped to its cell's top-left pixel before the hit test.
class LodGridPlant : public ProductFrameRenderer {
public:
    using ProductFrameRenderer::ProductFrameRenderer;
    StableId hit(std::int64_t x, std::int64_t y) const override { return ProductFrameRenderer::hit(x / 16 * 16, y / 16 * 16); }
};

WholeSongFrameReport productCase(const char* name, int warm, bool enforce = false) {
    auto s = sceneOf(name);
    EXPECT(s.has_value());
    if (!s) return {};
    ProductFrameRenderer r(*s);
    BenchOptions o;
    o.warmFrames = warm;
    o.enforceTarget = enforce;  // MG-3082: honoured in optimized builds only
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
    return rep;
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
// MG-3082 (RR16-0007): on notes100k the 33 ms p95 is required in optimized builds (productCase fails on a miss there), click
// identity in every build; the planted renderer that does the preparation while drawing fails the required target.
void rr16() {
    std::printf("rr16: notes100k at whole-song zoom, p95 under 33 ms required (optimized builds), 0 mismatches\n");
    const auto rep = productCase("notes100k", 20, true);
    std::printf("  rr16 notes100k p95=%.2f ms enforced=%s\n", rep.p95, rep.targetEnforced ? "yes" : "no (debug build: reported only)");
    EXPECT(rep.mismatches == 0);
    EXPECT(rep.frames == 20);
#ifdef NDEBUG
    EXPECT(rep.targetEnforced);
    EXPECT(rep.p95 < 33.0);
#endif
    auto s = sceneOf("notes100k");
    if (!s) return;
    DeferredPlant plant(*s);
    BenchOptions o;
    o.warmFrames = 3;
    o.enforceTarget = true;
    const auto planted = measureWholeSong(plant, *s, "notes100k deferred-plant enforced", o);
    print(planted);
#ifdef NDEBUG
    EXPECT(has(planted.failures, "bench.target_missed"));
#else
    EXPECT(!planted.targetEnforced);
#endif
    EXPECT(planted.mismatches == 0);
}
}  // namespace

MG_TEST_MAIN_ARGS(whole_song_bench_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (which == "ac01" || which == "all") ac01();
    if (which == "ac02" || which == "all") ac02();
    if (which == "ac03" || which == "all") ac03();
    if (which == "rr16" || which == "all") rr16();
    if (g_fail) {
        std::printf("whole_song_bench_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("whole_song_bench_check: OK\n");
    return 0;
}
