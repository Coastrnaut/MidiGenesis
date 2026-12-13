# Tasks: Valid but empty plans

**Input**: Design documents from `specs/1982-mg-1982-mgl-plan-and-diagnostics-system-present/`
**Tests**: planted cases first. Tests are written, not run; a task that runs a test stays open with "run deferred to the final
test run". All cases are in `tests/mgl/plan_honesty_check.cpp`.

## Phase 1: User Story 1 - An empty song is named (P1)

- [x] T001 [US1] Write the cases `flagged_without_notes` (two made-up plans without notes, an empty section, one pitch class, an ordinary plan, the benchmark counts, the AI tools) and `flagged_plan_is_stored`.
- [x] T002 [US1] Add `include/midigenesis/analysis/song_flags.h` and `src/analysis/song_flags.cpp` (FR-001, FR-005).
- [x] T003 [US1] Keep the flags of the one compile in `src/mgl/editor.cpp` and show them in `src/cli/mgl_cli.cpp` and `src/mcp/tools/mgl_tools.cpp` (FR-002, FR-003).
- [x] T004 [US1] Show them in `src/mcp/tools/authoring_tools.cpp`, `src/mcp/tools/inspection_tools.cpp` and `src/orchestration/roles/role_context.cpp` (FR-003).
- [x] T005 [US1] Store them with the plan in `src/orchestration/llm_song_plan.cpp`; show them in `src/composer/ai_song_flow.cpp` and `src/cli/studio/studio_song.cpp` (FR-003, FR-011).
- [x] T006 [US1] Count flagged cells apart in `src/evolution/comparative_benchmark.cpp` (FR-004, FR-011).

## Phase 2: User Story 2 - Tuned drum on the bass note (P2)

- [x] T007 [US2] Write the case `pitched_drum_bass_clash` and add the flag to `src/analysis/song_flags.cpp` (FR-006).

## Phase 3: User Stories 3 and 4 - Brief and repair (P2)

- [x] T008 [US3] Write the case `subtranslation_fidelity` and add `planTranslation` in `src/orchestration/plan_report.cpp`, stored by the planner (FR-007).
- [x] T009 [US4] Write the case `repair_dropped_material` and add `compareStatements` in `src/orchestration/plan_report.cpp`, stored by the planner (FR-008).

## Phase 4: User Story 5 - Theme (P3)

- [x] T010 [US5] Write the cases `motif_operations` and `theme_recurrence_mgl`; list the occurrences in `src/mgl/compiler.cpp` and `src/mcp/tools/authoring_tools.cpp` (FR-009).

## Phase 5: User Story 6 - Value ranges (P3)

- [x] T011 [US6] Write the case `identical_output_ranges`, add `src/mgl/value_ranges.cpp` and the option `--value-ranges` in `src/cli/mgl_cli.cpp` (FR-010).

## Phase 6: Evidence

- [x] T012 Register the eight tests in `tests/mgl/CMakeLists.txt`, add their rows to `tests/test-audit.tsv` and refresh the generated tool list pages.
- [ ] T013 Run the eight tests (quickstart.md). Run deferred to the final test run.

## Dependencies

T002 before T003 to T007. T005 before T008 and T009. MVP: Phase 1.

## Phase 7: Convergence (2026-12-12)

The code was compared with spec.md, plan.md and contracts/flags.md. Found and done:

- [x] T014 A plan without notes was a golden of `cli.r6_mgl_validate_fix_json` (`warning-only.mgl`): its two expected outputs
  now have the flag.
- [x] T015 List the new text fields of the AI tools in `tests/ai/boundary/free-text-fields.tsv`.
- [x] T016 Refresh `tests/resources/generated/reference/cli/command-catalog.md` for `studio song create`.

Open, in files of other lanes (reported to the lead; FR-003 is complete for the command line and the AI tools, not yet for
the window):

- [ ] T017 `src/gui/ai_song_flow.cpp`, step Review: add the note of `flowSnapshot` to the status text; after a new plan (where the
  divergences are added) add the flags too. Until then the Studio window does not show the flag.
- [ ] T018 `tests/tools/real_validation.cpp`, command aisong: write `plan.flags` beside `plan.real_path`, and report a run whose
  plan counts apart as `flagged`, not `ok`.
