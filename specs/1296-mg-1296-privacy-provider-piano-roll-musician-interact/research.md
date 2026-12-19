# Research: MG-1296

- Decision: a frame is prepare + draw into an in-memory 32-bit pixel buffer (Qt-free PixelBackend filling rectangles
  and axis lines, counting texts). Rationale: the studio's raster backend paints the same draw list; a toolkit-free
  buffer keeps mg_core Qt-free while making drawing real work that a deferred plant cannot hide. Alternatives: QImage
  raster through mg_gui (needs Qt, offscreen platform) - rejected for the core check; timing only buildDrawList - this
  is exactly the blind spot of AC-2.
- Decision: the oracle is drawnNotes(drawList) + front-most covering rectangle, computed in the check by its own
  column-bucketed scan. Rationale: "what is drawn is what is hit" (MG-407); independent of the hit-test index.
  Alternatives: brute-force over scene notes - would duplicate the layer-order rule and not reflect drawing.
- Decision: hits use HitPolicy::Inspect (active layer first, then front to back). Rationale: matches the paint order in
  which the active layer is front-most; ActiveTrackOnly would ignore drawn ghost notes.
- Decision: whole-song zoom = Zoom{1, ceil(endTick / 1600)}, rowHeight 4, scroll 0. Rationale: integer zoom, every note
  fits; MG-408 bounds hold for the stress songs.
- Decision: timing uses std::chrono::steady_clock; cold = first frame after a fresh GridCache; p95 by nearest rank.
