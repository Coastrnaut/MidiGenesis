# Tasks: The paid test client books what the answering model costs

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/booking-and-refusals.md](contracts/booking-and-refusals.md)

**Boxes**: a box is ticked only from an outside reader's written report or a test log, with its source named (tick rule). The author leaves them open and says here in words what is written.

**Limits**: nobody starts the paid client by hand (FR-019). Stand-ins only; no provider, no real key store. No build before the lead's word.

## Phase 1: Before the code

- [x] T001 (`closeout/converge-5268.md` at c50f725a52; the reports are judge-5239-spec, converge-5239, converge-5239-2 and this one) An outside reader reads this folder and writes a report; what it finds is settled in spec.md, plan.md and here
- [x] T002 (`closeout/converge-5268.md`, section 6, at c50f725a52) An outside reader decides the boxes of checklists/requirements.md and checklists/money.md
- [x] T003 (`closeout/converge-5239-2.md` at 0699d74deb: MG-5240 is in gate 11, which is merged here) MG-5240 (feat/mg-5240-limits-count-enough) has passed, or its last commit is still the base of this branch

## Phase 2: User Story 1 - The books show what an answer cost (P1)

**Goal**: spend file, journal, run total and key amount hold what the answering model costs.

**Independent test**: `test_real_validation_budget`

