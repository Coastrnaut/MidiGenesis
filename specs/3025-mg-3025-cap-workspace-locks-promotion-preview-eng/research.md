# Research: MG-3025

## R1 Position
- Decision: `TimeMap::positionAt(start)` of that side's own score and `formatPosition` ("bar.beat.tick", 1-based bar and beat); length = `duration` ticks.
- Rationale: the MG-513 position already used by the CLI; per-side maps follow the clarification.
- Alternative: one map for both sides; rejected (a meter change in the candidate would misplace the after side).

## R2 Conflicts
- Decision: `stagePromotion` itself; its conflicts, reasons and order are taken over.
- Rationale: the preview must say what the promotion will do. The first plan (note changes on both sides) says the opposite for the same change on both sides, a lock on the target and one number on both sides (selective_merge.cpp, `decide`).
- Note numbers are those of the staged merge; they differ from the candidate's only for notes that get a new number.

## R3 Text
- Decision: `detailText()` new; `text()` unchanged so r8_208 keeps passing.
