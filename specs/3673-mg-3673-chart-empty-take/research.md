# Research: MG-3673 explicit empty TAKE

## R1: Grammar form
- Decision: `TAKE LANE preserve [order N k1..kN] empty`.
- Rationale: an explicit word cannot be produced by accident from an empty note list. Readers built before this feature refuse the line ("TAKE needs a lane and groups ..."), so it is never misread. Keeping the order clause keeps the lane's same-tick order in the other sections.
- Alternatives: a `mute` line route (rejected: research says it changes the path R7 measures and needs a dated amendment); a bare `TAKE LANE preserve` with no groups (rejected: too easy to produce by mistake, and not self-describing).

## R2: Version gate
- Decision: accepted only when the chart declares `CHART 3` or later (`ChartDoc::version >= 3`).
- Rationale: CHART 3 already exists (MG-3620), so no new version number is needed; CHART 2 and version-1 charts keep their exact grammar.
- Alternatives: a new CHART 4 (rejected: it is not needed, and it would make every caller migrate).

## R3: Builder behaviour
- Decision: no builder change. A preserve take already drops the lane's notes that start and end inside the section and keeps edge-crossing notes; with no notes the add loop does nothing.
- Rationale: reusing the same code path keeps the locked-note behaviour identical to a non-empty preserve take.

## R4: Request shape
- Decision: `empty: true`, with `notes` empty or absent, preserve mode required, and a revision base of CHART 3 or later. Refusal codes: `chart.write.empty` (shape) and `chart.write.version` (base version). An empty or missing `notes` without `empty` keeps `chart.write.notes`.
- Rationale: the refusal of an accidental empty list stays exactly as before.

## R5: Removal report
- Decision: `removed` as for every write, plus `emptied`: `{index, start, duration, pitch, velocity}` per removed note, with index counted from 1 in the order of the extraction (the section's editable notes in start order).
- Rationale: factory post-steps and the E1 coverage count need indices and onsets.
