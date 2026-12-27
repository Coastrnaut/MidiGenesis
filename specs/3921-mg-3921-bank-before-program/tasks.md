# Tasks: Bank select comes before the program (MG-3921)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test.md, quickstart.md in this folder
**Tests**: the feature has its named test (`backlog.cap_0502.ac03_bank_select_before_program`)

## Phase 1: Setup

- [x] T001 Re-check the goldens: search tests/ for committed MIDI hashes of songs with a tick-0 bank whose stored order is LSB first; record the result in the commit (plan §Goldens)
  Note: Done: no committed MIDI hash of a song with an LSB-first tick-0 bank (commit d88a8a62d2).

## Phase 2: User Story 1 - Bank and program arrive in order (P1)

**Goal**: MSB, LSB, then program at tick 0; the round trip keeps bytes and roles.
**Independent Test**: `bank_order_roundtrip_check`.

- [x] T002 [US1] Write tests/core_standalone/bank_order_roundtrip_check.cpp: part A "channel 0, program 49, stored controls program 49, CC32 2, CC0 1 at tick 0"; part B "channel 9, kit 25, stored CC0 0, CC32 1 at tick 0"; read the written file's tick-0 channel events in file order for each part (expected CC0, CC32, program); import with no role mark and export again: bytes equal, roles equal; planted `program-first` (move the program event before the bank in a copy of the event list) refused by the order check; print `bank_order_roundtrip_check: OK`
  Note: Done: tests/core_standalone/bank_order_roundtrip_check.cpp: parts A (channel 0, program 49, CC32 2 then CC0 1) and B (channel 9, kit 25), tick-0 order read from the written file, import and re-export bytes and roles equal, planted program-first refused.
- [x] T003 [US1] Register `backlog.cap_0502.ac03_bank_select_before_program` in tests/core/CMakeLists.txt (PASS "bank_order_roundtrip_check: OK", TIMEOUT 120) and add a sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
  Note: Done: tests/core/CMakeLists.txt:2463-2464 and core-step-dropped-tests.tsv:301.
- [x] T004 [US1] Build and run the test; it is expected to fail on part A (LSB written first). In src/midi/smf.cpp (V3 branch of compositionToSmf), stable-partition the tick-0 bank group so controller 0 comes before controller 32; V1/V2 untouched
  Note: Done: src/midi/smf.cpp:625 stable_partition of the bank group (CC0 before CC32), inside the V3 branch (commit 63b297ab48). Deviation: the fix was committed before the first build, so the expected failure before the fix was not seen as a separate run; the T005 product fault (the partition skipped) gives the same evidence.
- [x] T005 [US1] Rebuild; run the feature test and the touched-area tests (quickstart.md); plant the fault in the product once (skip the new partition) and confirm the test fails, then remove it; record the outcomes in tasks.md notes
  Note: Done 2026-12-22: run t4 green for this test; product fault planted once (the partition line commented out): backlog.cap_0502.ac03 failed; restored, rebuilt, passes.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005.

## Implementation Strategy

Test first; the product change is the one partition the test shows is missing.
