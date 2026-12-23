# Research: MG-1327

## R1 Where the overlay enters the frame
- Decision: `ProductFrameRenderer(const Scene&, const ProposalDiff* overlay = nullptr)`; `prepare` calls
  `buildDrawListCached` then, when an overlay is set, `appendProposalOverlay(list_, *overlay, order_, vp, theme_)`.
- Rationale: that is how the studio draws a proposal (overlay appended to the cached list, MG-406/MG-430), so the timed
  frame matches the product. A default argument keeps MG-1296's call sites and results unchanged.
- Alternatives: a new renderer class duplicating the product one (drifts; rejected).

## R2 Timing without click sampling
- Decision: `measureHatchedFrames(FrameRenderer&, const Viewport&, std::string name, int warmFrames = 20)` returns cold,
  warm list, p50/p95/max (`nearestRankPercentile`), frames and the 33 ms "met"/"missed" string.
- Rationale: `measureWholeSong` also samples 2,048 clicks; clicks are MG-1296's check and would add minutes on
  overlay frames for no new information.

## R3 Independent reference
- Decision: for each visible layer (`LayerOrder`), scan every `NoteItem` of the scene track linearly and keep those whose
  `vp.noteRect(n)` intersects `[0, width) x [0, height)`; for the overlay, scan every `ProposalEntry` the same way
  (before place for Removed, after place for Added, both for Changed). Compare with `drawnNotes(list, scene)` (note ids
  on Ghost/Active) and with Overlay-layer `RectCmd.noteId` values intersecting the view.
- Rationale: the reference must not share the code under test; `IntervalIndex::query` and the overlay's own culling
  ("rectangles are culled to the list's extent") are exactly what the plant breaks.
- Note: a note whose rectangle is clipped but present counts as drawn; `noteRect` gives width at least 1 pixel.
- Each missing item is classified: onset before the view's first tick (`vp.firstTickAtX(0)`) is `bench.missing_crossing`,
  otherwise `bench.missing_note`.

## R4 Windows that really cross
- Decision: `crossingWindows(scene, 16, 16)`: window k (0..15) at zoom whole-song/16 with `scrollX` placing its left
  edge at tick `(2k + 1) * endTick / 32`; 1,600 x 512. `withSustainedNotes` centres planted note k (8 bars) on the same
  tick, so each window has a crossing note by construction; the stress song's three whole-song pedal notes (pad track,
  start 0, src/pianoroll/stress.cpp) cross every window as well.
- Rationale: deterministic and simple; an earlier choice (the 16 longest notes) was dropped because the pedal notes are
  the longest and share one start, which would repeat one window.
- The bench still refuses a window with no crossing reference note (`bench.no_crossing_note`).

## R5 Song and proposal
- Decision: `withSustainedNotes(const Composition&, std::size_t count = 16, int bars = 8)` copies the song and adds
  `count` notes of `bars` bars on the song's first track, note k centred on tick `(2k + 1) * endTick / (2 * count)`,
  with distinct pitches; `benchProposalCandidate(const Composition& base, std::uint64_t seed, 1000, 1000, 1000)` returns a
  candidate (added notes, removed notes, changed pitch +1/start +1 beat) chosen with a seeded `SplitMix64`-style
  generator over note indices; `diffProposal(base, candidate)` gives the overlay.
- Rationale: the stress fixture stays untouched (fingerprint), and the proposal hits all three hatch kinds everywhere.

## R6 The plant
- Decision: `StartCullPlant : ProductFrameRenderer` in the test: `prepare` runs the product prepare, then keeps its own
  copy of the product draw list with every Ghost, GhostEdge, Active and Overlay rectangle removed whose note (scene item
  or proposal place) starts before `vp.firstTickAtX(0)`, as a start-window culling shortcut would; `draw` executes the
  copy and `drawList()` returns it (the product renderer's list is private and stays untouched).
- Rationale: models "fast culling that drops sustained crossing notes" exactly; must fail with `bench.missing_crossing`.
