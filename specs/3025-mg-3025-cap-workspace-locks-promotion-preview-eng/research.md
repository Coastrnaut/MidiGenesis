# Research: MG-3025

## R1 Position
- Decision: `TimeMap::positionAt(start)` of that side's own score and `formatPosition` ("bar.beat.tick", 1-based bar and beat); length = `duration` ticks.
- Rationale: the MG-513 position already used by the CLI; per-side maps follow the clarification.
- Alternative: one map for both sides; rejected (a meter change in the candidate would misplace the after side).

## R2 Conflicts
- Decision: `diffEnvelopes(baseEnvelope, targetHeadEnvelope).notes` by note id, intersected with the preview's `notes` by note id; each conflict keeps both NoteChanges' kind and fields.
- Rationale: same diff and same base the preview already uses; only notes (clarification).
- When the target head equals the base the target diff is empty; `targetCompared` is true whenever a target was read.

## R3 Text
- Decision: `detailText()` new; `text()` unchanged so r8_208 keeps passing.
