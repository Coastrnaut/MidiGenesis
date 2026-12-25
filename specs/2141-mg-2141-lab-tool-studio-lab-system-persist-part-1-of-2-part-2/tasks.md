# Tasks: The tool-safety fuzz run ends without a stack overflow

**Input**: design documents in `specs/2141-mg-2141-lab-tool-studio-lab-system-persist-part-1-of-2-part-2/`

**Tests**: the acceptance names one test.

## Phase 1: User Story 1 - The fuzz run finishes on every build (P1)

**Goal**: text of any depth is refused without a stack overflow.

**Independent test**: `backlog.cap_0514b.ac01_tool_safety_fuzz_bounded_depth`

- [X] T001 [US1] Add `kOracleMaxDepth = 300` beside the declarations of the independent judgement in studio_toolsafety.h and
  refuse the 301st open list or object in src/mcp/studio/studio_toolsafety_oracle.cpp (FR-001)
- [X] T002 [US1] Add mode `depth` to tests/r6/toolsafety/fuzz/fuzz_check.cpp: 90,000 lists, objects and unclosed lists refused by
  the judgement and by the message reader, and the fuzz over all tools (FR-001, FR-003, FR-004)
- [X] T003 [US1] Register the test in tests/r6/toolsafety/fuzz/fuzz.cmake and add its row in
  tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: User Story 2 - Ordinary nesting is still read (P2)

**Goal**: 300 levels are read, 301 are refused.

**Independent test**: the same mode.

- [X] T004 [US2] Check both sides of the bound, for lists, objects and both in turn, in tests/r6/toolsafety/fuzz/fuzz_check.cpp
  (FR-002)

## Phase 3: Polish

- [X] T005 Build; run the new test, `core.r6_schema_fuzz`, `governance.r6_fuzz_oracle_selftest` and `cli.r6_toolsafety_fuzz`
  (FR-005); put the former limit back, see the new test fail, restore, and record it in quickstart.md (SC-002)

## Dependencies

T001 before T002; T002 before T003 and T004; T005 last.

## Implementation Strategy

One small change; both stories ship together.

## Phase 4: Convergence

- [ ] T006 Run the four tests of quickstart.md ("Debug") on one Debug build of the branch (the lead's step: agents build Release only) and record the result in quickstart.md per SC-001 and the ledger AC-2 "on Debug and Release builds" (missing)
  Open (2026-12-24, group 2): agents build no Debug; the lead counts the Debug side as covered by CI's Debug compile, which
  compiles but does not run these four tests, so the AC-2 Debug run stays open. The four ran on Release and passed
  (cap_0514b, r6_schema_fuzz, r6_fuzz_oracle, r6_toolsafety_fuzz: C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log).

## Gate 4c review (2026-12-25)

- T006 open: no Debug run of the four tests is recorded (gate 4c builds Release only); SC-001's Debug half is unshown, so the requirements checklist item stays open too.
