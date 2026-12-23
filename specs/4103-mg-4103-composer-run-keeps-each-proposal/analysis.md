# Specification Analysis Report: MG-4103

Artifacts: spec.md, plan.md, tasks.md (with research.md, data-model.md, contracts/composer-answers.md, quickstart.md),
constitution 3.1.0. Read-only analysis, 2026-12-22, fix/mg-4103-composer-keeps-each.

## Findings

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec FR-002, plan step 3, research R3 | A proposal stored during the run may later be dropped by the end-of-run review (a conflict with another role's proposal); the spec does not say what happens to its stored candidate. | In T007: a stored candidate whose proposal the review does not keep is withdrawn at the end with the review's reason; after a crash (no review) every stored candidate stays listed. Name it in converge. |
| U2 | Underspecification | MEDIUM | research R3, tasks T001 | How one collected proposal becomes a candidate score without staging it is still to be read. | Keep T001 first; T006 waits for it. |
| I1 | Inconsistency risk | LOW | plan step 2 | Writing through a second store connection while the GUI thread's service is open: the GUI side must see the new candidates when the run ends. | T005 checks the folder at the third request (fresh read) and the list after the run; T014 runs the MG-611 durable loop tests, which already write this way. |
| C1 | Coverage | LOW | spec Edge Cases (cancel) | No task tests cancellation during a run. | Covered by the same hook path (answers before the cancel are already stored); name it in converge, or add a slot if cheap. |
| C2 | Coverage | LOW | spec FR-007 | Tools-on and offline runs unchanged: no new test. | Neighbours in T014 (test_composer_session, MG-611 durable loop tests). |

No constitution conflict: core stays Qt-free (the hook is a std::function), no resend on reopening, the Studio 2.0 rule
"pause billable work on save failure" is what AC-3 asks.

## Coverage Summary

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 stored before next request | Yes | T003, T004, T005, T006 | |
| FR-002 shown once, after the run | Yes | T005, T007 | U1 |
| FR-003 record names every request | Yes | T005 | |
| FR-004 reopen lists, sends nothing | Yes | T008, T009 | |
| FR-005 interrupted named; no resume | Yes | T008, T009 | |
| FR-006 storing failure stops sends | Yes | T003, T004, T010, T011 | |
| FR-007 others unchanged | Yes | T014 | C2 |
| FR-008 person's way, plant | Yes | T012, T013, T014 | |
| SC-001 | Yes | T005 | |
| SC-002 | Yes | T008 | |
| SC-003 | Yes | T010 | |
| SC-004 | Yes | T013, T014 | |
| US1/AC1, US1/AC2 | Yes | T005 | |
| US2/AC1 | Yes | T008 | |
| US3/AC1 | Yes | T010 | |

Unmapped tasks: T001, T002 (readings for R3/R4; serve FR-001 and FR-005).

## Metrics

- Requirements: 8 FR, 4 SC, 4 acceptance scenarios (16 keys); tasks: 14
- Coverage: 16 of 16 keys have at least one task
- Ambiguities: 0; duplications: 0; critical issues: 0

## Next Actions

No critical issue. Implement with U1's rule in T007; T001 and T002 first.
