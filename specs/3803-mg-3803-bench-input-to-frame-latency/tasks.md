# Tasks: Bench measures input to shown frame directly

**Input**: Design documents from `specs/3803-mg-3803-bench-input-to-frame-latency/`

## Phase 1: Setup

- [X] T001 Register the program and the test `backlog.cap_0315.ac02_input_to_frame_latency` (offscreen, RUN_SERIAL) in tests/performance.cmake

## Phase 2: User Story 1 - The operator sees how long input takes to reach the screen (P1)

**Goal**: six rows with input to frame beside paint, spread of the drag delay, audio start apart.

**Independent test**: two runs, the second with a known wait of 40 ms, and planted reports.

- [X] T002 [US1] Write the check in tests/perf/input_frame_check.cmake: six rows; "0 < p50 <= p95 <= max; p50 of paint < p50 of input to frame"; "least time outside paint >= the known wait"; spread only in drag rows; within_target equals p95 <= target; audio start outside the rows (FR-001..FR-005, FR-007, FR-008, FR-010)
- [X] T003 [US1] Self check in the same script: a report with paint in place of input to frame, one without the spread, one with a wrong target reading and one with audio inside a row must each fail (SC-003)
- [X] T004 [US1] Write tests/tools/input_frame_bench.cpp: timed inputs, three conditions, dropped samples, spread, audio start, known wait, unchanged song (FR-001..FR-009, FR-011)
- [X] T005 [US1] Build and run the test; record a run in specs/3803-mg-3803-bench-input-to-frame-latency/evidence/run.md (SC-001, SC-002)
- [X] T006 [US1] Plant the fault in a temporary build of tests/tools/input_frame_bench.cpp (paint reported as input to frame), record the failing line in evidence/planted.md, and restore the file (SC-003)

## Phase 3: Polish

- [X] T007 Add the test to tests/r6/end_user_paths/honesty-reasons.json if the honesty check asks for it, and run governance.r6_test_honesty and governance.interface_index

## Dependencies

T001 before T005; T002 and T004 are independent files; T003 after T002; T005 after T002 to T004; T006 after T005; T007 last.

## Implementation strategy

One story; it is the whole feature.
