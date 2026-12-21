# Research: MG-2542

## R1. Source of the tags
- Decision: `taskAnnotations` once per task.
- Rationale: it already returns the latest non-empty annotation of each candidate.
- Alternatives: `candidatesWithTag` per tag (many reads for one list).

## R2. Damaged annotation
- Decision: the task's candidates are listed without tags and the list carries a note, like unreadable sessions.