- [x] T004 [US1] (`closeout/judge-5239-spec.md`; each answer is a row that ran in `mg5239-run/red3-test.log`, 4bd2f94794) Add the answers "another dearer model", "a cheaper model", "a model without a known price", "a cheap model with a prompt above its price limit", "one good count", "an error that isn't on the closed list" and the run through a key ring to the probe in tests/tools/real_validation.h and tests/tools/real_validation.cpp (test part only)
- [x] T005 [US1] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb; unchanged since) Write `booksTheAnsweringModel` in tests/qt/test_real_validation_budget.cpp: each row of FR-001 with the amount worked out by hand, read from the spend file, the journal, the run's limit (`--allowance-usd`) and the key ring file; also `price_unknown` (FR-001, FR-002, FR-004)
- [x] T006 [US1] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb; unchanged since) Write `anErrorThatIsNotFreeKeepsItsWorstCase` there: a rate error with another status than 429 keeps the worst case in the journal, a 429 books 0 in the journal and the worst case in the spend file, and the start check accepts both files (FR-003)
- [x] T007 [US1] (`closeout/judge-5239-spec.md`; `mg5239-run/red2-test.log`, 67a2e13183, and row by row `mg5239-run/red3-test.log`, 4bd2f94794) Run the tests of T005 and T006 on the commit with only the tests; keep the red log with its commit
- [x] T008 [US1] (`test_real_validation_budget`, the key's amount for another model: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/green1-test.log`, 4104f5dd16) Fill `driverPrices` with every confirmed price without a prompt limit and the asked model's price in tests/tools/real_validation.cpp (research.md R1)
- [x] T009 [US1] (`test_real_validation_budget`, `booksTheAnsweringModel`: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/green1-test.log`, 4104f5dd16) Write `bookedFor` and use it in `WireGuard::send` for the spend file, the run total and the journal; add `price_unknown` (FR-001 to FR-005)
- [x] T010 [US1] (`test_real_validation_budget`, `anErrorThatIsNotFreeKeepsItsWorstCase`: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/green1-test.log`, 4104f5dd16) Give `journalSettle` the booked amount; 0 only when the kind and the closed list both say so (FR-003)

## Phase 3: User Story 2 - Two programs change the key ring and nothing is lost (P1)

**Goal**: every change is made to the file as it is now, under one lock.

**Independent test**: `core.key_ring_file`

- [x] T011 [US2] (`closeout/judge-5239-spec.md`, at 67a2e13183) Declare `HeldKeyRing`, `holdKeyRing`, `kKeyRingLockWait` (5 seconds) and `KeyRingSession::followFile` in include/midigenesis/ai/key_ring.h with bodies in src/ai/keys/key_ring.cpp that lock nothing yet
- [x] T012 [US2] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb; these scenarios are unchanged since) Write tests/ai/multikey/key_ring_file_check.cpp and register `core.key_ring_file` in tests/ai/multikey/multikey.cmake: scenarios 1 to 6 of User Story 2; two threads and two programs with 200 changes each (SC-002); two spellings of one path; a file that doesn't exist yet; a program that ends while it holds the lock (FR-006 to FR-009, FR-011)
- [x] T013 [P] [US2] (`closeout/judge-5239-spec.md`, at 67a2e13183; both tests are unchanged since) Write tests/cli/studio/keys/key_ring_busy_check.cpp, registered as `cli.mg5239_busy_key_ring`, and add to tests/cli/studio/keys/test_keys_panel.cpp: a busy file changes nothing, leaves no new secret behind and shows the text of the contract; showing the ring doesn't wait (FR-008, FR-010, FR-011)
- [x] T014 [US2] (`closeout/judge-5239-spec.md`; `mg5239-run/red2-test.log`, 67a2e13183, and `mg5239-run/red3-test.log`, 4bd2f94794) Run T012 and T013 on the commit with only the tests; keep the red log
- [x] T015 [US2] (`core.key_ring_file`: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/green1-test.log`, 4104f5dd16) Write the lock, the reading and the comparison in src/ai/keys/key_ring.cpp; each changing action of the session starts with them; a failed step in reserve, settle or credit used up stops the session (FR-006 to FR-009)
- [x] T016 [US2] (`closeout/converge-5239-2.md` at 0699d74deb: `fullsong.fsc_money_lock`, green in `mg5239-run/green5-test.log`, 392d9c8998, and `mg5239-run/green6-test.log`, 0699d74deb, never seen red because that part was right before; unchanged since) Let `ensureRing` in tests/tools/real_validation.cpp follow the file; a stopped session ends the run with exit 3 (FR-007 to FR-009)
- [x] T017 [US2] (`cli.mg5239_busy_key_ring`: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/green1-test.log`, 4104f5dd16) Hold the file in `keys add`, `caps`, `import`, `remove` and `terms` in src/cli/studio/studio_keys.cpp (FR-006, FR-010)
- [x] T018 [US2] (`gui.r6_keys_panel`: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/green1-test.log`, 4104f5dd16) Hold the file in the three actions of src/gui/keys_panel.cpp (FR-006, FR-010)

## Phase 4: User Story 3 - No option of the paid client reaches a key without a record (P1)

**Goal**: the tests show by themselves that a key can't be reached without a record.

**Independent test**: `test_real_validation_authz`

- [x] T019 [US3] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb; unchanged since) Write `noSafeLookingOptionReachesAKey` in tests/qt/test_real_validation_authz.cpp: every command, every safe-looking option alone and in pairs, with and without a share, without a record and without practice answers; for each 0 key store reads, 0 key files opened, 0 connections, 0 requests, safety stop not used (FR-014, FR-015, SC-003)
- [x] T020 [US3] (`closeout/judge-5239-spec.md`, at 67a2e13183; unchanged since) Write there `everyOptionIsSortedHere`: every option of the program is in the list of safe-looking ones or in the list of the others, and every command is in the table (FR-016); and the control that both counters count (FR-017)
- [x] T021 [US3] (`closeout/judge-5239-spec.md`, at 67a2e13183; unchanged since) Change `switchesTakeYesOrNoOnly` there: `--preflight yes` on `resume` and `resolve` ends with 3
- [x] T022 [US3] (`mg5239-run/red3-test.log`, 4bd2f94794: "resume --preflight yes (share): only the safety stop of this test ended it"; the same for `resolve` and `connect`, and with `--dry-run yes` beside it for `fullsong`, `bench`, `aisong` and `production`) Run T019 to T021 on the commit with only the tests; keep the red log: `--preflight yes` with a share is stopped only by the safety stop
- [x] T023 [US3] (`closeout/judge-5239-spec.md`; `mg5239-run/red2-test.log`, 67a2e13183; unchanged since) Let `authorizationGate` in tests/tools/real_validation.cpp ask for a Claude record at `--preflight yes` without practice answers, before anything else can let the run through (FR-014)
- [x] T024 [P] [US3] (`closeout/judge-5239-spec.md`, at 67a2e13183; unchanged since) Correct the key check line in docs/lab/engineering/runs/cli-backend-runbook.md: it needs `--authorization`

## Phase 5: User Story 4 - "Wait and try again" reserves today's price (P2)

**Goal**: never less than the old estimate at today's price.

**Independent test**: `core.failover_policy_standalone`

- [x] T025 [US4] (`closeout/judge-5239-spec.md`; `mg5239-run/red2-test.log`, 67a2e13183; unchanged since) Declare `PauseResolution::prices` in include/midigenesis/workspace/provider_pause.h
- [x] T026 [US4] (`closeout/judge-5239-spec.md`; `mg5239-run/red2-test.log`, 67a2e13183; unchanged since) Add to tests/core_standalone/failover_policy_check.cpp: price up, price down, stored input dearer, no price, over the limit, a request that never had a price, retained tokens taken over; the pause stays open after each refusal (FR-012, FR-013)
- [x] T027 [US4] (`closeout/judge-5239-spec.md`; `mg5239-run/red-us34-test.log`, ccea1ae325; again in `mg5239-run/red3-test.log`, 4bd2f94794) Run T026 on the commit with only the tests; keep the red log
- [x] T028 [US4] (`closeout/judge-5239-spec.md`; `mg5239-run/red2-test.log`, 67a2e13183; unchanged since) Reserve the amount of FR-012 in src/workspace/provider_pause.cpp, refuse with `ws.pause.price`, take over the retained tokens; adapt tests/workspace_qt/test_provider_budget_sqlite.cpp if its request has a price (FR-012, FR-013)

## Phase 5b: User Story 5 - Without the money lock nothing is sent (P1)

**Goal**: a lock that can't be made ends the run before a key is read (ruling 466).

**Independent test**: `test_real_validation_authz`, `test_real_validation_budget`

- [x] T037 [US5] (`closeout/judge-5239-spec.md`, at 67a2e13183; unchanged since) Declare `testing::setLockThatFails` in tests/tools/real_validation.h: the money lock or the run lock gets a name that no system can make; the client's own paths unchanged
- [x] T038 [US5] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb; unchanged since) Write `withoutTheMoneyLockNoKeyIsRead` in tests/qt/test_real_validation_authz.cpp: every command that may use Claude, the key check included, with a fitting record; exit 3, the sentence, 0 keys, 0 key files, 0 requests, safety stop not used; the same lines with a good lock reach the safety stop; dry run, offline, local model and giving up go on (FR-021, FR-023, SC-007)
- [x] T039 [US5] (`closeout/judge-5239-spec.md`, at 67a2e13183; these three are unchanged since) Write `theMoneyLockFailsInTheMiddle` and `aCorrectionNeedsTheMoneyLock` in tests/qt/test_real_validation_budget.cpp: the second request isn't sent, reserved or booked, and the third neither; the files of a correction keep their bytes, also when only the run lock can't be made; and `moneyLock` in tests/qt/fs/fsc_records.cpp (`fullsong.fsc_money_lock`): a whole practice run ends with exit 3 (FR-022, FR-023)
- [x] T040 [US5] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb; this part of the file is unchanged since) Add to tests/ai/multikey/key_ring_file_check.cpp a key ring file whose lock can't be made: `keyring.lock_failed` and its sentence, nothing changed, the run stops (FR-023)
- [x] T041 [US5] (`closeout/judge-5239-spec.md`; `mg5239-run/red2-test.log`, 67a2e13183; again in `mg5239-run/red3-test.log`, 4bd2f94794) Run T038 to T040 on the commit with only the tests; keep the red log
- [x] T042 [US5] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) In tests/tools/real_validation.cpp let `SpendLock` say whether it holds the lock, ask it at every use, add `spendLockGate` after `authorizationGate`, and tell busy from failed in `RingRunLock` (FR-021 to FR-023)

## Phase 5c: Ruling 469 - after another model's answer, a missing amount, another share's file (P1)

**Goal**: no limit counts too little after an answer that nobody expected.

**Independent test**: `test_real_validation_budget`, `fullsong.fsc_other_model`, `fullsong.fsc_missing_amount`, `fullsong.fsc_damaged_share`, `core.key_ring_file`

- [x] T043 [US1] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb; unchanged since) Change `booksTheAnsweringModel` in tests/qt/test_real_validation_budget.cpp to one data row for each case, so that every row is seen red by itself; amounts at the highest known price; new rows one good count of a dearer, a cheaper and an unknown model, a cheaper asked model with an answer without a known price, and an answer of a dearer model that broke off; rows that were right before are named "guard" (FR-001, FR-025). The same for `anErrorThatIsNotFreeKeepsItsWorstCase`
- [x] T044 [US1] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb; both tests are unchanged since) Write `theRunStopsAfterAnotherModelsAnswer` there: three requests, a dearer model, one without a known price, no name on a real connection; one request sent, the answer kept, both names, the amount and "cost unknown" in the text; a cheaper model and the asked model go on (FR-024, FR-025, SC-008); and `otherModel` in tests/qt/fs/fsc_records.cpp (`fullsong.fsc_other_model`): a whole practice run ends with exit 3
- [x] T045 [US2] (`closeout/converge-5239-2.md` at 0699d74deb: its new form is T059, red in `mg5239-run/red5-test.log`, 69dca78e4a, green in `mg5239-run/green6-test.log`, 0699d74deb; both tests are unchanged since) Write `aDearAnswerWhileTheKeyListIsBusy` there: the key list held, and its lock not to be made; the `key_missing` line, the reservation on the key, the text with key and amount and without "nothing was changed"; and `missingAmount` in tests/qt/fs/fsc_records.cpp (`fullsong.fsc_missing_amount`): the next run is refused while the list is held, before a key is read, and books the amount afterwards, once, also for another share's line (FR-026, FR-027, FR-029, SC-009)
- [x] T046 [US2] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) Add to tests/ai/multikey/key_ring_file_check.cpp: `setExtraRecord` is called before and after the file is changed, only above the reservation; the texts of a run before and after a request (FR-026, FR-029)
- [x] T047 [US2] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb; both tests are unchanged since) Write `anotherSharesFileCantBeRead` in tests/qt/test_real_validation_budget.cpp and `damagedShare` in tests/qt/fs/fsc_records.cpp (`fullsong.fsc_damaged_share`): a folder in place of the file, a damaged line, a cut-off last line; nothing sent, file and line named; the dry run says refused; a file that doesn't exist counts as 0 (FR-028)
- [x] T048 [US3] (`mg5239-run/red3-test.log`, 4bd2f94794: for each of the seven commands the first red line is one with a share) In `noSafeLookingOptionReachesAKey` try each line with a share first, so that the dangerous line is the first one seen red (T022)
- [x] T049 (`mg5239-run/red3-test.log`, 4bd2f94794: 10 of 45 tests red) Run T043 to T048 on the commit with only the tests; keep the red log, its first line names the commit
- [x] T050 [US1] (`test_real_validation_budget`, the rows with one good count or no known price: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/green1-test.log`, 4104f5dd16) Write `bookAnswer` in include/midigenesis/ai/budget.h and src/ai/keys/budget.cpp and use it in `KeyRolloverProvider::send` and `bookedFor` (FR-001)
- [x] T051 [US1] (`theRunStopsAfterAnotherModelsAnswer` and `fullsong.fsc_other_model`: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/green1-test.log`, 4104f5dd16) Stop the run in `WireGuard::send` in tests/tools/real_validation.cpp after another model's answer (FR-024, FR-025)
- [x] T052 [US2] (`aDearAnswerWhileTheKeyListIsBusy`, `fullsong.fsc_missing_amount` and `core.key_ring_file`: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/green1-test.log`, 4104f5dd16) Write `setExtraRecord` and the texts of a run in src/ai/keys/key_ring.cpp, the two lines in `ensureRing` and `sharesGate` in tests/tools/real_validation.cpp (FR-026, FR-027, FR-029)
- [x] T053 [US2] (`anotherSharesFileCantBeRead` and `fullsong.fsc_damaged_share`: red in `mg5239-run/red3-test.log`, 4bd2f94794, green in `mg5239-run/wide1-test.log`, 6c79b57dc0; the line in `spend-total` was written after the code and seen green only) Let the reader of the spend file say that a file can't be read, and refuse in `sharesGate`, in the limit over all shares and in the dry run; show it in `spend-total` (FR-028)

