# Tasks: Workspace recovery report (MG-3054)

**Input**: specs/3054-mg-3054-cap-workspace-locks-workspace-recovery-report-eng/ (spec, plan, research, data-model, contracts/recovery-report.md, quickstart)

**Tests**: requested (SC-001..SC-003). Feature test regex: `^backlog\.mg_3054\.` (also rerun `^core\.workspace_recovery_standalone$` unchanged)

**Splits**: the window part (FR-006) is MG-5377. No task here touches src/gui.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/workspace/startup_recovery.h (RecoveryScan, scanRecovery, recoverSession), include/midigenesis/workspace/envelope.h (`envelopeHash`), include/midigenesis/workspace/service.h (Snapshot, CheckpointInfo, `branches()`) and tests/core_standalone/workspace_recovery_check.cpp (how it plants a dirty session and runs Recover)

## Phase 2: Foundational

- [x] T002 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3054.ac01_clean_reopen_report, 1af310c7ef; read: reads-night-2.md section 28) Create include/midigenesis/workspace/recovery_report.h with `SongRecoveryReport` per data-model.md and the four functions of contracts/recovery-report.md; `RecoveryScan::unreadableSessions` in startup_recovery.h and .cpp; mg_core, no Qt, no network
- [x] T003 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3054.ac01_clean_reopen_report, 1af310c7ef; read: reads-night-2.md section 28) Create src/workspace/recovery_report.cpp: `recoveryReport` reads the branch's newest version and the scan's version again from the store; failedChecks in the order of FR-005; `newerVersion` in a read-only open; the kept items of FR-003; writes nothing

## Phase 3: User Story 1 - recovered equals last committed (P1)

**Independent test**: `backlog.mg_3054.ac01_recovered_equals_last_committed`.

- [x] T004 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3054.ac01_clean_reopen_report, 1af310c7ef; read: reads-night-2.md section 28) [US1] Add `recoveryReportText` (contract text) and `recoveryReportJson` ("schema": "mg.ws.recovery_report/1", every data-model field) in src/workspace/recovery_report.cpp
- [ ] T005 [US1] Before T002: create tests/core_standalone/recovery_report_check.cpp mode `recovered`: 3 versions, a checkpoint with a draft, one running task, a moved note that was never saved; look without Recover ("Opened", 1 active), then `recoverSession` and the report: version 3, its note is the saved one, draft key, 1 interrupted, the unsaved edit listed; no draft text; a second build gives identical JSON; nothing written

## Phase 4: User Story 2 - clean reopen (P2)

**Independent test**: `backlog.mg_3054.ac01_clean_reopen_report`.

- [x] T006 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3054.ac01_clean_reopen_report, 1af310c7ef; read: reads-night-2.md section 28) [US2] Mode `clean`: after a close the match and nothing kept, although the checkpoint holds an empty bundle; with a draft it is listed; a version stored after the close is the head; read-only with a newer version; a list of 200 says "at least 200"; no checkpoint; an unreadable session

## Phase 5: Planted rejection

- [x] T007 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3054.ac01_planted_mismatch_rejected, 1af310c7ef; read: reads-night-2.md section 28) Add `checkRecoveryReport` in src/workspace/recovery_report.cpp: recompute both checks from service and scan; fail with `ws.recovery_report.mismatch` when the report's matches or failedChecks differ
- [ ] T008 Mode `planted`: (a) head = version 2: ["head_not_branch_head"]; (b) one note moved one tick in the scan's copy: ["content_differs"]; a report claiming a match is refused by `checkRecoveryReport`; (c) the stored score damaged after the scan: an error, no report

## Phase 6: Registration and polish

- [x] T009 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3054.ac01_clean_reopen_report, 1af310c7ef; read: reads-night-2.md section 28) Register in tests/workspace_saving.cmake: `mg_test_program(mg_core_tests recovery_report_check core_standalone/recovery_report_check.cpp)`, link mg_core, `mg_apply_flags`, tests `backlog.mg_3054.ac01_recovered_equals_last_committed` (recovered), `backlog.mg_3054.ac01_clean_reopen_report` (clean), `backlog.mg_3054.ac01_planted_mismatch_rejected` (planted), each PASS_REGULAR_EXPRESSION `recovery_report_check: OK <mode>`
- [ ] T010 Re-configure (new sources), build through the build token; run `ctest -R "^backlog\.mg_3054\.|^core\.workspace_recovery_standalone$"`
- [ ] T011 Planted faults in the program, each to be seen red: the scan's copy instead of the version read from the store (red: planted c); count the checkpoint's bundle as a draft when it is empty (red: clean); "Recovered" without Recover (red: recovered, clean) Seen so far (closeout/logs-group-2/README.md, section 2): the three tests were red only against an empty copy, which is no proof; their faults are section 11 of closeout/plants-ready.md

## Dependencies

T001 -> T005, T006, T008 (tests first) -> T002 -> T003 -> T004 -> T007 -> T009 -> T010 -> T011.

## Parallel opportunities

T006 and T007 touch different files after T005.

## Implementation strategy

MVP: T002-T005 (the recovered-equals check), then the clean and read-only cases, then the check and the planted cases.
