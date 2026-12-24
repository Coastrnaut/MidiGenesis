# Research: MG-3375

## R1 Reuse MG-2039's walk
- Decision: one walker for both the totals and the segments.
- Rationale: FR-003 (segments add up to the totals) holds by construction; the chord-at-tick and chord-tone rules stay
  the onset reading's.
- Alternatives: a second walk (two copies of the cut rules could drift).

## R2 Opt-in flag
- Decision: `--segments`, as MG-2632's `--baseline` and MG-1055's `--findings`.
- Rationale: the adherence fixtures and the frozen E29 output stay byte-identical (FR-004).

## R3 Count over segments
- Decision: count covered segments (Clarifications Q2).
- Rationale: a note over two chords makes two judgements; counting notes would need a rule for a split verdict.

## Places (moved from spec.md)

- The time-weighted share: src/analysis/chord_fit_span.cpp.