## Phase 5d: Ruling 477 - an answer that can't be used keeps its model's name (P1)

**Goal**: no answer is booked at too low a price because the program couldn't use it.

**Independent test**: `test_real_validation_budget`, `test_claude_messages`, `test_streaming_claude`, `test_stream`, `test_local_compatible`, `core.mg5240_limits`

- [x] T054 [US1] (`closeout/converge-5239-2.md` at 0699d74deb; red in `mg5239-run/red5-test.log`, 69dca78e4a, green in `mg5239-run/green6-test.log`, 0699d74deb; unchanged since) Add to `booksTheAnsweringModel` and `theRunStopsAfterAnotherModelsAnswer` in tests/qt/test_real_validation_budget.cpp answers that went through the real reader: a dearer model with a damaged part, a cheaper model with a damaged part (guard), and one without a known price (FR-001, FR-024, FR-025, FR-030)
- [x] T055 [US1] (`closeout/converge-5239-2.md` at 0699d74deb; red in `mg5239-run/red5-test.log` and `red5-local.log`, 69dca78e4a, green in `mg5239-run/green6-test.log` and `green6-local.log`, 0699d74deb; unchanged since) Check the name of a refused answer in tests/qt/test_claude_messages.cpp, tests/unit/test_stream.cpp, tests/qt/test_streaming_claude.cpp (also after a time limit, a cancel and an early end) and tests/qt/test_local_compatible.cpp; an answer that names nobody gives none (FR-030)
- [x] T056 [US1] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52; the shared rule of MG-5268 took the place of the session's guard, with the same result) Check in tests/core_standalone/cost_counts_enough_check.cpp that the session limit books the higher of the two prices for an answer that can't be used, of a dearer and of a cheaper model (FR-030)
- [x] T057 (`closeout/converge-5239-2.md` at 0699d74deb; `mg5239-run/red5-test.log` and `red5-local.log` name 69dca78e4a in their first line) Run T054 to T056 on the commit with only the tests; keep the red log, its first line names the commit
- [x] T058 [US1] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52; the higher price comes from the shared rule of MG-5268 now) Keep the name in src/qt/claude.cpp, src/ai/provider/stream.cpp and src/qt/llm.cpp; let src/ai/keys/budget.cpp take the higher price; stop the run in `WireGuard::send` for such an answer too, with its own words (FR-024, FR-025, FR-030)

