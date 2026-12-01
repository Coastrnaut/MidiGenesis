#pragma once
// Layered piano roll: backend-neutral draw list and renderer backend interface (MG-407). Qt-free.
// One scene + layer order + viewport + theme produce a deterministic DrawList; any RenderBackend executes it.
// The Qt raster backend (src/gui/pianoroll_raster.h) and a future accelerated backend execute the same list.
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

inline constexpr int kClipGuardPx = 64;  // every coordinate lies within [-64, extent + 64]

struct Rgba {
    std::uint8_t r = 0, g = 0, b = 0, a = 255;
    bool operator==(const Rgba&) const = default;
};

enum class FillPattern : std::uint8_t { Solid, Diagonal, Dots, CrossHatch };
enum class Outline : std::uint8_t { None, Thin, Thick, Dashed };
// MG-412: GhostEdge holds the outlines of ghost notes, drawn after every ghost fill and before the active layer.
enum class DrawLayer : std::uint8_t { Background, Grid, Ghost, GhostEdge, Active, Selection, Overlay, Label };
enum class CmdKind : std::uint8_t { Rects, Lines, Texts };

struct DrawStyle {
    Rgba fill{};
    Rgba stroke{};
    FillPattern pattern = FillPattern::Solid;
    Outline outline = Outline::None;
    bool operator==(const DrawStyle&) const = default;
};

struct RectCmd {
    std::int32_t x = 0, y = 0, w = 0, h = 0;
    StableId noteId = 0;  // 0 for non-note rectangles
    bool operator==(const RectCmd&) const = default;
};
struct LineCmd {
    std::int32_t x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    bool operator==(const LineCmd&) const = default;
};
struct TextCmd {
    std::int32_t x = 0, y = 0;  // top-left of the text box
    std::string text;
    bool operator==(const TextCmd&) const = default;
};

struct DrawBatch {
    DrawLayer layer = DrawLayer::Background;
    CmdKind kind = CmdKind::Rects;
    std::uint32_t style = 0;  // index into DrawList::styles
    std::vector<RectCmd> rects;
    std::vector<LineCmd> lines;
    std::vector<TextCmd> texts;
};

struct DrawList {
    int width = 0, height = 0;
    std::vector<DrawStyle> styles;
    std::vector<DrawBatch> batches;
    std::size_t commandCount() const;
    std::size_t noteRectCount() const;
    std::string digest() const;  // canonical text of the command stream (equals RecordingBackend::log())
};

// Theme colours; track colours come from a callback (MG-410 supplies the token palette).
struct RenderTheme {
    Rgba background{255, 255, 255, 255};
    Rgba rowAlt{247, 247, 248, 255};     // rows of black-key pitches
    Rgba gridBar{133, 133, 143, 255};
    Rgba gridBeat{220, 220, 226, 255};
    Rgba text{27, 27, 31, 255};
    Rgba selection{11, 87, 208, 255};
    std::uint8_t ghostAlpha = 96;
    bool dimGhosts = true;  // MG-412: false draws ghost fills opaque (context cues unchanged)
    std::function<Rgba(StableId trackId)> trackColor;  // required for note layers
    // Optional per-note style hook (MG-410: patterns, outlines, state cues). Receives the base style.
    std::function<DrawStyle(const NoteItem&, bool active, DrawStyle base)> noteStyle;
    // MG-410: note labels (non-colour cues) drawn in the Label layer when the visible note is wide/tall enough.
    std::function<std::string(const NoteItem&, bool active)> noteLabel;
    std::function<Rgba(Rgba displayedFill)> labelInk;  // default: text colour
    int labelMinWidth = 24;
    int labelMinRowHeight = 8;
};

// MG-412: ghost fill opacity: dimGhosts ? max(ghostAlpha, kGhostAlphaFloor) : 255.
inline constexpr std::uint8_t kGhostAlphaFloor = 48;
std::uint8_t effectiveGhostAlpha(const RenderTheme& theme);

