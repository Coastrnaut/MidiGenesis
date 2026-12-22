# Research: MG-3073

## R1 Tonic ending

- Decision: assert the last chord of each candidate parses with root = key tonic (G) and is the tonic triad "G",
  and `tonicEnding` is true; with the last chord locked, bar 4 stays "D" and `tonicEnding` is false.
- Rationale: planProgressions replaces the last chord with the tonic symbol unless bar n is kept, and computes
  `tonicEnding` from the last chord's root.

## R2 Kept bars and reasons

- Decision: planted MGL `HARMONY main { G | [ Em | C ] x2 | Am | C | D ; LOCK BAR 6 }` over one 8-bar section (each section restarts its harmony, so two 4-bar sections would never reach bars 5-8),
  plus a state chord lock on chord index 6 (bar 7).
- Rationale: buildContext keeps group bars ("lies inside a repeat group"), MGL lock spans ("inside an MGL harmony
  lock range") and spans holding a locked chord ("holds a locked chord (bar N)"); the rationale lists "bar N kept:
  <reason>" for each.
- Alternatives: lock a section (not asked by AC-1).

## R3 Pivot

- Decision: modulation G major -> D major at bar 3; assert `pivot` non-empty, the proposed harmony bar 2 equals it,
  and its pitch classes are in both scales (theory::findScale intervals from each tonic).
- Rationale: modulationProposal puts the pivot at bar - 1 unless kept.

## R4 Planted faults

- Decision: (a) remove the tonic replacement of the last bar; (b) remove the repeat-group reason; (c) drop the pivot
  edit. Local, reverted.