## Phase 5e: Ruling 477 - a missing amount survives every stop (P1)

**Goal**: no moment, and no damaged line, in which a key lacks an amount and nothing says so.

**Independent test**: `test_real_validation_budget`, `fullsong.fsc_missing_amount`

- [x] T059 [US2] (`closeout/converge-5239-2.md` at 0699d74deb; red in `mg5239-run/red5-test.log`, 69dca78e4a, green in `mg5239-run/green6-test.log`, 0699d74deb; unchanged since) Change `aDearAnswerWhileTheKeyListIsBusy` in tests/qt/test_real_validation_budget.cpp to the new fields: the request line names the key and its reservation, the result line holds the missing part, the `key_missing` line behind it names the same request and amount, no `key_booked` line; and an answer that could be booked has its `key_booked` line with the same id and amount (FR-026)
- [x] T060 [US2] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52; the proof by a planted fault belongs to T032) Change `missingAmount` in tests/qt/fs/fsc_records.cpp to the new lines, with a corrected request, a request that lost nothing and one without an answer; add `missingAfterADamagedLine` (`fullsong.fsc_missing_damaged`): the result line of a dear answer is cut off, the next start stops, the correction is made, and the run after it books the missing part once (FR-027)
- [x] T067 [US2] (`closeout/converge-5239-2.md` at 0699d74deb; red in `mg5239-run/red5-test.log`, 69dca78e4a, green in `mg5239-run/green6-test.log`, 0699d74deb; this test is unchanged since) Write `missingInOldRecords` in tests/qt/fs/fsc_records.cpp (`fullsong.fsc_missing_old`), with records as dcd82139a6 wrote them: a missing amount is refused while the list is held and booked afterwards, once; one that was booked isn't booked again; a damaged `key_missing` line and a line of which nothing can be read stop the start, before a key is read, with file and line; damaged lines about a request, an answer or a booking, and one behind a result line that holds the amount, don't (FR-027)
- [x] T061 (`closeout/converge-5268.md` at c50f725a52; `mg5239-run/red5-test.log`, 69dca78e4a, where `fsc_missing_damaged` was red for the wrong reason, `closeout/converge-5239-2.md` 2.2) Run T059, T060 and T067 on the commit with only the tests, together with T057; keep the red log
- [x] T062 [US2] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) Let src/ai/keys/key_ring.cpp say which key a request under way uses and what an answer costs above its reservation; write the fields in `WireGuard::send` and `ensureRing`, and read them in `sharesGate` in tests/tools/real_validation.cpp, the old lines too; "A damaged line about a missing amount" in docs/lab/engineering/runs/cli-backend-runbook.md (FR-026, FR-027)

