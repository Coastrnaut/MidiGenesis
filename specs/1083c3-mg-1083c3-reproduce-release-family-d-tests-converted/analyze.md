# Specification Analysis Report: MG-1083c3

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | MEDIUM | tasks.md T003 | NAME `evidence.r7_repro_*` does not match evidence.r7_release. The name is recorded for diagnostics only (MG_R7_CONVERTED_TESTS, specs/966 registration contract), so nothing breaks. | Use a name listing all three tests in T003 (resolved in implement). |
| F2 | Underspecification | LOW | plan.md, tasks.md T013 | Restoring the in-tree mutant uses `git checkout` of one file, which is a working-tree overwrite of the agent's own uncommitted edit. | Commit repro_harness.cpp before T013 so the restore only drops the mutant. |
| F3 | Coverage | LOW | spec §FR-002 | The helper assertions mapped are only those reached from the r7 checks; the helpers' own CTest cases were mapped by MG-970/971. | Say so in the map headers. |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | yes | T003, T014 | |
| FR-002 | yes | T006, T008, T010 | |
| FR-003 | yes | T005, T007, T009 | |
| FR-004 | yes | T001, T011, T012, T013 | |
| FR-005 | yes | T002 | |
| FR-006 | yes | T004 | hb::PipelineRoot |
| FR-007 | yes | T015, T016 | |
| FR-008 | yes | T016, T017 | protected files untouched; holdout-name scan in T017 |
| SC-001..004 | yes | T011, T012, T013, T016, T017 | |

**Constitution Alignment Issues:** none (I, II, V, VI, VII pass; no product code touched).

**Unmapped Tasks:** none.

**Metrics:** requirements 12 (8 FR, 4 SC); tasks 17; coverage 100%; ambiguities 0; duplications 0; critical 0.

**Next actions:** no critical issue; proceed to implement with F1..F3 applied during implementation.
