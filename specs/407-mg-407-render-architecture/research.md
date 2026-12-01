# Research: MG-407 Render architecture

Sources registered in docs/research/sources.json; notes in docs/round3/research/render-architecture.md.

## R1 Scene representation

- **Decision**: Immutable read model of note items keyed by stable note and track IDs, grouped per track, built
  from a `Composition` snapshot.
- **Rationale**: Round 3 forbids competing mutable scores; a read model can be rebuilt per published revision.
- **Alternatives**: Qt Graphics View scene with one item per note (S423: BSP index, item discovery) - rejected:
  Qt in the model, unbounded per-note objects (autocreator section 4 forbids per-note widgets/unbounded scene
  objects), floating-point scene coordinates.

## R2 Culling index

- **Decision**: Per layer, items sorted by (start, pitch, noteId); blocks of 64 items with per-block maximum end;
  a lower start bound from the layer's maximum duration. Query = items with start < end and end > begin, pitch in
  range. Exact; examined-item counter for tests.
- **Rationale**: Notes are interval data in one dimension (time); a sorted array with block maxima is compact,
  cache-friendly, deterministic and simple to verify against brute force.
- **Alternatives**: BSP/quad tree (S423) - more general than needed; centered interval tree - more code, same
  result for static data; plain linear scan - violates culling requirement.

## R3 Coordinates and clipping

- **Decision**: Integer ticks and pitch rows; zoom as a rational pixels-per-tick (num/den); absolute pixel
  positions in int64, viewport-relative coordinates clipped to [-64, extent+64] before reaching any backend.
- **Rationale**: QPainter maps logical to device coordinates via window/viewport/world transforms (S424) in qreal;
  raster coordinates beyond about ±2^15 are not guaranteed (S420). Integer viewport-relative coordinates avoid both
  float drift and giant coordinates. Exact inverse mapping is specified in MG-408.
- **Alternatives**: QTransform world transform with tick coordinates - float drift for long songs (MG-408).

## R4 Backend interface and accelerated path

- **Decision**: Backend-neutral draw list executed by a `RenderBackend`; Qt raster executes through
  `paintDrawList(QPainter&, ...)`. Optional accelerated backend = `QOpenGLWidget` calling the same routine in
  `paintGL` (documented hook only).
- **Rationale**: QOpenGLWidget accepts QPainter drawing (S421) and the 2D painting example drives a QWidget and a
  QOpenGLWidget from one helper paint function (S422); fast raster paths are solid rect fills and simple transforms
  (S420), which the draw list uses exclusively.
- **Alternatives**: QRhiWidget (S429) - Qt 6.7+, no source/binary compatibility guarantee for QRhi; research only,
  not mandated on the 6.5 baseline. Native OpenGL draw calls - second rendering path to keep in sync.

## R5 Hit testing

- **Decision**: Hit testing in the core, using the same rectangle function as the draw list (what you see is what
  you hit). Policy ActiveTrackOnly (default) or AllEditable; hidden layers never hit; locked notes reported
  non-editable; resize handle min(4 px, width/2).
- **Rationale**: Round 3 decision "hit testing restricts to active track by default" (autocreator section 4);
  editors.cpp uses a 4 px edge.
- **Alternatives**: Hit testing in Qt widget code - duplicated per backend, not testable in core-only preset.

## R6 Batching

- **Decision**: Draw list = style table + batches; layer order Background, Grid, Ghost, Active, Selection,
  Overlay, Label; within a layer one batch per style in first-use order.
- **Rationale**: Minimises pen/brush state changes in QPainter and maps directly to instanced quads on a GPU.