## Phase 5f: What the outside comparison found besides (P2)

- [x] T063 [US2] (`closeout/converge-5239-2.md` and `mg5239-run/green6-test.log`, both at 0699d74deb, seen green only; this test is unchanged since) Add to `moneyLock` in tests/qt/fs/fsc_records.cpp a whole run whose key list is taken after its first request: exit 3 (closes T016's open half)
- [x] T064 (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) Check the better words in tests/ai/multikey/key_ring_file_check.cpp and tests/qt/fs/fsc_records.cpp, and the line about a cheaper model in tests/qt/test_real_validation_budget.cpp (FR-028, FR-031)
- [x] T065 (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) Write these words in src/ai/keys/key_ring.cpp and tests/tools/real_validation.cpp, and "A damaged spend file of another share" in docs/lab/engineering/runs/cli-backend-runbook.md (FR-028, FR-031)
- [x] T066 (`closeout/converge-5239-2.md` at 0699d74deb; that passage is unchanged since) Let quickstart.md name the lead's list of tests that only the gate runs

## Phase 5g: What the second outside comparison found (closeout/converge-5239-2.md, 0699d74deb)

- [x] T068 [US2] (`closeout/converge-5268.md` at c50f725a52; red in `mg5239-run/red6-test.log`, 24dd433778, and `red7-test.log`, ce1a30aaa1, green in `wide4-test.log`, c50f725a52) Write `missingAfterALostLine` in tests/qt/fs/fsc_records.cpp (`fullsong.fsc_missing_lost`): an answer between the key's reservation and the client's, its line lost, in the run's own file and in another share's; the start stops and names the file, the correction is made, and the key holds at least the cost, once; and in tests/ai/multikey/key_ring_file_check.cpp the studio's words without "yet"; keep the red log (FR-027, N2, N3, N5)
- [x] T069 [US2] (`closeout/converge-5268.md` and `mg5239-run/wide4-test.log`, both at c50f725a52) In tests/tools/real_validation.cpp let a correction add the line about the answer when there is none, and let `sharesGate` compare every other share's file with its journal; the words in src/ai/keys/key_ring.cpp (FR-027, N2, N3, N5)
- [x] T070 (`closeout/converge-5268.md` at c50f725a52) Name the orders that count too much in spec.md, the studio's words in contracts/booking-and-refusals.md, and an id of its own for each repaired line in docs/lab/engineering/runs/cli-backend-runbook.md (N4 to N8)

## Phase 6: Together

- [x] T029 (`closeout/converge-5268.md` at c50f725a52: the build logs of wide2, red6, red7 and wide3 in `mg5239-run` compiled the changed files) Syntax check of every changed .cpp in the quick pool, after gate 10 has ended
- [x] T030 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: the quickstart tests, e.g. cli.mg5239_busy_key_ring no. 4540, core.key_ring_file no. 4518, fullsong.fsc_* no. 1718 to 1737 Passed) Build `mg_core_tests`, `mg_qt_tests` and `mg_studio_tests` on the lead's word; run the line of quickstart.md; keep the log (SC-001 to SC-006)
- [x] T031 (first 13 patches, now one for each of these rules in their final form, in `C:/GIT/MidiGenesis-tmp/mg5239-faults`, `apply-check.log` there, 6c79b57dc0; none was run) Write one patch for each of FR-001, FR-006, FR-009, FR-012, FR-014, FR-021, FR-022, FR-024, FR-026, FR-027 and FR-028 outside the repository, one more for `price_unknown`, and check only that each can be applied (FR-020)
- [ ] T032 Run the planted faults, after the owner has agreed; each turns its test red (FR-020)
- [ ] T033 An outside reader compares the new words with contracts/booking-and-refusals.md and hands the list to the owner (FR-018)
- [x] T034 (`closeout/converge-5268.md` at c50f725a52: N2 to N8 stand as T068 to T070) An outside reader converges this folder with the code after the last change and adds what is missing as tasks
- [x] T035 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, green: test_real_validation_connect no. 1554 Passed) The gate with this feature is green, `test_real_validation_connect` among its tests (SC-005)
- [ ] T036 The engineering lead decides about the ban, after this feature has passed (FR-019)

