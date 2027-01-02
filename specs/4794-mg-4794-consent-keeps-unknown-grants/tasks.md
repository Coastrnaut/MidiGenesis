# Tasks: A consent update keeps what this version doesn't know

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

**How it really went**: test and code were written together (commits d8624cd906, b6c7cc5669). The test was not run red before the code. It passed afterwards in `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`. This list was revised after the code.

## Phase 1: Setup

- [ ] T001 Register backlog.mg4794.keeps_unknown in tests/privacy_provider.cmake

## Phase 2: User Story 1, nothing is lost (P1)

**Goal**: entries, fields and parts of a newer version survive. **Independent test**: backlog.mg4794.keeps_unknown, first part.

- [ ] T002 [US1] Test with unknown entries, the members place, file, after and rights_answers, two updates in a row, and a plain file byte for byte, in tests/core_standalone/mg4794_consent_unknown_check.cpp (FR-001, FR-002, FR-006)
- [ ] T003 [US1] Keep them in include/midigenesis/workspace/consent_store.h and src/workspace/consent_store.cpp

## Phase 3: User Story 2, a new decision replaces (P1)

**Goal**: no copy of an old decision is left. **Independent test**: the same test, second part.

- [ ] T004 [US2] Test of a new consent, a new and a cleared answer, one consent and all consents taken back in tests/core_standalone/mg4794_consent_unknown_check.cpp (FR-003 to FR-005)
- [ ] T005 [US2] Remove the unreadable entry for the same thing in src/workspace/consent_store.cpp

## Phase 4: Finish

- [ ] T006 Green log of the new test: own-1.log, backlog.mg4794.keeps_unknown
- [ ] T007 Run backlog.mg_4365.* (the record of withdrawals, tests/privacy_provider.cmake) and keep the log. Not in own-1.log
- [ ] T008 Planted faults, only after the owner's yes, none run: closeout/plants-small/4794-drop-members.patch, 4794-drop-unread.patch, 4794-keep-after-withdrawal.patch, 4794-one-stays-after-withdrawal.patch. Each must turn backlog.mg4794.keeps_unknown red
- [ ] T009 Cases without a test, in tests/core_standalone/mg4794_consent_unknown_check.cpp: a song's consent replaces an unreadable entry for the same song, place and file; the unreadable entry stays when the file is busy during a withdrawal and goes with the next one; a list of answers in another form survives an update of consents (found by the analyze step)

## Dependencies

T001 first, T002 with T003, T004 with T005, then T006 to T009 in any order.

## Checked against the code (implement step, 2027-01-01, tip 3e7b7536d0; no code changed, no box ticked)

- T001 to T005: present as described; reading, writing and the six places that replace or remove an entry (new consent, one and all taken back, a closed consent forgotten, song consent, new and cleared answer) are in src/workspace/consent_store.cpp. An independent reader decides on the boxes.
- T006: the log names the test as passed. T007, T008: not run. T009: not written.
- The checklists were open on purpose when this step ran; the coordinating session asked for that order.

## Phase 5: Convergence

- [ ] T010 Decide and build what happens when an answer is stored while the file's list of answers has another form than a list: today the kept form is overwritten without a word (src/workspace/consent_store.cpp, serialize and withUnknown); add the test, per FR-001 (partial). Ruling 659: refuse or keep, never overwrite. Built: storing and clearing an answer are refused (`ws.consent.store_io`), the file keeps its bytes. Red: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-red.log, backlog.mg4794.keeps_unknown. Green: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-green-core.log
- [ ] T011 Planted fault for T010, only after the owner's yes, not run: closeout/plants-small/4794-other-form-overwritten.patch must turn backlog.mg4794.keeps_unknown red
