# Research: Song report section source and deltas (MG-1514)

## Section of a note

- Decision: The 1-based N of the trace placement `s<N>.` (written, take and derived notes all carry the root placement).
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Tick ranges from markers (fails for edge notes that sound in the next section).

## Position from section start

- Decision: Note start minus the section's start tick; section starts from the builder's marker meta events in order (kind 6), else the first section start 0.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Bars times metre (metre can change).

## Engine

- Decision: derivation non-empty (DERIVE `s<i>.d<j>` or LAYER `L<j>`).
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Counting literal takes as engine (they are written by hand or by the model).

## Note identity for deltas

- Decision: build both charts on the written grid (ExpandOptions.writtenGrid, MG-3671) and compare (lane, position from
  the section start, pitch, length); velocity is not compared.
- Rationale: the builder draws timing looseness and loudness spread from one random stream in note order, so one added
  note would shift every later note's timing and velocity and show false deltas in untouched sections.
- Alternatives considered: the delivered build (false deltas); comparing velocity (false deltas from the spread).
