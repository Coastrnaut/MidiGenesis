# Tasks: MGL usage text equals the README block (MG-1719)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md

## Phase 1: User Story 1 - The README shows exactly what the tool says (P1)

**Independent test**: `ctest -R "^backlog\.cap_0262\.ac02_mgl_usage_equals_readme$"`

- [X] T001 [US1] Write tests/cli/mgl_usage_readme_mg1719.cmake: run EXE `mgl` (expect exit 2), take stderr after the `usage:` line, CR removed, each line must start with two spaces which are removed; read README, find `### Commands`, take the first fenced block after it ("Equal: same line count and, for every i, usage[i] minus two leading spaces == block[i]"); on difference fail with the line number and both texts; then plant one changed line in a copy of the block lines and require the comparison to report it; print `backlog.cap_0262.ac02: OK (...)` (FR-001..FR-003)
- [X] T002 [US1] Register `backlog.cap_0262.ac02_mgl_usage_equals_readme` in tests/mgl/CMakeLists.txt (EXE midigenesis, README ${PROJECT_SOURCE_DIR}/docs/mgl/README.md), PASS_REGULAR_EXPRESSION "backlog.cap_0262.ac02: OK"
- [X] T003 [US1] Run the test before the README change (expect a failure naming a line: the planted-in-the-tree fault), then replace the `### Commands` block of docs/mgl/README.md with the dedented usage text (FR-001, FR-005: prose below unchanged; FR-004: src/cli/mgl_cli.cpp unchanged)
- [X] T004 [US1] Run the test (pass), the docs-check links and the MGL CLI usage tests; record in evidence/run.md

## Phase 2: Polish

- [X] T005 Governance: `^governance\.(interface_index|r6_test_honesty)$` and the gate core-step list if they ask for rows

## Dependencies

T001 → T002 → T003 → T004 → T005.

## Implementation strategy

MVP is US1 (the only story).
