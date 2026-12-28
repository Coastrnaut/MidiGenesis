# Tasks: The paid test client books what the answering model costs

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/booking-and-refusals.md](contracts/booking-and-refusals.md)

**Boxes**: a box is ticked only from an outside reader's written report or a test log, with its source named (tick rule). The author leaves them open and says here in words what is written.

**Limits**: nobody starts the paid client by hand (FR-019). Stand-ins only; no provider, no real key store. No build before the lead's word.

## Phase 1: Before the code

- [ ] T001 An outside reader reads this folder and writes a report; what it finds is settled in spec.md, plan.md and here
- [ ] T002 An outside reader decides the boxes of checklists/requirements.md and checklists/money.md
- [ ] T003 MG-5240 (feat/mg-5240-limits-count-enough) has passed, or its last commit is still the base of this branch

## Phase 2: User Story 1 - The books show what an answer cost (P1)

**Goal**: spend file, journal, run total and key amount hold what the answering model costs.

**Independent test**: `test_real_validation_budget`

- [ ] T004 [US1] Add the answers "another dearer model", "a cheaper model", "a model without a known price", "a cheap model with a prompt above its price limit", "one good count", "an error that isn't on the closed list" and the run through a key ring to the probe in tests/tools/real_validation.h and tests/tools/real_validation.cpp (test part only)
- [ ] T005 [US1] Write `booksTheAnsweringModel` in tests/qt/test_real_validation_budget.cpp: each row of FR-001 with the amount worked out by hand, read from the spend file, the journal, the run's limit (`--allowance-usd`) and the key ring file; also `price_unknown` (FR-001, FR-002, FR-004)
- [ ] T006 [US1] Write `anErrorThatIsNotFreeKeepsItsWorstCase` there: a rate error with another status than 429 keeps the worst case in the journal, a 429 books 0 in the journal and the worst case in the spend file, and the start check accepts both files (FR-003)
- [ ] T007 [US1] Run the tests of T005 and T006 on the commit with only the tests; keep the red log with its commit
- [ ] T008 [US1] Fill `driverPrices` with every confirmed price without a prompt limit and the asked model's price in tests/tools/real_validation.cpp (research.md R1)
- [ ] T009 [US1] Write `bookedFor` and use it in `WireGuard::send` for the spend file, the run total and the journal; add `price_unknown` (FR-001 to FR-005)
- [ ] T010 [US1] Give `journalSettle` the booked amount; 0 only when the kind and the closed list both say so (FR-003)

## Phase 3: User Story 2 - Two programs change the key ring and nothing is lost (P1)

**Goal**: every change is made to the file as it is now, under one lock.

**Independent test**: `core.key_ring_file`

- [ ] T011 [US2] Declare `HeldKeyRing`, `holdKeyRing`, `kKeyRingLockWait` (5 seconds) and `KeyRingSession::followFile` in include/midigenesis/ai/key_ring.h with bodies in src/ai/keys/key_ring.cpp that lock nothing yet
- [ ] T012 [US2] Write tests/ai/multikey/key_ring_file_check.cpp and register `core.key_ring_file` in tests/ai/multikey/multikey.cmake: scenarios 1 to 6 of User Story 2; two threads and two programs with 200 changes each (SC-002); two spellings of one path; a file that doesn't exist yet; a program that ends while it holds the lock (FR-006 to FR-009, FR-011)
- [ ] T013 [P] [US2] Write tests/cli/studio/keys/key_ring_busy_check.cpp, registered as `cli.mg5239_busy_key_ring`, and add to tests/cli/studio/keys/test_keys_panel.cpp: a busy file changes nothing, leaves no new secret behind and shows the text of the contract; showing the ring doesn't wait (FR-008, FR-010, FR-011)
- [ ] T014 [US2] Run T012 and T013 on the commit with only the tests; keep the red log
- [ ] T015 [US2] Write the lock, the reading and the comparison in src/ai/keys/key_ring.cpp; each changing action of the session starts with them; a failed step in reserve, settle or credit used up stops the session (FR-006 to FR-009)
- [ ] T016 [US2] Let `ensureRing` in tests/tools/real_validation.cpp follow the file; a stopped session ends the run with exit 3 (FR-007 to FR-009)
- [ ] T017 [US2] Hold the file in `keys add`, `caps`, `import`, `remove` and `terms` in src/cli/studio/studio_keys.cpp (FR-006, FR-010)
- [ ] T018 [US2] Hold the file in the three actions of src/gui/keys_panel.cpp (FR-006, FR-010)

## Phase 4: User Story 3 - No option of the paid client reaches a key without a record (P1)

**Goal**: the tests show by themselves that a key can't be reached without a record.

**Independent test**: `test_real_validation_authz`

