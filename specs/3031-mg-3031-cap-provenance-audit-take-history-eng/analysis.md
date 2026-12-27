# Specification Analysis Report: MG-3031

(Output of `/speckit-analyze`, 2026-12-22; read-only over spec.md, plan.md, tasks.md; saved as the record of the step.)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| E1 | Coverage | MEDIUM | spec FR-006, tasks T007/T009 | the new CLI verb's exit codes are not exercised by any test (T009 runs only the existing factory CLI tests) | in T004/T006 also run nothing extra; instead add a CLI case to the existing factory CLI script only if cheap, otherwise record that the exit mapping is covered by review and the interface index |
| U1 | Underspecification | LOW | spec Edge Cases (unreadable record) | the test composition in SC-001 omits the unreadable case | cover it in T004 as an extra attempt |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 order | Yes | T003, T004 | |
| FR-002 one-of | Yes | T002-T004, T010 | |
| FR-003 codes | Yes | T003, T005 | |
| FR-004 link integrity | Yes | T005, T006 | |
| FR-005 read only | Yes | T004 | byte-identical check |
| FR-006 CLI + exits | Yes | T007 | see E1 |
| FR-007 test + fault | Yes | T001, T010 | |
| FR-008 scope stated | Yes | T002 (toJson scope), T007 | |
| SC-001..003 | Yes | T004, T006, T010 | |

**Constitution Alignment Issues:** none.

**Unmapped Tasks:** none (T008 serves the CLI interface rule of the project).

**Metrics:** 8 FRs, 3 SCs, 10 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

**Next Actions:** no critical findings; proceed to `/speckit-implement`, handling E1 (exit codes through a CLI case in the test program by calling the verb's function is not possible from mg_core; record in T009 notes) and U1 inside T004.
