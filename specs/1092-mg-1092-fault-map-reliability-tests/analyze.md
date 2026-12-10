# Specification Analysis Report: MG-1092

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md US6, plan §12, tasks T018 | The process-tree kill is done by the test harness (job object / process group), so `process_tree` shows that killing a child tree leaves no grandchild under the harness's mechanism; the product's own cleanup evidence is `process_temp` (runCommand temp files). | Keep; state in the evidence file that `process_tree` proves the kill-tree mechanism the product tests use, and that `mg_job_run` (runOwnedTree, MG-987) keeps its own coverage named in the map. |
| U1 | Underspecification | MEDIUM | tasks T006, data-model.md | The required-id set is fixed in code; MG-1093 must add R8F40-AC04. | MG-1093's tasks extend the set and add its map rows (noted in data-model.md already). |
| I2 | Inconsistency | LOW | tasks T001, plan | RUN_SERIAL for crash_* and process_* appears only in tasks, not the plan. | Acceptable: timing-sensitive kill cases run serially to avoid false failures under load. |
| A1 | Ambiguity | LOW | spec.md US6 scenario 1 | "within a short bound" vs FR-008's 10 s. | FR-008 governs (10 s). |
| C1 | Coverage | LOW | spec.md SC-005 | 1,000 inputs is a sum over three cases; no single task owns the total. | T021 records the per-format counts and their sum in the evidence file. |

## Coverage Summary

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 map columns | yes | T005 | |
| FR-002 existing rows | yes | T005 | research.md R1 names |
| FR-003 map check | yes | T006, T007 | |
| FR-004 crash save | yes | T008-T010 | |
| FR-005 concurrency | yes | T011, T012 | |
| FR-006 write failure | yes | T013, T014 | |
| FR-007 malformed | yes | T015-T017 | |
| FR-008 process cleanup | yes | T018, T019 | |
| FR-009 family/temp | yes | T001, T003 | |
| FR-010 constraints | yes | T001, T003, T018 | |
| FR-011 defects as findings | yes | T023 | |
| SC-001..SC-006 | yes | T021 | counts in evidence |

**Constitution alignment**: no conflict (no Qt in mg_core use, no network, C++/CMake only, honest limits).

**Unmapped tasks**: none (T020-T022 are build/evidence).

**Metrics**: 11 FR + 6 SC; 23 tasks; coverage 100%; ambiguities 1; duplications 0; critical 0; high 0.

## Next actions

No CRITICAL or HIGH findings: proceed to `/speckit-implement`. I1 and C1 are handled in the evidence file (T021).