## Order

- Phase 1 comes first. Phases 2, 4 and 5 don't depend on each other. Phase 2's run through a key ring (T004, T005) uses the ring as it is today and holds after Phase 3 too.
- In each phase the tests are one commit, the change is the next one.
- Phases 2 to 4 all touch tests/tools/real_validation.cpp, so one agent does them in turn. T013 and T024 can be done beside them.
- Phase 5c changes the tests of T005 and T006 and the texts of T040, so its red run (T049) replaces their old expectations. Its change builds on Phases 2, 3 and 5b.
- The first useful parts are Phase 4 and Phase 5b: the ban waits for them. It waits for MG-5254 too, or for the rule that paid runs come from one login session only; the engineering lead decides (T036).

## Notes on progress

- 2026-12-27: written by the author of this branch.
- 2026-12-27: an outside reader read the folder at 67a2e13183 (`C:/GIT/MidiGenesis-tmp/closeout/judge-5239-spec.md`); ruling 469 settles its points O1 to O5. Phase 5c and the changes in spec.md, plan.md, research.md, data-model.md, quickstart.md and the contract come from it and haven't been read yet.
- 2026-12-28: an outside reader compared the folder with the code at dcd82139a6 (`C:/GIT/MidiGenesis-tmp/closeout/converge-5239.md`). Ruling 477 settles its points F1 and F2; Phases 5d and 5e come from it.
- 2026-12-27: the code of Phases 2, 3, 5b and 5c is in. The boxes of tests that changed with ruling 469 (T005, T006, T012, T019, T038, T040, T043 to T047) stay open for the outside converge, and so do T016, T029, T030 and T042, which no log shows in full.
