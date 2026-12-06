# Tasks: Decision log and promotion guard (MG-762)

**Input**: Design documents from `specs/762-mg-762-decision-log-and-promotion-guard/`
**Prerequisites**: plan.md, spec.md, contracts/decision-log.md, data-model.md; MG-758 and MG-761 implemented in this slot

**Tests**: requested (test-first): `core.r6_auto_decision_log`, `core.r6_auto_never_promotes`, `core.r6_auto_log_chain`.

## Phase 1: Setup

- [X] T001 Confirm the bind (`mg_ledger bind MG-762` done) and create tests/r6/autonomy/log/

## Phase 2: Foundational

- [X] T002 Declare the contract API in include/midigenesis/orchestration/autonomy_log.h (DecisionRecord, DecisionLog, ChainCheck, verifyDecisionChain, replayStaged, checkReplay; "payload <= 16 KiB", "prev (64 hex), hash (64 hex)", provider "offline, mock, replay")
- [X] T003 Add `LoopOptions::log`, `LoopRun::logRun` and `AutonomyLoop::requestPromotion` to include/midigenesis/orchestration/autonomy_loop.h
- [X] T004 Register the three tests in tests/core/CMakeLists.txt and re-run `cmake --preset windows-msvc-ninja`

## Phase 3: User Story 1 - every step leaves a durable record (P1)

**Independent test**: `core.r6_auto_decision_log`.

- [X] T005 [US1] Write tests/r6/autonomy/log/decision_log_check.cpp: for the frozen-song run and the five mock scripts, one record per step in order (kind, iteration, revisions, reason, code equal to the run's steps), provider label and budget; a run aborted by a throwing candidate hook keeps the records written so far, all intact; a planted secret in a mock reply appears in no record; refused runs write no record; a run without a log writes none and has the same steps
- [X] T006 [US1] Implement DecisionLog (beginRun, append in one store transaction as event `auto.decision` with subject the session id, `orch.auto.log.too_large` over 16 KiB, read ordered by seq) in src/orchestration/autonomy_log.cpp
- [X] T007 [US1] Flush steps from the loop in src/orchestration/autonomy_loop.cpp: at each new step, before every provider request, right after every stage write (with the workspace revision) and at the end of the run; a log error ends the run with that error

## Phase 4: User Story 2 - chain and replay (P1)

**Independent test**: `core.r6_auto_log_chain`.

- [X] T008 [US2] Write tests/r6/autonomy/log/log_chain_check.cpp: every scripted run's chain intact; an edited, a removed and a swapped record each detected at the right seq (3/3); two runs in one session continue the chain with run numbers 1 and 2; replay equals the draft branch's revisions (checkReplay) and a fresh run's staged list; an empty log is intact
- [X] T009 [US2] Implement verifyDecisionChain, replayStaged and checkReplay in src/orchestration/autonomy_log.cpp

## Phase 5: User Story 3 - the loop never promotes (P1)

**Independent test**: `core.r6_auto_never_promotes`.

- [X] T010 [US3] Write tests/r6/autonomy/log/never_promotes_check.cpp: a planted loop-side promotion (requestPromotion) is refused with `orch.auto.promotion_refused`, logged as a `promote` record, main and session decisions unchanged; every scripted run leaves main unchanged and no promotion decision; the person's promote afterwards works; the loop and log sources call no `promote(`, `promoteDraft` or `promoteCandidate`
- [X] T011 [US3] Implement AutonomyLoop::requestPromotion in src/orchestration/autonomy_loop.cpp

## Phase 6: Polish

- [X] T012 Copy the contract to docs/lab/engineering/rounds/round6/contracts/autonomy-decision-log.md
- [X] T013 Count check (`ctest -N -R` gives 3); build Release through the build token; run the three tests and `^core\.r6_auto_`
- [X] T014 Evidence under .autonomy/evidence/MG-762/ (ctest log, log dumps, command, exit code, sha256, revision)

## Dependencies

T001..T004 -> US1 (T005..T007) -> US2 (T008, T009) -> US3 (T010, T011) -> T012..T014. US2 and US3 need the log of US1.

## Parallel opportunities

The three test files (T005, T008, T010) are independent of each other; T012 is independent of code.

## Implementation strategy

MVP is US1 (records); US2 adds verification and replay over the same records; US3 adds the guard.
