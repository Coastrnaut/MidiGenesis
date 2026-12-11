# Specification Analysis Report: MG-1128

Run 2026-12-11 after /speckit-tasks (autonomous; remediations applied by the lead agent).

| ID | Category | Severity | Location(s) | Summary | Remediation (applied) |
|----|----------|----------|-------------|---------|-----------------------|
| C1 | Underspecification | MEDIUM | FR-001 (studio), T005 | no task said how the studio gets the plan limit | T005: the planner takes the limit from its caller; the studio keeps passing its derived plan limit, no studio change |
| E1 | Coverage gap | MEDIUM | Edge Cases (max-token stop with no text) | no test for "no continuation without text" | T006 adds the empty-text case: one `provider.max_tokens`, no continuation |
| F1 | Inconsistency | LOW | clarification "schema version" | aisong result.json had no schema field | fixed at plan time: the record gains `schema: mg.real.aisong/1` (spec FR-008 and clarification updated before the checklist) |
| U1 | Underspecification | LOW | US3 split | observability may split off | kept in this id; split allowed at implement (spec Assumptions, cycle-time rule 7) |

**Coverage**

| Requirement | Tasks |
|---|---|
| FR-001 | T003, T004, T005 |
| FR-002 | T003, T004 |
| FR-003, FR-003a | T006, T007 |
| FR-004 | T008, T009 |
| FR-005 | T008, T009 |
| FR-006 | T006, T007, T002 |
| FR-007 | T010, T011, T012 |
| FR-008 | T010, T012 |
| FR-009 | T009, T013, T014 |
| FR-010 | T003, T006, T008, T010, T014 |
| SC-001..005 | T003, T006, T008, T010, T014 |

**Constitution Alignment Issues:** none (Qt-free planner change; no new network use; no automatic resend; save and
reserve before send).

**Unmapped Tasks:** T001 (setup), T015 (hand-off to research).

**Metrics:** 11 FR + 5 SC; 15 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0.

**Next Actions:** ready for /speckit-implement after the experiments end (not on the frozen build).
