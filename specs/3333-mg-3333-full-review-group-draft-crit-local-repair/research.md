# Research: MG-3333

## R1 Which versions to compare
- Decision: after = the round's candidate revision; before = the previous kept round's candidate (same task and loop, record order), else the after version's first parent.
- Rationale: durable loop candidates are cumulative (MG-374) and saved on draft branches made from the loop's base (MG-329), so the first parent of the first candidate is the base; comparing successive candidates isolates each round.
- Alternatives: replaying the patch blob on the base needs the base project, which the round names only by token; rejected.

## R2 What counts as a change in the bars
- Decision: note diff by stable id (added, removed, changed by value), onset bar from the version holding the note; track filter by name for track slices.
- Rationale: the critic's slices are bars (1-based, `bars` long) and track names; ids are stable across MG-202 transactions.

## R3 "As requested"
- Decision: |deviationAfter| < |deviationBefore| from the round record.
- Rationale: the round's target is to shrink the cited deviation (MG-219); the record already holds both values.
