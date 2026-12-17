# Tasks: Experiment plan scaffold from a step and its parent

**Input**: specs/3648-mg-3648-experiment-plan-scaffold/ (spec.md, plan.md, research.md, data-model.md,
contracts/scaffold-cli.md, quickstart.md)

**Tests**: requested (AC-3 round-trip test): scripts/experiments/review/tests/scaffold_test.py, CTest
`core.experiment_scaffold`.

## Phase 1: Setup

- [X] T001 Register `core.experiment_scaffold` in tests/cli/CMakeLists.txt (Python `-I -B` scaffold_test.py with the
  midigenesis binary folder as argument, MG_BIN_DIR set, TIMEOUT 600), next to core.experiment_runner_fixes

## Phase 2: Foundational

- [X] T002 Runner accepts and ignores a top-level `"$fields"` object: add it to the allowed plan keys in `normalized()`
  in scripts/experiments/review/experiment.py (FR-007)

## Phase 3: User Story 1 - turn a registered step into a runnable plan (P1, MVP)

Independent test: scaffold from funk-002 and a step made from it, run the plan, compare sha256.

- [X] T003 [US1] In scripts/experiments/review/experiment.py add the note reader: sections 1..N from the parent's
  `SECTION` lines, lanes from coverage.expected on the parent and on the step, per lane and section `chart-extract --lane L --section N
  --boundary-policy preserve` notes for P and S (FR-002)
- [X] T004 [US1] In scripts/experiments/review/experiment.py add the differ: one edit item per changed note with only
  the changed fields among pitch, start, duration, velocity ("index" 1-based; "start" section-relative; at most 4096),
  sorted by (section, lane, index) (FR-003)
- [X] T005 [US1] In scripts/experiments/review/experiment.py add `scaffold()` and the `scaffold` subcommand: options of
  FR-001, parent MIDI beside P or exported beside the plan (FR-005), pinned reference (FR-004), budget
  `{"workers": 1, "seconds": 300}`, default question, plan written once as canonical JSON (FR-013), `--out` must not
  exist
- [X] T006 [US1] Verification in scripts/experiments/review/experiment.py: run the plan with one worker in a fresh
  temporary workspace, report `reproduced` true/false/null with step and candidate sha256 and the stop reason, remove
  the workspace, exit 0/3 (FR-009, FR-010)
- [X] T007 [US1] Round trip in scripts/experiments/review/tests/scaffold_test.py: build a step from funk-002 with
  pitch, start, duration and velocity changes in two lanes and sections; scaffold; check report reproduced true and a
  separate runner run gives the step's sha256; check the parent's MIDI export when no .mid exists; check the parent,
  step and their MIDI bytes are unchanged (AC-1, AC-3, FR-011)

## Phase 4: User Story 2 - fields and allowed kit/mix values (P2)

- [X] T008 [US2] kit/mix validation (`^[0-9a-f]{64}$` or `symbolic`; refusal lists the allowed forms, no file) and the
  `$fields` block (lane, section, index, pitch, start, duration, velocity, reference lane/section/lead/lead_section,
  kit, mix) in scripts/experiments/review/experiment.py; test `--kit none` and the field list in
  scripts/experiments/review/tests/scaffold_test.py (FR-006, FR-007, AC-2)

## Phase 5: User Story 3 - refusals (P3)

- [X] T009 [US3] Refusals in scripts/experiments/review/experiment.py (note count differs naming lane, section and
  counts; equal charts; section count differs; over 4096) with tests in
  scripts/experiments/review/tests/scaffold_test.py (FR-008)

## Phase 6: Polish

- [X] T010 Document the command, options, plan schema, edit-item fields and kit/mix values in docs/cli/README.md
  (FR-012, AC-4)

## Dependencies

T001, T002 → T003 → T004 → T005 → T006 → T007; T008 and T009 after T005; T010 last. US2 and US3 depend on US1's
command (same file).

## Parallel opportunities

T001 (CMake) and T010 (README) touch separate files from experiment.py; everything in experiment.py is sequential.

## Implementation strategy

MVP is US1 (T001-T007). Then US2 and US3 in the same file, then the README.

## Phase 7: Convergence

- [X] T011 Document in docs/cli/README.md the refusal of a step whose charts differ but whose note values do not (no
  indexed edit to write; the runner needs 1..4096 edits) per FR-008 (unrequested)
