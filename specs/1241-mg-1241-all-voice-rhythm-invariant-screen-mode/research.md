# Research: All-voice rhythm-invariant screen mode

## R1 Which representations

- Decision: `interval` (rhythm sensitive) and `contour` (rhythm invariant) from MG-743, both transposition invariant,
  default n = 6, voices `all`.
- Rationale: interval finds near-literal copies in any voice; contour finds a copy whose rhythm changed. Reporting them
  apart tells the reader what kind of copy was found (AC-2).
- Alternatives: `onset` (pitch free) rejected: rhythm alone would flag unrelated melodies with a common rhythm (AC-3).
  A new pitch-only n-gram code rejected: MG-743 forbids a second n-gram implementation.

## R2 Containment direction

- Decision: shared / reference set size (`containmentBinA` with A = candidate, B = reference).
- Rationale: matches the MG-669 overlap definition; a short reference copied into a long song reaches 1.

## R3 Reference material in all_voice mode

- Decision: the CLI keeps the whole reference song (`ScreenSource::score`); inline references without a song are
  screened from a song built from their lines (one track per line).
- Rationale: a reference chord part carries voices the top line drops.

## R4 Test construction (AC-1, AC-2)

- Decision: a synthetic dev song (lead eighth-note line over a three-voice pad and bass) is planted with MG-675
  `inner_voice` and `re_rhythm` level 4; reference = the label's source notes; candidate = the planted notes, placed as
  the middle voice of a pad with an unrelated top voice (inner_voice) or alone (re_rhythm).
- Rationale: the MG-675 inner_voice output plants into a separate track whose top line the top screen sees; the pad
  construction is the AC-1 case "a reference melody placed in a pad's middle voice". Labels come from construction.
