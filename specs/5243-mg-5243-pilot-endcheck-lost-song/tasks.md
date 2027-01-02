# Tasks: The end check finds a lost song behind the pilot

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

**How it really went**: the code and the tests were written together in commit 3a4465eeb5, before this revision of the spec; e8fcf407ab mended the test's status table. The tests were not run red before the code. Green log: `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`. "In the log" below means a line with "Passed" in that file.

## Phase 1: Setup

Nothing to set up: backlog.cap_0047.ac01_automate_paid_block_end_check is registered in tests/privacy_provider.cmake since MG-1333.

## Phase 2: User Story 1, a lost song is found (P1)

**Independent test**: the pilot block of factory_endcheck_check.

- [ ] T001 [US1] Four lost cases, one start taken back and one song that never started in tests/core_standalone/factory_endcheck_check.cpp (FR-001 to FR-003, SC-001, SC-002; written, in the log)
- [ ] T002 [US1] The look at the event log in `blockEndCheck`, src/ai/factory/factory_endcheck.cpp (FR-001, FR-002; written)
- [ ] T003 [US1] The older cases of the same program stay green: no event log, a missing song, a released batch, nothing written into the batch (FR-003, FR-004; the same test, in the log)

## Phase 3: Finish

- [ ] T004 The new finding in docs/cli/README.md (FR-005; written in commit 2e04344bc1). TAKEN OUT of this branch by a revert until the owner's yes (ruling 666); kept on branch feat/small-s2-full-parked
- [ ] T005 Run cli.factory_endcheck, tests/cli/factory_endcheck.cmake; it starts the program and was not run
- [ ] T006 Planted fault, after the owner's yes, not run: C:/GIT/MidiGenesis-tmp/closeout/plants-small/5243-counts-as-not-run.patch must turn backlog.cap_0047.ac01_automate_paid_block_end_check red (acceptance AC-3)
- [ ] T007 [P] Two edge cases without a test, in tests/core_standalone/factory_endcheck_check.cpp: a song started twice with everything gone is named once, and a lost start without its end is also named as `attempts.event_unmatched` (found by the analyze step)

## Dependencies

T001 to T003 belong together and are the whole smallest useful part. T004 to T007 need nothing of each other. Nothing runs side by side: one builder, one build tree.

## Checked against the code (implement step, 2027-01-01, tip 3e7b7536d0; no code changed, no box ticked)

- T001 to T003: present as described; "writes nothing" is the comparison of the whole folder before and after in the same test. An independent reader decides on the boxes.
- T004: the sentence stands on this branch only. T005, T006: not run. T007: not written.
- The checklists were open on purpose when this step ran; the coordinating session asked for that order.
