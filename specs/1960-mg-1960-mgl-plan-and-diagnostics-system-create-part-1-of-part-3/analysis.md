# Specification Analysis Report: MG-1960

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | tasks.md T005; spec SC-003 | "notes identical with and without the alarm path" has no switch to turn the alarm off in a test. | Prove SC-003 by: the alarm only reads the built song (const) and appends a note; the test compares the song's MIDI bytes with the same plan compiled with GENRE removed and its genre-filled fields stated (no fill happens in the fixture), and existing goldens stay unchanged. |
| A1 | Ambiguity | LOW | tasks.md T006 | "a predicate that misses an above-edge ratio" names no planted form. | Plant two wrong rules in the test (">= edge" and "never") and assert the real helper disagrees with each on 0.97 / 1.0. |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | yes | T004 | |
| FR-002 | yes | T002, T004 | |
| FR-003 | yes | T002, T005 | |
| FR-004 | yes | T004, T005 | see U1 |
| FR-005 | yes | T002, T006 | |
| FR-006 | yes | T002 | band edge only |
| FR-007 | yes | T003, T008 | |
| FR-008 | yes | T006, T007 | see A1 |
| SC-001..SC-004 | yes | T005, T006, T008 | |

**Constitution Alignment Issues:** none (mg_core only, no Qt, offline, registered code, no grammar change).

**Unmapped Tasks:** T001, T009 (bookkeeping).

**Metrics:** 8 FR + 4 SC; 9 tasks; coverage 100%; ambiguity 1; duplication 0; critical 0.

## Next Actions

No critical issues: proceed to `/speckit-implement`, applying U1 and A1 in T005/T006.
