# Specification Analysis Report: MG-2213

Read-only cross-check of spec.md, plan.md and tasks.md against the constitution (3.1.0). Recorded by the speckit-analyze step.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | spec.md FR-004, tasks.md T005/T007 | "the studio says the change was cancelled" relies on the calling panel showing the apply() error (the harmony lane shows "Not committed: ..."). | Keep; T007 asserts the harmony lane status text contains "Cancelled". |
| C1 | Coverage | LOW | spec.md Edge Cases (keyboard, Escape) | Escape/default button are set in mainwindow.cpp but the studio test drives the hook, not the box. | Add a small slot that builds the box through the same helper and checks default and escape buttons and accessible names. |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 listing of three lock forms | yes | T001, T003, T004, T008 |
| FR-002 item content | yes | T003, T004, T008 |
| FR-003 warning before commit, buttons, default, Escape | yes | T005, T006, T007 (+C1) |
| FR-004 Cancel unchanged | yes | T005, T007, T009 |
| FR-005 Change anyway identical | yes | T007 |
| FR-006 no prompt when empty | yes | T010 |
| FR-007 every edit route | yes | T005 (document edit path), T007 (harmony lane), T009 (direct apply) |
| FR-008 core listing | yes | T001, T003 |
| SC-001..SC-004 | yes | T004, T007-T010 |

**Constitution alignment**: no issue (listing in Qt-free core; human control; accessibility named).

**Unmapped tasks**: none.

**Metrics**: 8 requirements, 4 success criteria, 12 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

**Next actions**: proceed to implement; fold C1 into T006/T007 by building the box in a helper the test can call.
