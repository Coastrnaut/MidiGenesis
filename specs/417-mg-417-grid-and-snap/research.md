# Research: MG-417 Grid and snap

Full notes: docs/round3/research/grid-and-snap.md. Sources: S562, S563.

## Decision 1: Positions from indices, per bar

- Decision: position k of bar b = barStart(b) + floor(k * num / den) with num/den the reduced exact step; positions
  restart at each bar start.
- Rationale: tuplet steps are often not whole ticks (480/7); repeated addition of a rounded step accumulates error.
  Computing from the index keeps every position within one tick of the exact rational value and identical every
  time (no drift). DAWs offer straight, triplet, quintuplet and septuplet grids (S563) and per-bar meter changes.
- Alternatives: floating-point steps (non-deterministic rounding); global grid ignoring bar lines (7/8 bars would
  not start on the grid).

## Decision 2: Absolute snapping with a per-gesture override

- Decision: nearest grid position (ties earlier) of the pressed note's start or end; Alt inverts snapping for the
  gesture (S562).
- Rationale: exact, predictable, idempotent. Ableton's offset-keeping magnet (S562) preserves feel but makes the
  final position depend on the original offset; quantize covers putting notes on the grid.
- Alternatives: magnet with offset; snapping each selected note independently (would distort chords).

## Decision 3: Quantize as preview then one edit

- Decision: read-only preview (changes list, overlay, summary), then one Timing edit through the EditSink.
- Rationale: start/end/strength options are standard (S562, S563); preview before commit avoids mistakes (existing
  S505 guidance used in MG-414).
