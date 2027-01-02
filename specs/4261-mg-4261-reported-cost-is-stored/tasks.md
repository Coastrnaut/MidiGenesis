# Tasks: A reported cost stands in the batch record

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

**How it really went**: the code and the tests were written together in commit 644cb6f756, before this revision of the spec; 3e7b7536d0 mended the test, which had taken the practice service's bill for Claude Code's. The tests were not run red before the code. Green log: `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`. "In the log" below means a line with "Passed" in that file.

## Phase 1: Setup

Nothing to set up: core.factory_run and core.factory_cells are registered in tests/core/CMakeLists.txt since earlier features.

## Phase 2: User Story 1, the listed songs name their cost (P1)

**Independent test**: a batch of one song with a practice service that reports a given cost.

- [ ] T001 [US1] Six cases (amount, 0, none, below 0, not a number, failed song) and `benchPart` for Claude Code with and without a cost in tests/core_standalone/factory_run_check.cpp (FR-001 to FR-003, SC-001, SC-002; written, core.factory_run in the log)
- [ ] T002 [US1] `benchPart` takes the reported cost in include/midigenesis/ai/factory.h and src/ai/factory/factory_cells.cpp (FR-001; written)
- [ ] T003 [US1] One reading for both places in src/ai/factory/factory_run.cpp (FR-001, FR-002; written)
- [ ] T004 [US1] Older records stay readable and no reader takes the new figure: core.factory_cells (in the log) and a reading of the callers in src/, src/orchestration and src/gui (FR-004, FR-005)

## Phase 3: Finish

- [ ] T005 The sentence about older records in docs/cli/README.md (FR-006; written in commit 296ba24b57). TAKEN OUT of this branch by a revert until the owner's yes (ruling 666); kept on branch feat/small-s2-full-parked
- [ ] T006 Run cli.factory_cells, tests/cli/factory_cells.cmake; it starts the program and was not run
- [ ] T007 Planted faults, after the owner's yes, not run: C:/GIT/MidiGenesis-tmp/closeout/plants-small/4261-old-place.patch, 4261-zero-for-missing.patch and 4261-billed.patch must each turn core.factory_run red
- [ ] T008 [P] Cases without a test, in tests/core_standalone/factory_run_check.cpp: a held and a refused song with a reported cost (US1 scenario 1); a song that was never sent has 0 in the record and no value in the bench part; a cost below 0 counts at the worst case for the limits (found by the analyze step)

## Dependencies

T001 to T004 belong together and are the whole smallest useful part. T005 to T008 need nothing of each other. Nothing runs side by side: one builder, one build tree.

## Checked against the code (implement step, 2027-01-01, tip 3e7b7536d0; no code changed, no box ticked)

- T001 to T003: present as described. T004: the limits (factory_guards.cpp, factory_run.cpp), the cost per accepted song (factory_accepted_cost.cpp) and the Run page read only `cost_usd_eq`; `estimate_usd` is read only by the form check. An independent reader decides on the boxes.
- T005: the sentence stands on this branch only. T006, T007: not run. T008: not written.
- The checklists were open on purpose when this step ran; the coordinating session asked for that order.
