# Tasks: Bench reports round-trip loopback latency, jitter and the device path

**Input**: Design documents from `specs/3804-mg-3804-bench-loopback-latency-jitter/`

## Phase 1: Setup

- [ ] T001 Register the program and the test `backlog.cap_0315.ac04_loopback_latency_jitter` in tests/performance.cmake

## Phase 2: User Story 1 - The operator measures the round trip of a device path (P1)

**Goal**: latency, jitter and device path, or "not measured" with the reason.

**Independent test**: no device, a missing device, stand-ins of known delays, planted reports.

- [ ] T002 [US1] Write tests/perf/loopback_latency_check.cmake: no name, missing device, "notes sent = back + lost", exact stand-in figures (FR-002..FR-005, FR-007, FR-009, SC-001, SC-002)
- [ ] T003 [US1] Planted reports in the same script: a number without a device, only a mean, no jitter, a stand-in called measured, no device path, no reason; each must fail (SC-003)
- [ ] T004 [US1] Write tests/tools/loopback_latency_bench.cpp (FR-001..FR-008)
- [ ] T005 [US1] Build and run the test; record it in specs/3804-mg-3804-bench-loopback-latency-jitter/evidence/run.md
- [ ] T006 [US1] Plant the fault in a temporary build of tests/tools/loopback_latency_bench.cpp (the stand-in figures written as round trip), record the failing line in evidence/planted.md, and restore the file

## Phase 3: Polish

- [ ] T007 Run governance.r6_test_honesty and governance.interface_index; add an entry to tests/r6/end_user_paths/honesty-reasons.json if asked

## Dependencies

T001 before T005; T002 and T004 are independent files; T003 after T002; T005 after T002 to T004; T006 after T005; T007 last.

## Implementation strategy

One story; it is the whole feature.
