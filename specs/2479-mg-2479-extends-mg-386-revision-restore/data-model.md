# Data Model: MG-2479 (computed, never stored)

| Entity | Fields | Rules |
|---|---|---|
| PlaybackPosition | tick, playing | passed in and out unchanged |
| Audition | version (Snapshot), score, label, resumeAt, isHead | label "Listening to version N of B, saved T" (+ " (the current version)" when isHead) |
| AuditionEnd | head (Snapshot), score, resumeAt | head read at end time |
| BrowseState | headToken, branchId, undoDepth, position, versionCount (every branch), branchHeads (every branch id and head) | equality is the FR-001 oracle |
