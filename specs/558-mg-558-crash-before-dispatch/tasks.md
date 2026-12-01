# Tasks: MG-558 Crash before dispatch

**Input**: Design documents from `specs/558-mg-558-crash-before-dispatch/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/crash-harness.md, quickstart.md

**Tests**: requested (test-first; this feature is a test suite). Red log before the implementation is completed.

## Phase 1: Setup

- [X] T001 Create `tests/fault/` and `tests/fault_injection.cmake` (child `fault_dispatch_child`, QtTest `test_crash_before_dispatch`, RUN_SERIAL, offscreen environment, links mg_gui mg_workspace_qt mg_qtsupport) and include it from tests/CMakeLists.txt inside the Qt test block
- [X] T002 [P] Add the research note docs/round3/research/mg-558-crash-before-dispatch.md and sources S910..S913 in docs/research/sources.json and docs/research/source-register.md

## Phase 2: Foundational (shared harness, blocks all stories)

- [X] T003 Qt-free oracle in tests/fault/fault_oracle.h: `crashFingerprint` (MG-356 persistence fingerprint + versions + locks + locked notes + accountedMicros + ledgerRequests) and the violation functions `canonicalViolations`, `budgetViolations`, `transportViolations`
- [X] T004 Child support in tests/fault/fault_child_support.h: self-kill (`TerminateProcess`, exit code 9) after flushing, `ACK`/`READY` lines, transport attempt log (`transport.log`, one line per call), logging scripted adapter with an optional kill hook before the line, song project setup (Bass + locked Pad track + locked note, guided plain session, bass task, budget `crash-song`, consent ini in the folder), Claude-like chain through `ProviderFactory`
- [X] T005 Parent harness in tests/fault/fault_harness.h: `runToReady`, `runToSelfKill`, `transportAttempts`, `reopenInStudio` (StudioDocument::attachWorkspace, default Recover) with transport counters

## Phase 3: User Story 1 - never sent request (P1)

**Independent test**: K1 kill, studio reopen, never-sent classification, zero attempts, explicit Send sends once.

- [X] T006 [US1] Test slot `afterIntent` in tests/fault/test_crash_before_dispatch.cpp (written first; red log `.autonomy/evidence/MG-558/red.log`)
- [X] T007 [US1] Point `after-intent` in tests/fault/fault_dispatch_child.cpp
- [X] T008 [US1] Slot `explicitSendAfterIntent`: person's Send through a fresh chain adopting the open reservation -> exactly 1 attempt, accounted figure equals the charged ledger cost; agent decision refused

## Phase 4: User Story 2 - uncertain dispatch (P1)

**Independent test**: K2 and K3 kills, uncertain classification, unchanged budget, retry refused without acknowledgement.

- [X] T009 [US2] Slots `afterDispatchMark` and `inPipelineBeforeTransport` in tests/fault/test_crash_before_dispatch.cpp
- [X] T010 [US2] Points `after-dispatch-mark` (READY in the sender callback, permit unused) and `in-pipeline-before-transport` (adapter self-kill) in tests/fault/fault_dispatch_child.cpp
- [X] T011 [US2] Slot `explicitRetryAfterUncertain`: retry without acknowledgement refused (0 attempts); acknowledged retry sends exactly 1
- [X] T012 [US2] Repeated reopen sends nothing and changes no canonical state; read-only second reopen (store opened read-only) writes nothing

## Phase 5: User Story 3 - sensitivity (P2)

- [X] T013 [US3] Slot `sensitivity`: faulty startup that dispatches the never-sent intent (transport violation), person-less resolution of the request (canonical violation), an extra committed version (canonical violation), unlocking the Pad track (canonical violation); plus a scan of all child output for prompt text and user-profile paths (FR-011)

## Phase 5b: Finding F1 (startup recovery)

- [X] T017 Regression case `checkInFlightWithoutCheckpoint` in tests/core_standalone/workspace_recovery_check.cpp (red log `.autonomy/evidence/MG-558/red-startup-recovery.log`), then the fix in src/workspace/startup_recovery.cpp: a request still dispatched at open time whose task is still running makes the scan dirty with a plain reason (FR-013); a graceful close (task already uncertain) stays interrupted (core.workspace_journal_lifecycle_standalone); header contract updated

## Phase 6: Polish

- [X] T014 Build Release + run `ctest -R "^test_crash_before_dispatch$"`; core-only Release configure/build and `ctest --preset windows-msvc-core-release -R "^core\.(workspace_|resume_routing)"`; save logs in `.autonomy/evidence/MG-558/`
- [X] T015 Run `python -I scripts/research_check.py` and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`; save log
- [X] T016 Evidence summary `.autonomy/evidence/MG-558/summary.md` (kill points, counts, the K1 dual view of FR-012 (journal never sent, ledger reservation counted), limits: process-kill simulation, power cut owner-pending MG-351, scripted mocks)

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish. T002 parallel with everything. US1 and US2 share the child file
(sequential).

## Implementation strategy

MVP = US1 (K1 + explicit Send). The harness from Phase 2 is reused unchanged by MG-559..MG-562.

## Phase 7: Convergence

- [X] T018 Record the labelled evidence summary (kill points, counts, F1, limits) as the plain log .autonomy/evidence/MG-558/evidence.log instead of a Markdown report per T016 (partial)
