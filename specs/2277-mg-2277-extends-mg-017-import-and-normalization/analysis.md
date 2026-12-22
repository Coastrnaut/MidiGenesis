# Specification Analysis Report: MG-2277

(Output of `/speckit-analyze`, 2026-12-22; read-only over spec.md, plan.md, tasks.md; saved as the record of the step.)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | tasks.md T002 | mg_core collects module sources by glob (src/CMakeLists.txt), so "add to the source list" may need no edit | At implement, confirm the glob picks the file up; no CMake edit if so |
| U2 | Underspecification | LOW | tasks.md T008 | The core-step-dropped row is conditional; tests under tests/analysis are in the Qt-free core build and `backlog.*` is outside the gate's core filter | The row is needed; add it at implement |
| I1 | Inconsistency | LOW | spec.md scenario 2 vs plan | Scenario 2 names 6/8; the plan's test summary names 4/4 | T007 covers both |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 set opening key | Yes | T003, T007 | |
| FR-002 set opening meter | Yes | T004, T007 | |
| FR-003 nothing moves | Yes | T005, T007 | every tick compared |
| FR-004 re-anchor or refuse | Yes | T005, T007 | |
| FR-005 invalid input refused | Yes | T003, T004, T007 | |
| FR-006 change report | Yes | T006 | |
| FR-007 nothing runs by itself | Yes | T001 | no caller in core; the window wiring is the split (T010) |
| FR-008 importer revert fails | Yes | T007, T009 | |
| FR-009 meter range | Yes | T004 | |
| FR-010 assumed key becomes declared | Yes | T003, T007 | |
| SC-001..SC-004 | Yes | T007, T009 | |

**Constitution Alignment Issues:** none (Qt-free core, integer ticks, fail-closed refusals, test against independent bytes).

**Unmapped Tasks:** T010 maps to the spec's split assumption.

**Metrics:** 10 FRs, 4 SCs, 10 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

**Next Actions:** only LOW findings; proceed to `/speckit-implement`.
