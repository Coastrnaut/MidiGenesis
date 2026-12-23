# Research: MG-2116

## R1 Arc shape per section
- Decision: `sin(pi*x)` rising to the middle, the falling half floored at the arc value at the end of the first bar.
- Rationale: a plain `sin(pi*x)` returns to its lowest value at the section end, so a note late in the last bar could be softer
  than a first-bar note that is not on the downbeat; the floor makes "softest point in the first bar" hold for every note layout
  while keeping today's shape and size.
- Alternatives: a half sine rising over the whole section (no swell back, changes the musical shape); measuring only downbeats
  (weaker than the acceptance).

## R2 Byte identity when off
- Decision: no new random draw and no change in arithmetic when `sectionSpans` is empty or the note is outside every span.
- Rationale: the draws feed timing and gate too; any extra draw would change other notes.

## R3 Storage
- Decision: `velocityArc` written only when "section", as the MG-3496 and MG-1645 fields.
- Rationale: stored requests and old readers stay unchanged.

## R4 Metric interaction
- Decision: no metric or registry change; experiment-lane use waits on a research ruling ("needs research or owner ruling").
- Rationale: decision 325 and the owner's 2026-12-18 refusal of score-only velocity edits.
