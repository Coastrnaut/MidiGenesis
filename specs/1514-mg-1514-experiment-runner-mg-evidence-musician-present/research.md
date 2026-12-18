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
