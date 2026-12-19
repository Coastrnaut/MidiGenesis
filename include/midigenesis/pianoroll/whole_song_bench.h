#pragma once
// Whole-song zoom frame and click identity bench (MG-1296). Contract:
// specs/1296-mg-1296-privacy-provider-piano-roll-musician-interact/contracts/whole-song-bench.md.
// The whole song is fitted into a 1,600 x 512 view (128 rows of 4 pixels, the smallest integer ticks-per-pixel that
// fits the last note end). A frame is timed from the start of preparation to the end of drawing into a toolkit-free
// pixel buffer (the software, raster path), so work deferred from preparation to drawing is measured. The first frame
// is the cold one (fresh caches), the following ones are warm. Every sampled click is mapped by the renderer and,
// independently, by the note rectangles drawn in that frame (the front-most one: painted last). Qt-free, no I/O.
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/render_cache.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

inline constexpr int kWholeSongWidth = 1600;
inline constexpr int kWholeSongRowHeight = 4;
inline constexpr int kWholeSongHeight = 128 * kWholeSongRowHeight;  // 512
inline constexpr double kWholeSongTargetMs = 33.0;                 // MG-544 software-path fallback target
inline constexpr std::size_t kWholeSongGridClicks = 32;            // 32 x 32 grid
inline constexpr std::size_t kWholeSongNoteClicks = 1024;          // at most, evenly in paint order
inline constexpr std::size_t kWholeSongExamples = 10;

// 1600 x 512, rowHeight 4, scroll 0, zoom {1, max(1, ceil(endTick / 1600))}.
Viewport wholeSongViewport(const Scene& scene);

// Toolkit-free software raster target: a 32-bit RGBA buffer of the frame size. Rectangles are filled (alpha blended
// over the opaque buffer) and outlined with clipping; axis lines are drawn; texts are only counted.
class PixelBackend : public RenderBackend {
public:
    void begin(int width, int height) override;
    void rects(DrawLayer layer, const DrawStyle& style, std::span<const RectCmd> cmds) override;
    void lines(DrawLayer layer, const DrawStyle& style, std::span<const LineCmd> cmds) override;
    void texts(DrawLayer layer, const DrawStyle& style, std::span<const TextCmd> cmds) override;
    void end() override {}
    int width() const { return w_; }
    int height() const { return h_; }
    std::uint64_t checksum() const;  // FNV-1a over the buffer
    std::size_t texts() const { return texts_; }

private:
    void fill(std::int64_t x, std::int64_t y, std::int64_t w, std::int64_t h, Rgba c);
    int w_ = 0, h_ = 0;
    std::vector<std::uint32_t> px_;
    std::size_t texts_ = 0;
};

// A renderer under test: prepare builds the frame for the view, draw executes it, hit maps a click to a note (0 = no
// note). drawList() is the list drawn by the last frame (the oracle's input).
class FrameRenderer {
public:
    virtual ~FrameRenderer() = default;
    virtual void prepare(const Viewport& vp) = 0;
    virtual void draw(RenderBackend& backend) = 0;
    virtual StableId hit(std::int64_t x, std::int64_t y) const = 0;
    virtual const DrawList& drawList() const = 0;
};

// The product renderer: buildDrawListCached with its own grid cache (cold when constructed) and hitTest with the
// inspection policy (every visible layer, the active layer in front).
class ProductFrameRenderer : public FrameRenderer {
public:
    explicit ProductFrameRenderer(const Scene& scene);
    void prepare(const Viewport& vp) override;
    void draw(RenderBackend& backend) override;
    StableId hit(std::int64_t x, std::int64_t y) const override;
    const DrawList& drawList() const override { return list_; }
    const Scene& scene() const { return scene_; }
    const Viewport& viewport() const { return vp_; }

private:
    const Scene& scene_;
    LayerOrder order_;
    RenderTheme theme_;
    GridCache cache_;
    Viewport vp_;
    DrawList list_;
};

// The fixed click sample: the centres of a 32 x 32 grid of cells over the view, then the centre pixel of up to 1,024
// drawn notes chosen evenly in paint order.
std::vector<std::pair<std::int64_t, std::int64_t>> wholeSongClicks(const DrawList& list, const Scene& scene);

// Independent oracle over a drawn list: for each click, the note of the drawn rectangle containing it that was painted
// last (0 = none). Built from drawnNotes() with column buckets, never from the hit-test index.
std::vector<StableId> drawnNotesAt(const DrawList& list, const Scene& scene,
                                   const std::vector<std::pair<std::int64_t, std::int64_t>>& clicks);

struct BenchOptions {
    int warmFrames = 20;
    bool enforceTarget = false;  // honoured only in optimized builds (NDEBUG)
};

struct WholeSongFrameReport {
    std::string scene;
    std::size_t notes = 0;
    int width = 0, height = 0;
    double coldMs = 0;
    std::vector<double> warmMs;
    double p50 = 0, p95 = 0, max = 0;
    int frames = 0;              // warm frames measured
    std::string target33;        // "met" | "missed"
    bool targetEnforced = false;
    std::size_t clicks = 0, hits = 0, mismatches = 0;
    std::vector<std::string> examples;  // "x,y view=<id> drawn=<id>"
    std::uint64_t pixelChecksum = 0;
    std::vector<std::string> failures;  // bench.hit_mismatch, bench.target_missed, bench.no_frames
    bool pass() const { return failures.empty(); }
};

// Measures the cold frame, then options.warmFrames warm frames of the same view, then checks every sampled click.
WholeSongFrameReport measureWholeSong(FrameRenderer& renderer, const Scene& scene, std::string sceneName,
                                      const BenchOptions& options = {});

// Nearest-rank percentile (q in 0..1) of unsorted values; 0 for none.
double nearestRankPercentile(std::vector<double> values, double q);

// One line: "<scene> notes=<n> view=WxH cold=<ms> p50=<ms> p95=<ms> max=<ms> frames=<n> 33ms=<met|missed>
// clicks=<n> hits=<n> mismatches=<n> <pass|fail: codes>".
std::string wholeSongReportLine(const WholeSongFrameReport& r);

}  // namespace mg::roll
