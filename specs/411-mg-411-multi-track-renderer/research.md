# Research: MG-411 Multi-track renderer

Notes: docs/round3/research/multi-track-renderer.md. Sources paraphrased; design inputs only.

## Decision 1: Context tracks shown together with one foreground track

- Decision: all visible tracks are drawn in one roll; the active track is drawn last (foreground); context tracks are dimmed (MG-410 alpha) and outlined.
- Rationale: S501 (Logic Pro: notes of several regions shown and editable in one Piano Roll, each region marked in its colour, a tag counts selected notes per region) and S426 (Ableton: multi-clip editing with a foreground clip) show the established pattern.
- Alternatives: one roll per track (no context); all tracks equal weight (no clear edit target) - rejected.

## Decision 2: Stacking follows layer order, not style equality

- Decision: batches merge only within a track's run.
- Rationale: merging by style across tracks reorders paint when two tracks share a style (custom duplicates; palette repeats every 48 IDs), which would hide a front layer behind a back one.
- Alternatives: one batch per note (unbounded command count), sort by z per pixel (not possible in a batched list) - rejected.

## Decision 3: Identity derived from the draw list, not a new command field

- Decision: note identity from `RectCmd::noteId` + scene lookup.
- Rationale: keeps the MG-407 command log byte-identical (existing digests/fixtures), and the scene is the identity authority.
- Alternatives: add `trackId` to `RectCmd` (changes digest format) - rejected.

## Decision 4: Fixtures

- Decision: committed canonical text fixture (byte compare) + offscreen pixel oracle computed independently from the draw list by source-over compositing.
- Rationale: the text fixture detects any change of layering/identity; the pixel oracle checks the Qt backend actually shows it.
- Alternatives: committed PNG (platform font/AA variance, binary diff) - rejected.
