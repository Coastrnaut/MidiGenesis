# Converge: MG-4933

2026-12-25, by the author, from the code (nothing built yet). An outside reader converges after the shared build.

| Item | Code | Test | Gap |
|------|------|------|-----|
| FR-001, FR-002, AC 1, AC 2 | src/orchestration/song_outcome.cpp missingPartOf, partLines, partsJson | core.full_song_missing_parts caseStaleBars | not run |
| FR-003, AC 3, edge cases | partLines groups by the other part; sharedBars | same | not run |
| FR-004 | fields and words only with shared bars | caseStaleBars (overlap), caseText | not run |
| FR-005 | parallel_roles.cpp and the stages are unchanged | the other song outcome tests | not run |

Product caller: `runFullSongWorkflow` -> `recordMissingParts` -> `missingPartOf`. Findings by reading: 0. The line waits for the owner (T007).

Known limits: a normal full song doesn't meet this conflict (spec, Clarifications), so the test plants it through the real merge. A part that
clashes with two others names the first one only, as the merge records it.
