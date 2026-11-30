# Tasks: MG-161 MGL CLI

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/fixtures/mgl/cli/ (parse_error.mgl, semantic_error.mgl, loose.mgl, refused_compile.mgl) and tests/cli/ (FR-007)

## Phase 2: Foundational

- [X] T002 Declare `CliExit` (Ok 0, Usage 2, Io 3, Parse 4, Validation 5, Generation 6) and `cliExitCode(diagnostics)` in include/midigenesis/mgl/exit_codes.h (FR-002)
- [X] T003 [P] Write tests/cli/mgl_expect.cmake (run a command, compare exit code and output regex) and tests/cli/mgl_patch_flow.cmake (compile → revision → patch dry run → apply → stale re-apply refused → outputs unchanged) (FR-005, FR-007)
- [X] T004 Write failing tests: tests/unit/test_mgl_cli.cpp (classification of every code family), `cli.mgl_*` CTest entries in tests/CMakeLists.txt (validate ok/parse/semantic/missing file, format check/non-canonical/json, compile twice + compare_files, source map, inspect, revision, patch flow, decompile + validate, usage errors, bad seed, unknown subcommand, unwritable output, refused compile), and the MG-161 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-161/red-phase-build.log

## Phase 3: User Story 1 - validate and format (P1)

- [X] T005 [US1] Implement `cliExitCode` in src/mgl/exit_codes.cpp and `mgl validate|format` in src/cli/mgl_cli.cpp; dispatch `mgl` from src/cli/main.cpp; add cli/mgl_cli.cpp to the midigenesis target in src/CMakeLists.txt (FR-001..FR-003, FR-006)

## Phase 4: User Story 2 - compile and inspect (P1)

- [X] T006 [US2] Implement `mgl compile` (MIDI, project, source map, base) and `mgl inspect` in src/cli/mgl_cli.cpp (FR-004)

## Phase 5: User Story 3 - patch (P1)

- [X] T007 [US3] Implement `mgl revision` and `mgl patch` (dry run, outputs only on success) in src/cli/mgl_cli.cpp (FR-005)

## Phase 6: User Story 4 - decompile (P2)

- [X] T008 [US4] Implement `mgl decompile` in src/cli/mgl_cli.cpp (FR-001)

## Phase 7: Polish

- [X] T009 [P] Update the CLI usage text in src/cli/main.cpp and append §9.10 (CLI) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-008)
- [X] T010 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-161/ (SC-004)

## Dependencies

T002-T003 → T004 (red) → US1 → US2 → US3 → US4 → Polish (src/cli/mgl_cli.cpp shared).

## Implementation Strategy

MVP = US1-US3 (the scoped commands and exit codes); US4 completes the round trip.

## Phase 8: Convergence

- [X] T011 Add cli.mgl_compile_with_base (exit 0) and cli.mgl_inspect_with_base (exit 0, output contains regenerate) using the compiled a.mgproj in tests/CMakeLists.txt per Spec Clarifications (partial)
- [X] T012 Add cli.mgl_patch_mismatched_plan: patch tests/fixtures/mgl/compile/exact.mgl with the compiled a.mgproj and the flow's patch.json, expect exit 5 and no outputs, in tests/cli/mgl_patch_flow.cmake per Spec Edge Cases (partial)
