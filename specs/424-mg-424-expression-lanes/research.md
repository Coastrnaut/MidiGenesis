# Research: MG-424 Expression lanes

Sources S616, S617 (docs/research/sources.json; notes in docs/round3/research/expression-lanes.md).

## Reserved controllers

- Decision: Use the production export's `isReservedController` (0, 32 bank select; 6, 38 data entry; 96-101 increment/decrement, NRPN, RPN; 120-127 channel mode) as the only policy, and limit lanes to 0..119.
- Rationale: S616 defines these numbers as bank select, RPN/NRPN data and parameter selection and channel mode messages, which are not continuous expression and can change instrument state; one authority keeps editing and export consistent.

## Sustain values

- Decision: Sustain lane writes only 0 or 127, thresholding drawn values at 64.
- Rationale: S616: values <= 63 are off, >= 64 on.

## Drawing on the grid

- Decision: Lines are drawn as points on the roll's grid (one beat without snapping), replacing the lane's points in the drawn span; Alt erases.
- Rationale: S617 describes controller envelopes for numbers up to 119 drawn as steps or breakpoints, with grid-quantized envelope drawing; replacing within the span keeps redraws idempotent.
- Alternatives: Freehand per-pixel points (unbounded event counts); breakpoint editing (later).

## Edit path

- Decision: A separate expression edit with its own sink entry (default refusal) rather than overloading NoteEdit; articulation as a note edit kind.
