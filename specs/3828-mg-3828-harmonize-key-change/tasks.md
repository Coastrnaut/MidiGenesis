# Tasks: Harmonize a melody whose key changes

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/harmonize-keys.md](contracts/harmonize-keys.md)

## Phase 1: User Story 1 (P1), the chords follow the key change

**Goal**: chords of the key that holds in each bar. **Independent test**: `core.harmony.harmonize_key_change`.

- [x] T001 [US1] Write `tests/core_standalone/harmonize_key_change_check.cpp` and register `core.harmony.harmonize_key_change` in `tests/generators/CMakeLists.txt`: change at bar N, chords of each key, nothing across the change, 80% strong-beat share on each side, change before the melody, several changes, two at one bar, mode-only change, first key not declared, unknown later scale refused with the song unchanged, planted "first key for the whole song" (FR-001, FR-002, FR-006, FR-007, SC-001, SC-002, SC-004)
- [x] T002 [US1] Key stretches and one harmonizer run per stretch in `include/midigenesis/generators/harmonize.h` and `src/generators/harmonize.cpp` (FR-001, FR-002, FR-006, FR-007)
- [x] T003 [US1] The line `keys:` in `src/cli/main.cpp` and the sentence `Keys used:` in `src/mcp/tools/melody_tools.cpp`; both checked in `tests/core_standalone/mcp_melody_harmonize_check.cpp`, which runs the command and the tool (FR-004, FR-005)

## Phase 2: User Story 2 (P1), songs without a key change stay as they were

**Goal**: no difference for one key. **Independent test**: the same test, compared with the one-key harmonizer.

- [x] T004 [US2] Cases in `tests/core_standalone/harmonize_key_change_check.cpp`: no change, a change that names the same key, a change after the last melody bar; chords, notes and report equal the one-key result (FR-003, SC-003)

## Phase 3: Proof

- [x] T005 Build and run the four tests of `quickstart.md`, the CLI and MCP suites and `governance.interface_index`; record results here

## Dependencies

T001 before T002. T002 before T003 and T004. T005 last, with a build token. No task is parallel: the files overlap.

## Implementation strategy

User Story 1 is the smallest useful part; User Story 2 guards it in the same program.

Results 2026-12-21 on the merged branch: core.harmony.harmonize_melody, core.harmony.harmonize_key_change, cli.harmonize and mcp.melody_harmonize passed; CLI, MCP, AI, MGL, studio and core suites 1503 of 1504 passed (the one failure, core.prompt_voicing_text, fixed and rerun: passed).
