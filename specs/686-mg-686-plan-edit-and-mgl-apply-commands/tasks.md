# Tasks: Plan edit and MGL apply commands (MG-686, R6-066)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-plan.md, quickstart.md
**Tests**: required (preamble S5, test-first): `core.r6_studio_plan_apply`, `cli.r6_studio_plan`.

## Phase 1: Setup

- [X] T001 Register the two named tests (sources may start as failing stubs): `core.r6_studio_plan_apply` in tests/core/CMakeLists.txt (program `r6_studio_plan_apply_check` in mg_core_tests, links mg_studio_cli and mg_core, PASS_REGULAR_EXPRESSION `r6_studio_plan_apply_check: OK`, TIMEOUT 300) and `cli.r6_studio_plan` in tests/cli/CMakeLists.txt (Qt test `r6_studio_plan` in mg_qt_tests, MG_WS_EXE and MG_EXE defines, RUN_SERIAL, TIMEOUT 600, offscreen, transcript env `MG_R6_STUDIO_PLAN_TRANSCRIPT`); re-run `cmake --preset windows-msvc-ninja`

## Phase 2: Foundational

- [X] T002 Studio core in src/cli/studio_core.h and src/cli/studio_core.cpp: trailing `Invocation::seed` (the parsed `--seed`), option forwarding for `mgl` (value) and `replace` (flag), `addPlanCommands(Registry&)` declaration, and exact exit mappings `ws.plan.replace` -> 7, `ws.plan.invalid`/`ws.plan.compile`/`ws.plan.print` -> 5, `ws.plan.too_large` -> 2 (no new exit code)
- [X] T003 Shared helpers in src/cli/studio_plan.cpp: read the `--mgl` file (`studio.usage.mgl` missing or > 1 MiB, `studio.io.mgl` unreadable; `file` = last path component, `sha256` of the bytes), the check (`mgl::checkPlan` then `mgl::lintPlan`; diagnostics `{source, code, severity, line, column, path, message, hint}`; no document -> `studio.parse.mgl`, validation or lint errors -> `studio.validation.mgl` with the report as `errorResult`), the change report (by track, by section per FR-007, counts, summary) and the music hash (score hash without the `mgl.plan` key); call `addPlanCommands(r)` from src/cli/studio_commands.cpp

## Phase 3: User Story 1 - Apply a plan (P1)

Goal: `plan apply` commits the checked, compiled plan atomically. Independent test: apply on fixtures and compare with compile + import.

- [X] T004 [P] [US1] core tests in tests/cli/studio/plan/studio_plan_core_check.cpp (MemoryWorkspaceStore fixtures, seeded ids, fixed clock): apply to a fresh song exits 0, one new version kind mgl_compile, plan attached, music hash equals `ws::readLegacy` of the same plan's compile; syntax error -> 4 `studio.parse.mgl` with line/column, validation error and lint error -> 5 `studio.validation.mgl`, each with the store unchanged; dry run exits 0 with unchanged store and the would-be content hash; stale base -> 7 `ws.service.stale`; no base without dry run -> 2 `studio.usage.base_revision`; hand-edited song without `--replace` -> 7 `ws.plan.replace`, with `--replace` -> 0; locked unit changed by the plan -> 7 with the lock named, store unchanged
- [X] T005 [P] [US1] cli test in tests/cli/studio/plan/test_r6_studio_plan.cpp: for R6-004 songs main-01..03 at seed 20261203, `studio plan apply` on a fresh project equals (music hash == score hash) `midigenesis mgl compile --seed 20261203 --project x.mgproj` + `midigenesis_ws import x.mgproj`; an invalid plan exits 4/5 through the real executable and the project files are byte-identical; transcript written
- [X] T006 [US1] Implement `plan apply` with its catalog record in src/cli/studio_plan.cpp (check, base revision required unless dry run, compile guard with `--replace`, `ws::compilePlan` on a person's DocumentBridge with label `plan apply --mgl <file> (studio cli)`, result per contract)

## Phase 4: User Story 2 - Lint and diff (P2)

- [X] T007 [P] [US2] core tests: lint of a valid plan -> 0 with `errors: 0`; lint of the invalid plans -> 4/5 with located diagnostics, no song needed; diff -> 0, store unchanged, counts by track and section equal the dry-run apply with the same seed; edge files: a plan over 1 MiB -> 2 `studio.usage.mgl`, a missing file -> 3 `studio.io.mgl`, the MGL JSON form of a valid plan lints like its text form
- [X] T008 [US2] Implement `plan lint` (song optional) and `plan diff` with catalog records in src/cli/studio_plan.cpp

## Phase 5: User Story 3 - Show (P3)

- [X] T009 [P] [US3] core tests: after apply `plan show` -> attached and the canonical text; on a MIDI-imported song -> none without text; unknown revision -> 2
- [X] T010 [US3] Implement `plan show` with its catalog record in src/cli/studio_plan.cpp

## Phase 6: Polish

- [X] T011 Regenerate docs/lab/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs docs/lab/reference/cli/command-catalog.md --write`) and list the plan commands in docs/cli/README.md
- [X] T012 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_studio_plan_apply|cli\.r6_studio_plan)"` reports Total Tests: 2
- [X] T013 Run the named tests plus `^(core|cli|governance)\.r6_studio` in Release
- [X] T014 Merge main, rebuild, full Release ctest (`--timeout 900`) once for the group (lead's group rule)
- [X] T015 Write evidence under .autonomy/evidence/MG-686/ (commands, exit codes, log sha256, revision, the cli.r6_studio_plan transcript); core-release build/tests are run by the lead's gate (B6)
- [X] T016 Checklist count 0 (`grep -c "\- \[ \]" specs/686-*/checklists/*.md`) and report (P9)

## Dependencies

T001 -> T002 -> T003 -> US1 (T004, T005 before T006) -> US2 (T007 before T008) -> US3 (T009 before T010) -> Polish.
T004/T005 and T007/T009 touch disjoint files from the handlers ([P]); all handlers share src/cli/studio_plan.cpp (sequential).

## Implementation strategy

MVP = US1 (apply). US2 and US3 reuse its helpers.
