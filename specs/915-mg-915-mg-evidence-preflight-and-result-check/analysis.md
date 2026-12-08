# Specification Analysis Report: MG-915

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-07).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec.md SC-004, tasks.md T015 | SC-004 wants a non-Windows build to report not_supported, but evidence.r7_endpoint_poller is described only as the Windows self-test | At implement, make the test accept outcome not_supported as the expected result off Windows (Linux CI job) and record it in T015 |
| U2 | Underspecification | LOW | spec.md FR-005, contracts/runner-cli.md | Exit 3 for an unreadable result file appears only in the contract | Acceptable: contract is authoritative for exits; mention in equivalence.md |
| A1 | Ambiguity | LOW | research.md D3 | "reusing the offline probe's Observer layer where it fits" is vague | Decide at T015; record the reuse or the reason not to in equivalence.md |
| C1 | Coverage | LOW | spec.md FR-011 | No task for "Python stays unchanged" | Constraint only; checked by the merge diff (no change under scripts/experiments) |

**Coverage Summary**

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 | yes | T006-T009 | |
| FR-002 | yes | T009 | |
| FR-003 | yes | T008 | |
| FR-004 | yes | T009 | |
| FR-005 | yes | T010-T011 | |
| FR-006 | yes | T010, T012 | |
| FR-007 | yes | T013 | |
| FR-008 | yes | T014-T015 | |
| FR-009 | yes | T004 | |
| FR-010 | yes | T003, T014 | separate poll target |
| FR-011 | n/a | - | constraint (C1) |
| FR-012 | yes | T005, T016 | |
| SC-001..003 | yes | T006, T010, T013 | |
| SC-004 | yes | T015 | see U1 |
| SC-005 | yes | T017 | |

**Constitution alignment**: no conflict (Qt-free and network-free mg_evidence kept; offline; planted inputs only).
**Unmapped tasks**: none (T001-T002 setup).

**Metrics**: 12 FR + 5 SC; 17 tasks; coverage 100% of buildable requirements; ambiguity 1; duplication 0; critical 0.

**Next actions**: no CRITICAL issue; implement after G7b and MG-914 land, applying U1 and A1 during T015.
