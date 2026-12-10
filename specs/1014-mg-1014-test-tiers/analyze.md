# Analyze: MG-1014 test tiers

Run 2026-12-09 through /speckit-analyze on spec.md, plan.md, tasks.md (+ research, data model, contract); constitution
1-VII checked.

| ID | Category | Severity | Location | Finding | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | spec.md SC-003 vs research R3, tasks T002 | SC-003 counted 5 refusals at configure; after R3 there are 6 configure refusals plus the paid-command refusal in the reconciliation | Fixed: SC-003 now lists the 6 configure refusals and the reconciliation refusal (7 of 7) |
| I2 | Inconsistency | MEDIUM | tasks.md T013 | SC-006 base "first commit's parent" would include MG-1011..1013 changes on the shared branch | Fixed: base is the commit just before T005 |
| U1 | Underspecification | LOW | tasks.md T011, spec FR-007 | VS-family tier presets cannot be run by agents (VS builds are gate-only) | Fixed: T011 requires `ctest --list-presets` to list all 12; running them is the gate's job |
| U2 | Underspecification | LOW | tasks.md T001 | Gate task without a file path | Accepted: T001 is the MG-1007 start condition, it changes no file |
| A1 | Ambiguity | LOW | spec Assumptions (disposition reference) | Disposition id existence is not checked here | Accepted: checked by the audit tooling (F24/F05), stated in Assumptions |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001, FR-002 | T002, T005, T007 |
| FR-003, FR-004 | T002, T005 |
| FR-005 | T002, T005, T007 |
| FR-006 | T002, T007, T011 |
| FR-007 | T010, T011 |
| FR-008 | T003, T005, T009 |
| FR-009 | T002, T007, T011 |
| FR-010 | T003, T008, T009 |
| FR-011, FR-012 | T013 |
| SC-001..SC-005 | T002, T003, T011, T012 |
| SC-006 | T013 |

Constitution: no conflicts (V test-first: T002-T004 before T005; VI: SKIPPED never a pass, disabled tests never passed).
Metrics: 12 FR, 6 SC, 14 tasks, coverage 100%, ambiguities 1 (accepted), duplications 0, critical 0.
Next: implement after the lead's MG-1007-done message.
