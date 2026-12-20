# Tasks: Cross-platform MIDI hashes (MG-1733)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/receipt-and-output.md, quickstart.md
**Tests**: the feature is itself a check; its acceptance test and the receipt self-test are the tests.

## Phase 1: Setup

- [ ] T001 Confirm the slot build tree builds `mg_core_tests` and that `core.r7_note_identity` passes before any edit (baseline) in build/windows-msvc-ninja

## Phase 2: User Story 1 - one MIDI hash per fixture cell, the same on every platform (P1)

**Goal**: 20 `smf` pins checked beside the 40 note pins. **Independent test**: the backlog test passes with 60 pins.

- [ ] T002 [US1] Add the `smf` kind (SHA-256 of `midi::writeSmf(midi::compositionToSmf(c))`, default export version) for every cell, record it in the receipt, extend the planted case so the `smf` hash must differ too, and report "60 pins" in tests/core_standalone/r7_note_identity_check.cpp
- [ ] T003 [US1] Build, run once to read the 20 computed `~smf` hashes, and add them as pins between PINS-BEGIN/PINS-END (existing 40 pins untouched; comment names this branch's Windows x64 MSVC Release build) in tests/core_standalone/r7_note_identity_check.cpp
- [ ] T004 [US1] Register `backlog.cap_0270.ac04_same_midi_hashes_three_platforms` (same program and fixture folder, no receipt argument, PASS_REGULAR_EXPRESSION "r7_note_identity_check: OK", TIMEOUT 600) next to core.r7_note_identity in tests/core/CMakeLists.txt
- [ ] T005 [US1] Add the new test name, sorted, with "same test, same sources, runs in test-release / yes" to tests/governance/gate_core_step/core-step-dropped-tests.tsv (the gate core filter drops `backlog.*`)
- [ ] T006 [P] [US1] Add the new test to the identity step's -R regex in .github/workflows/linux-ci.yml
- [ ] T007 [US1] Negative once: change one `~smf` pin, confirm the check fails naming that cell and `smf`, then revert (no commit of the broken pin)

## Phase 3: User Story 2 - receipts compare MIDI hashes (P2)

**Goal**: the comparator accepts `smf` rows and reports their differences. **Independent test**: core.note_identity_receipts.

- [ ] T008 [US2] Accept kind `smf` in the row check, keep refusing unknown kinds, and add a planted receipt pair differing only in one `smf` hash that must report `DIFF <cell> smf` in tests/core_standalone/note_identity_receipts.cmake

## Phase 4: Polish

- [ ] T009 Run targeted tests: core.r7_note_identity, backlog.cap_0270.ac04_same_midi_hashes_three_platforms, core.note_identity_receipts, governance.gate_core_step_dropped_list (or its registered name), core.r7_linux_build_part1, governance.interface_index, governance.r6_test_honesty

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006 and T008 are independent of T003; T007 after T003; T009 last.

## Implementation Strategy

MVP is US1 (T002-T007); US2 makes the CI receipts compare the new kind.
