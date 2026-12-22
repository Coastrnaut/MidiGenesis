# Analysis: MG-1291 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | MEDIUM | spec FR-006 ("output limit no larger than shown"); tasks T008 | No task enforced the output limit of the once scope | Fixed: `sendStarted` takes the request's maximum output and refuses `offer.limit_exceeded` above the offer (nothing marked used); T009 asserts it; contract updated |
| U1 | Underspecification | MEDIUM | plan Design; MG-828 `withdraw` | The new pending disclosure and the once scope across a withdrawn journey were not defined | Fixed: `withdraw` clears both (restored state has no pending disclosure and no once scope); T003 and T009 |
| E1 | Coverage | LOW | spec Edge Cases ("offline mode chosen: no offer") | No test step | Fixed: T009 adds `chooseOffline` then `offerCloud` returns no offer |

Coverage: FR-001 T003/T005; FR-002 T002; FR-003 T004; FR-004 T005 (order kept); FR-005 T006; FR-006 T007/T008;
FR-007 T009 (Automatic refusal unchanged); FR-008 T011/T012 (split); FR-009 T009/T010 and the constitution check;
FR-010 T009/T010. SC-001..003 T009. 10 FR, 12 tasks, 100% covered, 0 critical, 0 duplicates. Constitution: no conflict.

## Second run, before the build (2026-12-22)

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| E1 | Coverage | HIGH | FR-008 "every way", T006 | The batch of the provider studio sends on a recorded grant alone: after a switch the new recipient was not shown | T006 covers `sendBatch`; new T011 tests it |
| U1 | Underspecification | LOW | Assumptions | The AI verbs' request preview was not named as a way that already shows everything | Named beside Claude Code |

10 FR, 3 SC, 11 tasks, 0 critical, 0 unmapped tasks.
