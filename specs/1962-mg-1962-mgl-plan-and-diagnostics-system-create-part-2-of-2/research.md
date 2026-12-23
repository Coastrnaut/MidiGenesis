# Research: MG-1962

## R1 - Which lengths count as whole bars for a theme with an upbeat
- Decision: accept when the length after the upbeat is whole bars (the anacrusis convention: the upbeat stands before bar 1)
  or when the whole length is whole bars (the printed-music convention: the last bar is shortened by the upbeat).
- Rationale: the first fixes the reported false warning; the second keeps every theme that had no finding before without
  one, so no old plan gets a new warning.
- Alternatives: only the first (would add warnings to themes that lint clean today); counting the upbeat into the first bar
  (what the rule does now, the defect).

## R2 - Where the upbeat length comes from
- Decision: from the motif resolution's upbeatItems (the same items the bar-line rule and the compiler use).
- Rationale: one definition of the upbeat in lint and compile (MG-1478).

## R3 - Message for a pickup theme still warned
- Decision: "... lasts X whole notes after its U upbeat, which is not ..."; the hint counts after the upbeat.
- Rationale: names what the rule measured; no MG-750 fixer reads the bar_sum message (fixedCodes() has no bar_sum entry).
