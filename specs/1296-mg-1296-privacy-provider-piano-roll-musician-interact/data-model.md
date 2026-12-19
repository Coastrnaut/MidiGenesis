# Data model: MG-1296

- **WholeSongView**: width 1600, height 512, rowHeight 4, zoom {1, den}, built by `wholeSongViewport(scene)`.
- **FrameRenderer** (interface): `prepare(view)`, `draw(PixelBackend&)`, `hit(x, y) -> noteId (0 = none)`,
  `drawList()` (the list drawn by the last frame, for the oracle).
- **WholeSongFrameReport**: scene, notes, width, height, coldMs, warmMs (all warm frames), p50, p95, max, frames,
  target33 ("met" | "missed"), clicks, hits, mismatches, examples (up to 10: "x,y view=<id> drawn=<id>"), pass,
  failures (codes).
- Validation: frames >= 1; p50 <= p95 <= max; mismatches == 0 for pass; when enforceTarget, p95 <= 33 ms for pass.
