# Research: MG-3051

## R1 Where the stream comes from
- Decision: the per-track stream is `root(seed).substream("regen:" + StableId)` (edit.cpp ~646); the strategy is the track's recorded engine or a role default; neither reads the track or section name. The test asserts this rather than assuming it.

## R2 Planted name-keyed variant
- Decision: a test-local wrapper calling `regenerateRegion` with `spec.seed ^ fnv1a(track.name)`; across a rename it yields different notes, so the rename oracle must fail on it.
- Alternative: patch the product to read names under a flag; rejected (product code for a test only).

## R3 Comparison
- Decision: fresh notes per track = notes inside [startBar, endBar) after regeneration, compared as (start, duration, pitch, velocity) sorted by start then pitch; ids ignored.

## R4 Reseed variation
- Decision: the planted bass part uses a role default with randomness (the bass engine), 4 bars, so seeds 7 and 8 differ; the test asserts they differ and fails loudly if a chosen engine is deterministic.
