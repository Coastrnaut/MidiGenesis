# Specification Analysis Report: MG-2384

(Output of `/speckit-analyze`, 2026-12-22; read-only over spec.md, plan.md, tasks.md; saved as the record of the step.)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | tasks.md T009 | "the MG-223 test and the catalogue fixture test" are not named by regex | Use `test_motif_transforms` and `test_catalog` |
| I1 | Inconsistency | LOW | spec Input vs Assumptions | the input text speaks of "eight forms"; the spec reads them as the eight phrase forms (research R1) | Kept; the reading is recorded in Assumptions and R1 |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 masking | Yes | T003, T004, T005 | |
| FR-002 inversion, axis range | Yes | T003, T004, T005 | |
| FR-003 retrograde | Yes | T003, T004, T005 | |
| FR-004 locks | Yes | T004, T005 | MG-223 lock guard |
| FR-005 refusals | Yes | T004, T005 | |
| FR-006 alias list, 17 builders | Yes | T006, T007, T008 | |
| FR-007 normalised lookup, family | Yes | T007, T008 | |
| FR-008 no catalogue change | Yes | T003, T009 | not in transformCatalog() |
| FR-009 tests and planted faults | Yes | T001, T005, T008, T010 | |
| SC-001..SC-004 | Yes | T005, T008, T010 | |

**Constitution Alignment Issues:** none (Qt-free mg_core, locks fail closed, fixtures preserved, offline).

**Unmapped Tasks:** T002 (core-step-dropped rows) is a governance obligation of the gate's core filter.

**Metrics:** 9 FRs, 4 SCs, 10 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

**Next Actions:** only LOW findings; proceed to `/speckit-implement`.
