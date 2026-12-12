# Specification Analysis Report: MG-1083j

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md FR-005, SC-003; tasks.md T009 | SC-003 and US2 ask for a planted product value per new method family; FR-005 and T009 plant only in the new `power` group | At implement, T009 plants one value per new family: association (spearman estimate), proportion effects (odds ratio estimate) and power (design effect value); existing plants stay |
| U1 | Underspecification | LOW | data-model.md design_effect | icc refusal range [-1, 1] is an oracle-side input rule; the product may accept others | Keep as an oracle refusal only; parity inputs stay inside the range |
| C1 | Coverage | LOW | spec.md FR-008, FR-009 | Covered by T007 and T013 only through prose | No change |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | yes | T003, T004, T005 | |
| FR-002 | yes | T002, T006, T008 | |
| FR-003 | yes | T002, T009, T011 | |
| FR-004 | yes | T009 | |
| FR-005 | yes | T009, T010 | see I1 |
| FR-006 | yes | T011, T013 | |
| FR-007 | yes | T012 | |
| FR-008 | yes | T007 | |
| FR-009 | yes | T013 | |
| SC-001 | yes | T012 | |
| SC-002 | yes | T008 | |
| SC-003 | yes | T011 | see I1 |
| SC-004 | yes | T013 | |

**Constitution Alignment Issues:** none (C++/CMake only, no new Python, mg_core untouched, evidence recorded).

**Unmapped Tasks:** T001 (setup: reading list, supports FR-001 independence), T014 (targeted tests).

**Metrics:** 9 FR + 4 SC = 13 requirements; 14 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

**Next Actions:** no CRITICAL issues; proceed to implement applying I1 in T009.