- [ ] T019 [US3] Write `noSafeLookingOptionReachesAKey` in tests/qt/test_real_validation_authz.cpp: every command, every safe-looking option alone and in pairs, with and without a share, without a record and without practice answers; for each 0 key store reads, 0 key files opened, 0 connections, 0 requests, safety stop not used (FR-014, FR-015, SC-003)
- [ ] T020 [US3] Write there `everyOptionIsSortedHere`: every option of the program is in the list of safe-looking ones or in the list of the others, and every command is in the table (FR-016); and the control that both counters count (FR-017)
- [ ] T021 [US3] Change `switchesTakeYesOrNoOnly` there: `--preflight yes` on `resume` and `resolve` ends with 3
- [ ] T022 [US3] Run T019 to T021 on the commit with only the tests; keep the red log: `--preflight yes` with a share is stopped only by the safety stop
- [ ] T023 [US3] Let `authorizationGate` in tests/tools/real_validation.cpp ask for a Claude record at `--preflight yes` without practice answers, before anything else can let the run through (FR-014)
- [ ] T024 [P] [US3] Correct the key check line in docs/lab/engineering/runs/cli-backend-runbook.md: it needs `--authorization`

## Phase 5: User Story 4 - "Wait and try again" reserves today's price (P2)

**Goal**: never less than the old estimate at today's price.

**Independent test**: `core.failover_policy_standalone`

- [ ] T025 [US4] Declare `PauseResolution::prices` in include/midigenesis/workspace/provider_pause.h
- [ ] T026 [US4] Add to tests/core_standalone/failover_policy_check.cpp: price up, price down, stored input dearer, no price, over the limit, a request that never had a price, retained tokens taken over; the pause stays open after each refusal (FR-012, FR-013)
- [ ] T027 [US4] Run T026 on the commit with only the tests; keep the red log
- [ ] T028 [US4] Reserve the amount of FR-012 in src/workspace/provider_pause.cpp, refuse with `ws.pause.price`, take over the retained tokens; adapt tests/workspace_qt/test_provider_budget_sqlite.cpp if its request has a price (FR-012, FR-013)

## Phase 5b: User Story 5 - Without the money lock nothing is sent (P1)

**Goal**: a lock that can't be made ends the run before a key is read (ruling 466).

**Independent test**: `test_real_validation_authz`, `test_real_validation_budget`

- [ ] T037 [US5] Declare `testing::setLockThatFails` in tests/tools/real_validation.h: the money lock or the run lock gets a name that no system can make; the client's own paths unchanged
- [ ] T038 [US5] Write `withoutTheMoneyLockNoKeyIsRead` in tests/qt/test_real_validation_authz.cpp: every command that may use Claude, the key check included, with a fitting record; exit 3, the sentence, 0 keys, 0 key files, 0 requests, safety stop not used; the same lines with a good lock reach the safety stop; dry run, offline, local model and giving up go on (FR-021, FR-023, SC-007)
- [ ] T039 [US5] Write `theMoneyLockFailsInTheMiddle` and `aCorrectionNeedsTheMoneyLock` in tests/qt/test_real_validation_budget.cpp: the second request isn't sent, reserved or booked, and the third neither; the files of a correction keep their bytes, also when only the run lock can't be made; and `moneyLock` in tests/qt/fs/fsc_records.cpp (`fullsong.fsc_money_lock`): a whole practice run ends with exit 3 (FR-022, FR-023)
- [ ] T040 [US5] Add to tests/ai/multikey/key_ring_file_check.cpp a key ring file whose lock can't be made: `keyring.lock_failed` and its sentence, nothing changed, the run stops (FR-023)
- [ ] T041 [US5] Run T038 to T040 on the commit with only the tests; keep the red log
- [ ] T042 [US5] In tests/tools/real_validation.cpp let `SpendLock` say whether it holds the lock, ask it at every use, add `spendLockGate` after `authorizationGate`, and tell busy from failed in `RingRunLock` (FR-021 to FR-023)

## Phase 6: Together

- [ ] T029 Syntax check of every changed .cpp in the quick pool, after gate 10 has ended
- [ ] T030 Build `mg_core_tests`, `mg_qt_tests` and `mg_studio_tests` on the lead's word; run the line of quickstart.md; keep the log (SC-001 to SC-006)
- [ ] T031 Write one patch for each of FR-001, FR-006, FR-009, FR-012, FR-014, FR-021 and FR-022 outside the repository, one more for `price_unknown`, and check only that each can be applied (FR-020)
- [ ] T032 Run the planted faults, after the owner has agreed; each turns its test red (FR-020)
- [ ] T033 An outside reader compares the new words with contracts/booking-and-refusals.md and hands the list to the owner (FR-018)
- [ ] T034 An outside reader converges this folder with the code after the last change and adds what is missing as tasks
- [ ] T035 The gate with this feature is green, `test_real_validation_connect` among its tests (SC-005)
- [ ] T036 The engineering lead decides about the ban, after this feature has passed (FR-019)

## Order

- Phase 1 comes first. Phases 2, 4 and 5 don't depend on each other. Phase 2's run through a key ring (T004, T005) uses the ring as it is today and holds after Phase 3 too.
- In each phase the tests are one commit, the change is the next one.
- Phases 2 to 4 all touch tests/tools/real_validation.cpp, so one agent does them in turn. T013 and T024 can be done beside them.
- The first useful parts are Phase 4 and Phase 5b: the ban waits for them.

## Notes on progress

- 2026-12-27: written by the author of this branch; not read by an outside reader yet.
