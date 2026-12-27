# Research: MG-2277

## R1 What "without changing timing" means
- Decision: every note start/length, tempo tick and later event tick is equal before and after; bar numbers may change.
- Rationale: bar numbers are notation; ticks are timing (clarification Q3).

## R2 How later events are re-anchored
- Decision: take each event's tick in the old map and find the bar that starts at that tick in the new map; refuse if
  the tick falls inside a bar.
- Alternatives: keep the bar number (moves the event in time: rejected, it is the planted control).

## R3 Meter validation
- Decision: reuse the TimeMap's own rule (numerator 1..64, denominator a power of two <= 64 dividing 4 x PPQ), catching
  its exception and returning `notation.bad_meter`.
- Alternatives: a second copy of the rule (could drift).

## R4 Chords
- Decision: chord events stay as imported and the change list says so (spec Assumptions).

## R5 Atomicity
- Decision: work on a copy of the song; assign it back only after every check passes.
