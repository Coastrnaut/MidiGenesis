# Tasks: After a crash before the receipt, name the kept replies and the cost of a rerun (MG-4885)

**Input**: specs/4885-mg-4885-unsaved-receipt-names-replies/ (spec.md, plan.md, research.md, data-model.md, contracts/uncertain-next-action.md)

**Tests**: requested by the spec (Traceability); one new part in the existing MG-1373 check. Plants go in
C:/GIT/MidiGenesis-tmp/spec-handover/mg-4885/ and each must turn its check red.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Read the MG-4725 "Visible wording" table on spec/uncertain-sends (specs/4725-mg-4725-no-result-is-uncertain/spec.md) and copy the three default sentences unchanged into the contract check list of this task file's T003 (no code change)

## Phase 2: Foundational

- [ ] T002 Declare in include/midigenesis/ai/factory.h, beside the MG-1373 receipt declarations: `std::vector<std::string> keptReplyFiles(const std::filesystem::path& attemptDir);` and `std::string uncertainNextAction(int cell, const std::vector<std::string>& kept);` with one comment line each (contracts/uncertain-next-action.md)
- [ ] T003 Implement both in src/ai/factory/factory_cells.cpp: three constants holding the MG-4725 defaults (common sentence; "Kept: <files joined by \", \">. This answer is incomplete."; "Check your account first, then: factory rerun --cell N. Sending this song again is a new request and uses allowance again."); `keptReplyFiles` lists "reply.txt" first, then "reply-N.txt" for N >= 1 in number order, "only files that exist and can be read" (data-model.md), gaps in N allowed; `uncertainNextAction` joins the sentences with one space, the kept sentence only when `kept` is not empty

## Phase 3: User Story 1 - Kept replies are named before a rerun (P1)

**Goal**: FR-001..FR-004. **Independent test**: part 4 of factory_reply_recovery_check, the crash-before-receipt cases.

- [ ] T004 [US1] In src/ai/factory/factory_watch.cpp recoverSending, for every note that adopts no reply (no receipt, a refused receipt): set `next_action` to `uncertainNextAction(c.number, kept)` and `kept_files` to the list from `keptReplyFiles(dir)` ("empty list when none; absent on an adopted note", data-model.md); state, class, code, spend, `receipt_refused` and the event unchanged
- [ ] T005 [US1] In src/ai/factory/factory_run.cpp cellStates, for a "sending" record with no note and no live runner: `s.nextAction = uncertainNextAction(s.number, keptReplyFiles(<attempt folder>))`; state and class stay `uncertain`
- [ ] T006 [US1] Add part 4 to tests/core_standalone/factory_reply_recovery_check.cpp: (a) a planted "sending" record with reply-1.txt and reply-2.txt and no receipt; status before reopening reads the three sentences in order with both names (FR-003); after reopening the note's next_action is the same, `kept_files` == ["reply-1.txt","reply-2.txt"], state uncertain, code factory.runner_gone, spend unknown_at_bound, 0 sends; (b) reply.txt only names reply.txt; (c) MG-1373's unsaved-receipt crash (failReceiptWrite + failWriteAt 2) names reply.txt, the route counted one send; (d) reply-1.txt and reply-3.txt are named in number order; (e) a refused receipt (run_id) gives the same sentences and keeps `receipt_refused`

## Phase 4: User Story 2 - No kept text, no file named (P1)

- [ ] T007 [US2] In part 4 of tests/core_standalone/factory_reply_recovery_check.cpp: a "sending" record with no reply file and no receipt; next_action is the common sentence then the next step, it holds no "Kept:" and no ".txt", and `kept_files` is an empty list (FR-002, SC-002)

## Phase 5: Polish & Cross-Cutting

- [ ] T008 Write the plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4885/ as patch files: (1) recoverSending restores today's next action "the runner ended before an outcome; check the account, then factory rerun --cell N" (turns T006 a/b/c/e red); (2) cellStates restores "the send has no outcome (interrupted); check the account, then factory rerun --cell N" (turns T006 a status red); (3) uncertainNextAction always gives the kept sentence (turns T007 red)
- [ ] T009 Build `mg_core_tests` through the build token (`-j 5`), run `ctest -R "^backlog\.cap_0087\.ac01"` on the quick pool, then each plant (build, run, record red, revert, rebuild); record logs in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4885/
- [ ] T010 List the new visible wording for the owner in the final report (the three MG-4725 defaults, now also on recovered-uncertain songs)

## Dependencies & Execution Order

- T001 -> T002 -> T003 -> T004, T005 -> T006, T007 -> T008 -> T009 -> T010.
- T004 and T005 touch different files and may be written in parallel after T003.

## Parallel Example

```text
T004 (factory_watch.cpp) beside T005 (factory_run.cpp)
```

## Implementation Strategy

MVP is US1 (the named files before the rerun). US2 is the same function's empty case and lands in the same change.
