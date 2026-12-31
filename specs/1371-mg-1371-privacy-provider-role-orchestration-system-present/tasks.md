# Tasks: Tell the model its remaining budget each turn (MG-1371)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/budget-notice.md
**Tests**: requested (ledger test name, planted fault).

**CTest regex**: `^backlog\.cap_0085\.|^core\.final_turn$`

**Planted faults** (test-only switches in the new check):
- PF-1 starting budget every turn: the line built from `opts.maxIterations` and `opts.outputBudgetTokens` alone; the 3/2/1 and 2500/1800/1400 case fails.
- PF-2 notice in the system prompt: the line appended to `req.system`; the placement case fails (system text differs between requests).
- PF-3 notice when off: the line added with the option false; the byte-identity case fails.

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; note: recorded later than planned, by a program built from efaa2689de (the parent of 1933b85f96), and kept in the test instead of mg1371_off_hashes.txt) Before any change, record the off-run request hashes of the T006 script into `tests/core_standalone/mg1371_off_hashes.txt`. Re-read `include/midigenesis/ai/toolloop.h:66-142`, `src/ai/provider/toolloop.cpp:75-262`, `src/qt/claude.cpp:86-100`, `src/qt/llm.cpp:515-530` and `tests/core_standalone/final_turn_check.cpp` (scripted provider pattern).

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; note: built as a function `budgetNotice(BudgetNoticeCounts)`, empty by default (toolloop.h:71, 114), not as a bool) Add `bool budgetNotice = false;  // MG-1371: off = byte-identical requests` to `ToolLoopOptions` and declare `std::string budgetNoticeLine(int callsLeft, int callLimit, std::optional<long long> tokensLeft);` in `include/midigenesis/ai/toolloop.h` ("callsLeft >= 1; tokensLeft nullopt = no output budget, -1 = unknown").
- [ ] T003 Implement `budgetNoticeLine` in `src/ai/provider/toolloop.cpp`: `Budget: <c> of <N> calls left` + `; about <t> output tokens left` (t > 0) or `; output tokens left unknown` (t == -1) + `.`; nothing for t <= 0 other than -1.

## Phase 3: User Story 1 - the model sees how much is left (P1) MVP

- [X] T004 [US1] In `runToolLoop` (`src/ai/provider/toolloop.cpp`), just before `req.turns.push_back(results)` (:246): when `opts.budgetNotice` and `maxIterations - iteration >= 1`, set `results.text = budgetNoticeLine(maxIterations - iteration, maxIterations, tokens)` where tokens = nullopt if `opts.outputBudgetTokens <= 0`, -1 if `!usageComplete`, else `opts.outputBudgetTokens - out.usage.outputTokens`. Nothing on the first request or the MG-1101 final turn.
- [ ] T005 [US1] Write `tests/core_standalone/mg1371_budget_notice_check.cpp` (Qt-free, a scripted provider recording every request, like `final_turn_check.cpp`): limit 4, budget 3000, replies tool/500, tool/700, tool/400, end: requests 2-4 have the last turn's text equal to "Budget: 3 of 4 calls left; about 2500 output tokens left.", "... 2 of 4 ... 1800 ...", "... 1 of 4 ... 1400 ..."; no output budget gives the calls part only; an unreported-usage reply gives "output tokens left unknown"; the system text and turn 0 are identical in every request; the final turn (finalTurnWithoutTools, limit 2) adds no new text; none of the lines contains "remaining", "elapsed" or "allowance"; with MG-1954 tools withheld (`minToolCallTokens` above the tokens left) the notice still states the counts; PF-1, PF-2.

## Phase 4: User Story 2 - nothing changes when off (P1)

- [ ] T006 [US2] Extend the check: the same script with the option off gives requests equal (field by field: system, every turn's text, tool results, tools, maxTokens) to the same script run with a default-constructed `ToolLoopOptions`, and their request hashes (`requestHash`) equal a golden list recorded from main before the change into `tests/core_standalone/mg1371_off_hashes.txt` (a fixture, written by T001 from the unchanged code); no request contains "Budget:"; a journal-replayed run (saved answers for iterations 1-2) with the option on sends requests whose last-turn text equals the live run's; PF-3.
- [X] T007 [US2] Register in `tests/privacy_provider_r7.cmake` (outside the Qt guard): `mg_test_program(mg_core_tests mg1371_budget_notice_check core_standalone/mg1371_budget_notice_check.cpp)`, link mg_core, `backlog.cap_0085.ac01_tell_model_remaining_budget_turn`, PASS "mg1371_budget_notice_check: OK".

## Phase 5: Polish

- [ ] T008 Build through the build token; run the regex through the test token; enable each planted fault once.
- [X] T009 Confirm `core.final_turn` is unchanged, no caller sets `budgetNotice` (grep the file list with holdout dropped), mg_core links no Qt, no metric rows.

## Dependencies

T001 → T002 → T003 → US1 (T004, T005) → US2 (T006, T007) → T008 → T009.

## Parallel

T003 ‖ T005 skeleton; otherwise sequential (one source file).

## Strategy

MVP: US1. 9 tasks (US1 2, US2 2). About 1.5 h; no split.

## Phase 6: Convergence

- [ ] T010 (waits for the owner) Add the notice sentence to the product, turn it on from one role path and test that path, also for the words "remaining", "elapsed" and "allowance", per FR-002 and FR-005 (missing)
- [x] T011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: mg1371_budget_notice_check.cpp offIsUnchanged; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6390 Passed) Compare the notice-off requests with hashes recorded from the code before the change, per FR-006 and SC-002 (partial)
- [x] T012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: mg1371_budget_notice_check.cpp offIsUnchanged, the resumed run; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6390 Passed) Add the journal replay case, per FR-006 (partial)
- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: mg1371_budget_notice_check.cpp:113-119, the fixed figure; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6390 Passed) Put the fixed-figure fault into the test program, so that every gate repeats it, per SC-003 (partial)
- [x] T014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: mg1371_budget_notice_check.cpp afterAPause :151-175, spec FR-001; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6390 Passed) State and test that a request after `pause_turn` carries no new counts, because nothing may be added to it, per FR-001 (partial)
- [x] T015 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: spec FR-006, plan.md:7-9 and 46, data-model.md:6, contracts/budget-notice.md:7 all say "function") Bring the spec, plan, data model and contract in line with the code: a function the caller supplies, per plan: option and contract (contradicts)

As built for T005 and T006 (2026-12-31, branch fix/night-holds), in tests/core_standalone/mg1371_budget_notice_check.cpp:
PF-2, the notice in the system text, is planted and rejected (`fixedPartsStay`); the three words are looked for; a run with the
notice on that was stopped after two calls goes on with the same requests, and one that counts anew is rejected
(`resumedWithNotice`). With that every planted fault of T008 is inside the test. T003 and T010 wait for the owner's sentence.
