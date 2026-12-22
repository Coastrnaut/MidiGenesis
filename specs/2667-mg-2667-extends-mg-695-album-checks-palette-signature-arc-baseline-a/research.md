# Research: MG-2667

## R1 Graded metric definition
- Decision: exact share, GM-family share, distance = 1 - exact, over pitched parts with notes.
- Rationale: transparent and reproducible from the stored programs; matches the existing palette check's notion of a
  pitched part (role not Drums/Percussion, channel != 9), adding the "holds notes" condition used by `album check`.
- Alternatives: timbre embedding or audio features (out of scope, no audio); weighting by note count (less readable).

## R2 Which inputs
- Decision: the album revision's song versions via the album service's export inputs, as `album check`.
- Rationale: one source of song versions; clarification Q3.

## R3 False positive rate
- Decision: test-only on planted inputs (clarification Q2): rate = tracks flagged by the existing palette check / in-palette
  tracks, 0 of 5 expected.

## R4 Rounding
- Decision: values are doubles printed by the canonical JSON writer; tests compare with a 1e-9 tolerance in C++ and
  exact strings for the simple quarter values in CMake.
