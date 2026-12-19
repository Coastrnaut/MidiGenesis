# Tasks: MG-3716 amendment 001 (note-count floor)

## Phase 1: Foundational
- [X] T001 Add `noteCountFloor` (int, default 1) to GateLimits in include/midigenesis/analysis/v4_target.h
- [X] T002 Read `gate.note_count_floor` (whole number >= 0, else refused) in parseRules, src/analysis/v4_target.cpp

## Phase 2: User Story A - the floor decides small lane-sections
- [X] T003 [USA] Allowance max(share x parent + slack, floor) in the note_count row and `note_count {share, slack, floor}` in the check JSON, src/analysis/v4_target.cpp
- [X] T004 [USA] `--note-count-floor N` (digits only, check only, else exit 2) in src/cli/target_cli.cpp; docs/cli/README.md
- [ ] T005 [USA] Tests in tests/analysis/v4_target_check.cpp (gate_matching case): one added note passes at floor 1 and fails at 0; two fail at 1; fractional and negative floors refused

## Phase 3: Polish
- [ ] T006 Build mg_core_tests and midigenesis; run analysis.fault_gate_matching and the cli.target_* tests
- [ ] T007 Combined section 9 rerun records the floor used; floor-0 rerun if C6 or C7 fails (AC-A3)

Dependencies: T001 -> T002 -> T003 -> T004/T005 -> T006 -> T007.