// Source-over composite of `over` (using its alpha) onto an opaque `under`; result is opaque.
inline Rgba blendOver(Rgba over, Rgba under) {
    auto mix = [&](std::uint8_t a, std::uint8_t b) {
        return std::uint8_t((unsigned(a) * over.a + unsigned(b) * (255u - over.a) + 127u) / 255u);
    };
    return {mix(over.r, under.r), mix(over.g, under.g), mix(over.b, under.b), 255};
}

// Bar/beat grid source; when null only background rows are drawn.
DrawList buildDrawList(const Scene& scene, const LayerOrder& order, const Viewport& vp, const RenderTheme& theme,
                       const TimeMap* timeMap = nullptr, const std::vector<StableId>& selectedNotes = {});

// MG-430: the note-independent prefix of buildDrawList (background, black-key rows, bar/beat grid; cacheable, see
// render_cache.h) and the continuation that appends notes, selection outlines and labels to a copy of such a prefix.
// buildDrawList(...) == buildDrawListAfter(buildDrawListBackground(vp, theme, timeMap), scene, order, vp, theme, sel).
DrawList buildDrawListBackground(const Viewport& vp, const RenderTheme& theme, const TimeMap* timeMap = nullptr);
DrawList buildDrawListAfter(const DrawList& background, const Scene& scene, const LayerOrder& order, const Viewport& vp,
                            const RenderTheme& theme, const std::vector<StableId>& selectedNotes = {});

// MG-411 note identity over a draw list. Every note rectangle of the Ghost and Active layers in paint order, with the
// owning track from the scene (0 if the scene does not know the note).
struct DrawnNote {
    std::uint32_t paintIndex = 0;
    DrawLayer layer = DrawLayer::Ghost;  // Ghost (context) or Active
    StableId trackId = 0;
    StableId noteId = 0;
    std::int32_t x = 0, y = 0, w = 0, h = 0;
    bool contains(std::int64_t px, std::int64_t py) const { return px >= x && px < x + w && py >= y && py < y + h; }
    bool operator==(const DrawnNote&) const = default;
};
std::vector<DrawnNote> drawnNotes(const DrawList& list, const Scene& scene);
// Front-most drawn note covering pixel (x, y) (half-open rectangles), or nullopt.
std::optional<DrawnNote> topDrawnNoteAt(const std::vector<DrawnNote>& notes, std::int64_t x, std::int64_t y);
// Canonical fixture text: "mg.drawnNotes v1 <w>x<h> active=<id>\n" then "<i> <G|A> t<track> n<note> <x> <y> <w> <h>\n".
std::string drawnNotesText(const DrawList& list, const Scene& scene, StableId active);

class RenderBackend {
public:
    virtual ~RenderBackend() = default;
    virtual void begin(int width, int height) = 0;
    virtual void rects(DrawLayer layer, const DrawStyle& style, std::span<const RectCmd> cmds) = 0;
    virtual void lines(DrawLayer layer, const DrawStyle& style, std::span<const LineCmd> cmds) = 0;
    virtual void texts(DrawLayer layer, const DrawStyle& style, std::span<const TextCmd> cmds) = 0;
    virtual void end() = 0;
};

void execute(const DrawList& list, RenderBackend& backend);

// Toolkit-free backend recording a canonical log; the test oracle for every other backend.
class RecordingBackend : public RenderBackend {
public:
    void begin(int width, int height) override;
    void rects(DrawLayer layer, const DrawStyle& style, std::span<const RectCmd> cmds) override;
    void lines(DrawLayer layer, const DrawStyle& style, std::span<const LineCmd> cmds) override;
    void texts(DrawLayer layer, const DrawStyle& style, std::span<const TextCmd> cmds) override;
    void end() override;
    const std::string& log() const { return log_; }
    std::size_t commands() const { return commands_; }

private:
    std::string log_;
    std::size_t commands_ = 0;
};

}  // namespace mg::roll
