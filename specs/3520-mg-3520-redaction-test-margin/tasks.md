# Tasks: Long redaction test has enough time on shared CI machines (MG-3520)

**Input**: spec.md (with the measurement record), plan.md, research.md, quickstart.md

## Phase 1: Setup

- [X] T001 Read core.redaction_long_input's time from recent windows-ci, linux-ci and macos-ci run logs (quickstart step 1) and record runs, times and the longest per system in specs/3520-mg-3520-redaction-test-margin/spec.md (Measurement record).

## Phase 2: User Story 1 - The margin is measured, not assumed (P1)

**Goal**: the limit is at least twice each system's longest time, and the registration points at the record.
**Independent test**: limit / longest >= 2 for each row of the record; the comment is at the registration.

- [X] T002 [US1] Compare the TIMEOUT of core.redaction_long_input in tests/orchestration/CMakeLists.txt with each longest time; record the ratio in the spec (no split needed when it is at least 2).
  Record: TIMEOUT 600; 600 / 0.69 = 870 (windows-ci), 600 / 0.31 = 1935 (linux-ci), 600 / 0.13 = 4615 (macos-ci); all at least 2,
  so no split and no limit change.
- [X] T003 [US1] Add a one-line comment above the core.redaction_long_input registration in tests/orchestration/CMakeLists.txt naming MG-3520 and the measured longest times (the limit stays 600 s).

## Phase 3: User Story 2 - The test keeps its full inputs (P1)

**Goal**: inputs unchanged.
**Independent test**: `git diff` of tests/core_standalone/redaction_long_input_check.cpp against the base is empty and its sizes match US2.

- [X] T004 [US2] Confirm tests/core_standalone/redaction_long_input_check.cpp is unchanged on this branch and its case sizes are 50,000; 200,000 (twice); 1,200,000 (twice); 8 MiB + 1.
  Record: `git diff 25c2cb062 -- tests/core_standalone/redaction_long_input_check.cpp` is empty; the six sized cases are as listed.

## Phase 4: Polish

- [X] T005 Reconfigure (CMake file changed) and run core.redaction_long_input locally through the test token; record the result here.
  Result 2026-12-18: reconfigured; core.redaction_long_input passed in 0.14 s locally (Release); product guards 2395 of 2395 passed.

## Dependencies

T001 → T002 → T003; T004 independent; T005 last.
