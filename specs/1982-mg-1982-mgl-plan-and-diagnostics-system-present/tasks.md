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
- [X] T013 (2026-12-24, group-logs/g4/test-all-1.log: the eight passed) Run the eight tests (quickstart.md). Run deferred to the final test run.

## Dependencies

T002 before T003 to T007. T005 before T008 and T009. MVP: Phase 1.

## Phase 7: Convergence (2026-12-12)

The code was compared with spec.md, plan.md and contracts/flags.md. Found and done:

- [x] T014 A plan without notes was a golden of `cli.r6_mgl_validate_fix_json` (`warning-only.mgl`): its two expected outputs
  now have the flag.
- [x] T015 List the new text fields of the AI tools in `tests/ai/boundary/free-text-fields.tsv`.
- [x] T016 Refresh `tests/resources/generated/reference/cli/command-catalog.md` for `studio song create`.

The window and the paid-run client (2026-12-12, after the other lanes had finished with the files):

- [x] T017 [US1] `src/gui/ai_song_flow.cpp`, step Review: show `planReviewNote` in the status line after a new plan and when the
  song is opened again, in words that say what the person can do; offer the button "Ask for a new plan" while the plan counts
  apart, because the step had no way to ask again. Case `planWithoutNotesIsExplained` in `tests/gui/test_ai_song_flow.cpp`.
- [x] T018 [US1] `tests/tools/real_validation.cpp`: aisong writes `flags` and `flagged` in `plan` and `final`, fullsong in
  `final`; `fullsong-summary` counts a flagged song as `flagged` and not as `qualified`. bench already writes the flags of a cell.
  Cases `aisongFlaggedPlan` in `tests/qt/test_real_validation_connect.cpp` and the summary part of
  `tests/core_standalone/fullsong_records_check.cpp`.
- [X] T019 (2026-12-24: test_ai_song_flow passed, test-all-1.log; test_real_validation_connect and core.fullsong_records passed, group-logs/g4/test-fullsong-1.log) Run the three tests of T017 and T018 (quickstart.md). Run deferred to the final test run.

Second reader (2026-12-12):

- [x] T020 [US3] Record in the plan draft which values nobody chose (`PlanDefaults`, not stored and not compared); report them as
  `default`; name a changed tempo or metre once (FR-007). Case `ai.subtranslation_fidelity`, through `planDraftFromBrief`.
- [x] T021 [US1] Limit and escape the names in the flags (FR-013). Case `mgl.pitched_drum_bass_clash`.
- [X] T022 (2026-12-24, test-all-1.log: ai.subtranslation_fidelity, mgl.pitched_drum_bass_clash passed) Run both cases. Run deferred to the final test run.

## Phase 8: Convergence (2026-12-13)

- [x] T023 Use a word of the plan language in the case for texts in quotes in `tests/mgl/plan_honesty_check.cpp`; TITLE is none, so the case would have failed per A-004 (contradicts)
- [x] T025 Read `CHANNELS REPEAT` as a statement of its own in `src/orchestration/plan_report.cpp`; a repair that added it was listed as a change of the line before per FR-008 (partial)
- [x] T024 Write down in amendment 003 when the flags are left out of the context of an AI role per FR-003 (partial)
