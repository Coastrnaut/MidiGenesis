# Contract: piano-roll scene and render backend (MG-407)

Headers: `include/midigenesis/pianoroll/{scene,viewport,hittest,drawlist}.h` (mg_core, Qt-free);
`src/gui/pianoroll_raster.h` (mg_gui).

## Scene

```cpp
namespace mg::roll {
Result<Scene> Scene::build(const Composition& song);              // read-only; typed errors
const std::vector<TrackItems>& Scene::tracks() const;
const TrackItems* Scene::track(StableId trackId) const;
const NoteItem* Scene::findNote(StableId noteId) const;
void IntervalIndex::query(TickRange, PitchRange, std::vector<std::uint32_t>& out, std::size_t* examined) const;
}
```

Query result: indices into `TrackItems::items`, ascending (draw order), exactly the items with
`start < range.end && start + duration > range.begin && low <= pitch <= high`.

## Viewport mapping (integer)

- `absX(t) = floor(t * num / den)`; `x(t) = absX(t) - scrollX`.
- `y(p) = (127 - p) * rowHeight - scrollY`; `pitchAtY(y) = 127 - floor((y + scrollY) / rowHeight)`.
- `firstTickAtX(x) = ceil((x + scrollX) * den / num)` (first tick whose pixel is >= x).
- Note rectangle: `x0 = x(start)`, `w = max(1, x(end) - x0)`, `y = y(pitch)`, `h = max(1, rowHeight - 1)`.
- Exact inverse, validation and grids: MG-408.

## Hit testing

```cpp
HitResult hitTest(const Scene&, const LayerOrder&, const Viewport&, int x, int y,
                  HitPolicy policy = HitPolicy::ActiveTrackOnly);
```

- Candidate layers: ActiveTrackOnly -> the active layer if visible; AllEditable -> visible and editable layers.
- A note is a candidate when its note rectangle contains (x, y) (`x0 <= x < x0+w`, `y0 <= y < y0+h`).
- Front-to-back order: active layer first, then the other layers from front (last in LayerOrder) to back; within
  a layer later items first.
- `part = ResizeEnd` when `w >= 2` and `x >= x0 + w - min(4, w/2)`; else Body.
- `editable = layer.editable && !note.locked` (note.locked includes track lock).

## Draw list

```cpp
DrawList buildDrawList(const Scene&, const LayerOrder&, const Viewport&, const RenderTheme&,
                       const std::vector<StableId>& selectedNotes = {});
void execute(const DrawList&, RenderBackend&);
struct RenderBackend {
  virtual void begin(int width, int height) = 0;
  virtual void rects(DrawLayer, const DrawStyle&, std::span<const RectCmd>) = 0;
  virtual void lines(DrawLayer, const DrawStyle&, std::span<const LineCmd>) = 0;
  virtual void texts(DrawLayer, const DrawStyle&, std::span<const TextCmd>) = 0;
  virtual void end() = 0;
};
```

Layers in order: Background, Grid, Ghost (visible non-active layers, back to front), Active, Selection, Overlay,
Label. Every coordinate lies in [-64, extent + 64]; rectangles are clipped, empty ones dropped.

Amendment (MG-411, 2026-11-30): in the Ghost and Active layers batches are merged only within one track's run (each
track starts a new run), so stacking follows layer order even when two tracks share a style; one batch per
(layer, kind, style) holds per run. The command log format is unchanged. Note identity over a draw list:
specs/411-mg-411-multi-track-renderer/contracts/multitrack-render-contract.md.

Amendment (MG-412, 2026-11-30): layers are Background, Grid, Ghost, GhostEdge, Active, Selection, Overlay, Label.
Ghost fills carry no outline; each ghost's outline is drawn in GhostEdge after all ghost fills (same order, per-track
runs). `RenderTheme::dimGhosts` and `kGhostAlphaFloor` set the ghost opacity. Hit policy `Inspect` and
`HitCandidate::context`: specs/412-mg-412-ghost-notes/contracts/ghost-contract.md.

## Qt raster backend (mg_gui)

```cpp
class QPainterRollBackend : public mg::roll::RenderBackend { explicit QPainterRollBackend(QPainter&, mg::roll::RenderBackend* tee = nullptr); };
void paintDrawList(QPainter& painter, const mg::roll::DrawList& list);   // any QPaintDevice
class LayeredRollWidget : public QWidget;   // raster; setScene, setLayerOrder, setViewport; paintEvent -> paintDrawList
```

Accelerated hook (not implemented): a `QOpenGLWidget` subclass whose `paintGL()` opens a `QPainter` on itself and
calls `paintDrawList` with the same draw list (S421, S422). Raster stays the always-available fallback.
