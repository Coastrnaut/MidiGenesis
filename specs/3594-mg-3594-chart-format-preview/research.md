# Research: MG Chart format preview

No open unknowns; decisions come from the cited sources.

- **Decision**: version 1 names the three funk lenient readings of MG-3570 FR-003 and two whitespace rules.
  **Rationale**: these are the only lenient readings the reader implements (`src/mgl/chart_reader.cpp`, DECISIONS 12;
  `O` at 106 in the funk drum table); whitespace inside statements is already ignored by the tokenizer.
  **Alternatives**: wider canonicalisation (number spelling, case, line endings) rejected: not needed, more risk.
- **Decision**: equality = MG-3572 canonical listing plus event IDs.
  **Rationale**: it is the independent decoder the parity tool already trusts and covers every v2 equality field;
  event IDs catch a rewrite that keeps sound but moves identity. **Alternatives**: MIDI hash alone (rejected by Codex
  2e904db23).
- **Decision**: a mark after the length on a bracketed `M` chord is a proposal.
  **Rationale**: the funk builder drops it (`tokens` keeps `[..]` as one token, the tail is moved only when the token
  does not start with `[`); writing it where it counts changes a bend, which the owner's rule makes a proposal.
