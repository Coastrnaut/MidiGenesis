# Tasks: The tool-safety fuzz run ends without a stack overflow

**Input**: design documents in `specs/2141-mg-2141-lab-tool-studio-lab-system-persist-part-1-of-2-part-2/`

**Tests**: the acceptance names one test.

## Phase 1: User Story 1 - The fuzz run finishes on every build (P1)

**Goal**: text of any depth is refused without a stack overflow.

**Independent test**: `backlog.cap_0514b.ac01_tool_safety_fuzz_bounded_depth`

- [ ] T001 [US1] Add `kOracleMaxDepth = 128` beside the declarations of the independent judgement in studio_toolsafety.h and
  refuse the 129th open list or object in src/mcp/studio/studio_toolsafety_oracle.cpp (FR-001)
- [ ] T002 [US1] Add mode `depth` to tests/r6/toolsafety/fuzz/fuzz_check.cpp: 90,000 lists, objects and unclosed lists refused by
  the judgement and by the message reader, and the fuzz over all tools (FR-001, FR-003, FR-004)
- [ ] T003 [US1] Register the test in tests/r6/toolsafety/fuzz/fuzz.cmake and add its row in
  tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: User Story 2 - Ordinary nesting is still read (P2)

**Goal**: 128 levels are read, 129 are refused.

**Independent test**: the same mode.

- [ ] T004 [US2] Check both sides of the bound, for lists, objects and both in turn, in tests/r6/toolsafety/fuzz/fuzz_check.cpp
  (FR-002)

## Phase 3: Polish

- [ ] T005 Build; run the new test, `core.r6_schema_fuzz`, `governance.r6_fuzz_oracle_selftest` and `cli.r6_toolsafety_fuzz`
  (FR-005); put the former limit back, see the new test fail, restore, and record it in quickstart.md (SC-002)

## Dependencies

T001 before T002; T002 before T003 and T004; T005 last.

## Implementation Strategy

One small change; both stories ship together.
