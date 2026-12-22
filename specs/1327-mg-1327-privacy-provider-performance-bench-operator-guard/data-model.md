# Data Model: MG-1327 (Qt-free, in memory only)

## HatchedFrameTimes
- `name` (string), `width`, `height` (int), `coldMs` (double), `warmMs` (vector<double>), `p50`, `p95`, `max` (double),
  `frames` (int, warm frames measured, 20 by default), `target33` ("met" | "missed"), `overlayMarks` (size_t, Overlay
  rectangles in the last frame; 0 without overlay), `marksByKind` (added, removed, changed counts).

## CrossingPresenceReport
- `view` (string: "whole" or "window-NN"), `expectedNotes`, `drawnNotes`, `expectedMarks`, `drawnMarks` (size_t),
  `crossingExpected` (size_t, expected notes/marks with onset before the view),
  `missing` (vector of {kind note|mark, trackId, noteId, start, end}), `failures` (codes `bench.missing_crossing`,
  `bench.missing_note`, `bench.no_crossing_note`), `examples` (at most 10 lines), `pass()` = failures empty.

## Inputs
- Song: `withSustainedNotes(makeStressCase("notes100k"))` = 100,016 notes; notes100k itself unchanged.
- Proposal: `diffProposal(song, benchProposalCandidate(song, 1327, 1000, 1000, 1000))`.
- Views: `wholeSongViewport(scene)` and `crossingWindows(scene, 16, 16)`.

## Rules
- Intersect: rectangle `[x, x+w) x [y, y+h)` overlaps `[0, width) x [0, height)`; end ticks exclusive.
- Onset before view: start < `vp.firstTickAtX(0)`.
