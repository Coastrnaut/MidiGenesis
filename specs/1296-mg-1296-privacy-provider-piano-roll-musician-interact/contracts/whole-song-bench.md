# Contract: whole-song bench (mg::roll, Qt-free)

- `Viewport wholeSongViewport(const Scene&)` - 1600 x 512, rowHeight 4, zoom {1, max(1, ceil(endTick / 1600))}.
- `class PixelBackend : RenderBackend` - 32-bit buffer of the frame size; rects filled or outlined with clipping,
  axis lines, texts counted only; `checksum()` of the buffer.
- `class FrameRenderer` - `prepare`, `draw`, `hit`, `drawList`; `ProductFrameRenderer(const Scene&)` uses
  `buildDrawListCached` (one GridCache per renderer, cold on construction) and `hitTest(..., HitPolicy::Inspect)`.
- `std::vector<std::pair<int64,int64>> wholeSongClicks(const DrawList&, const Scene&)` - 32 x 32 grid + up to 1,024 note
  centres evenly in paint order.
- `StableId drawnNoteAt(...)` oracle: front-most drawn note rectangle containing the pixel (later paint index wins).
- `WholeSongFrameReport measureWholeSong(FrameRenderer&, const Scene&, std::string scene, BenchOptions)` - options:
  warmFrames, enforceTarget (only honoured with NDEBUG). Failure codes: `bench.hit_mismatch`, `bench.target_missed`
  (only when enforced), `bench.no_frames`.
- `std::string wholeSongReportLine(const WholeSongFrameReport&)` - one printed line with every figure.
