# Tasks: Bank select comes before the program (MG-3921)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test.md, quickstart.md in this folder
**Tests**: the feature has its named test (`backlog.cap_0502.ac03_bank_select_before_program`)

## Phase 1: Setup

- [ ] T001 Re-check the goldens: search tests/ for committed MIDI hashes of songs with a tick-0 bank whose stored order is LSB first; record the result in the commit (plan §Goldens)

## Phase 2: User Story 1 - Bank and program arrive in order (P1)

**Goal**: MSB, LSB, then program at tick 0; the round trip keeps bytes and roles.
**Independent Test**: `bank_order_roundtrip_check`.

- [ ] T002 [US1] Write tests/core_standalone/bank_order_roundtrip_check.cpp: part A "channel 0, program 49, stored controls program 49, CC32 2, CC0 1 at tick 0"; part B "channel 9, kit 25, stored CC0 0, CC32 1 at tick 0"; read the written file's tick-0 channel events in file order for each part (expected CC0, CC32, program); import with no role mark and export again: bytes equal, roles equal; planted `program-first` (move the program event before the bank in a copy of the event list) refused by the order check; print `bank_order_roundtrip_check: OK`
- [ ] T003 [US1] Register `backlog.cap_0502.ac03_bank_select_before_program` in tests/core/CMakeLists.txt (PASS "bank_order_roundtrip_check: OK", TIMEOUT 120) and add a sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T004 [US1] Build and run the test; it is expected to fail on part A (LSB written first). In src/midi/smf.cpp (V3 branch of compositionToSmf), stable-partition the tick-0 bank group so controller 0 comes before controller 32; V1/V2 untouched
- [ ] T005 [US1] Rebuild; run the feature test and the touched-area tests (quickstart.md); plant the fault in the product once (skip the new partition) and confirm the test fails, then remove it; record the outcomes in tasks.md notes

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005.

## Implementation Strategy

Test first; the product change is the one partition the test shows is missing.
