# Tasks: Workspace recovery report (MG-3054)

**Input**: specs/3054-mg-3054-cap-workspace-locks-workspace-recovery-report-eng/ (spec, plan, research, data-model, contracts/recovery-report.md, quickstart)

**Tests**: requested (SC-001..SC-003). Feature test regex: `^backlog\.mg_3054\.` (also rerun `^core\.workspace_recovery_standalone$` unchanged)

**Splits**: **MG-3054-gui** (the studio recovery dialog in src/gui/document.cpp shows `recoveryReportText`; studio window slot). No task here touches src/gui.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/workspace/startup_recovery.h (RecoveryScan, scanRecovery, recoverSession), include/midigenesis/workspace/envelope.h (`envelopeHash`), include/midigenesis/workspace/service.h (Snapshot, CheckpointInfo, `branches()`) and tests/core_standalone/workspace_recovery_check.cpp (how it plants a dirty session and runs Recover)

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/workspace/recovery_report.h with `RecoveryReport` per data-model.md (condition, reasons, recovered, branch name and id, head id, sequence, createdAt ms, headIsBranchHead, contentMatches, matches, failedChecks, outside: draft 0 or 1, interrupted task ids, active task ids, pending decision count) and the four functions of contracts/recovery-report.md; mg_core, no Qt, no network
- [ ] T003 Create src/workspace/recovery_report.cpp: `recoveryReport` reads `service.branches()`, finds the record whose id equals `scan.head.branch.id`, sets headIsBranchHead = (record.head == scan.head.revision.id), contentMatches = (`envelopeHash(scan.head.envelope)` == `scan.head.revision.envelopeHash`), failedChecks "head_not_branch_head", "content_differs" in this order only when failed; fills outside items from scan.checkpoint->draft, scan.interruptedTasks, scan.activeTasks, scan.pendingDecisions; writes nothing

## Phase 3: User Story 1 - recovered equals last committed (P1)

**Independent test**: `backlog.mg_3054.ac01_recovered_equals_last_committed`.

- [ ] T004 [US1] Add `recoveryReportText` (contract text form, UTC ISO-8601 with milliseconds, "does not match: <checks>" on a mismatch, "nothing was changed" when recovered is false) and `recoveryReportJson` ("schema": "mg.ws.recovery_report/1", every data-model field) in src/workspace/recovery_report.cpp
- [ ] T005 [US1] Create tests/core_standalone/recovery_report_check.cpp mode `recovered`: a MemoryWorkspaceStore workspace with 3 committed versions, a checkpoint with a draft, one task left running (dirty, as workspace_recovery_check does); `recoverSession`, then `recoveryReport(..., true)`: matches, head sequence is the 3rd version, draft 1, interrupted 1, active 0; a second build gives byte-identical JSON; prints `recovery_report_check: OK recovered`

## Phase 4: User Story 2 - clean reopen (P2)

**Independent test**: `backlog.mg_3054.ac01_clean_reopen_report`.

- [ ] T006 [US2] Mode `clean` in tests/core_standalone/recovery_report_check.cpp: a closed session; `scanRecovery` then `recoveryReport(..., false)`: matches, nothing outside, text says nothing was changed; also a read-only case on the dirty workspace without Recover lists the running task as active; a workspace with no checkpoint matches and repeats the scan's note in reasons; a workspace with one version committed after the close checkpoint (dirty) still matches with that newest version as head; prints `recovery_report_check: OK clean`

## Phase 5: Planted rejection

- [ ] T007 Add `checkRecoveryReport` in src/workspace/recovery_report.cpp: recompute both checks from service and scan; fail with `ws.recovery_report.mismatch` when the report's matches or failedChecks differ
- [ ] T008 Mode `planted` in tests/core_standalone/recovery_report_check.cpp: (a) scan copy whose head is `snapshotAt(version 2)`: failedChecks == ["head_not_branch_head"]; (b) scan copy whose head envelope has one note moved one tick: failedChecks == ["content_differs"]; for each, a report copy with matches forced true is rejected by `checkRecoveryReport` and the real report accepted; prints `recovery_report_check: OK planted`

## Phase 6: Registration and polish

- [ ] T009 Register in tests/workspace_saving.cmake: `mg_test_program(mg_core_tests recovery_report_check core_standalone/recovery_report_check.cpp)`, link mg_core, `mg_apply_flags`, tests `backlog.mg_3054.ac01_recovered_equals_last_committed` (recovered), `backlog.mg_3054.ac01_clean_reopen_report` (clean), `backlog.mg_3054.ac01_planted_mismatch_rejected` (planted), each PASS_REGULAR_EXPRESSION `recovery_report_check: OK <mode>`
- [ ] T010 Add honesty-reasons and core-step-dropped rows if the core filter drops the new tests; re-configure (new sources), build through the build token; run `ctest -R "^backlog\.mg_3054\.|^core\.workspace_recovery_standalone$"`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010.

## Parallel opportunities

T006 and T007 touch different files after T005.

## Implementation strategy

MVP: T002-T005 (the recovered-equals check), then the clean and read-only cases, then the oracle and planted cases. The GUI display is MG-3054-gui.
