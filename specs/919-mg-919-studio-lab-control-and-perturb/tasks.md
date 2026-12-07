# Tasks: `studio lab control` and `studio lab perturb` (MG-919)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lab-inputs-cli.md, quickstart.md
**Tests**: required by the ledger acceptance (core.r7_lab_control, core.r7_lab_perturb, cli.r7_lab_control).
Draft code already in the working tree covers T002 and T003 (uncommitted at task generation).

## Phase 1: Setup

- [x] T001 Inputs: MG-917's real-studio SMF fixtures of the development plans (tests/fixtures/r7/smf) and synthetic songs in tests/fixtures/r7/lab/ (drum-only, empty, 6/8 metre with a tempo change, notes at tick 0 for jitter clamping), each with the class it belongs to (D, S, P)

## Phase 2: Foundational

- [x] T002 E59 controls in include/midigenesis/generators/lab_controls.h and src/generators/lab_controls.cpp: controlShape ("tempo default 500000, metre default 4/4, quarters = ceil(max end / ppq / bar_q) * bar_q, at least one bar"), controlNotes for constant (E59 chord), arpeggio and random over the core RandomStream, refusal lab.control.metre ("numerator 0 or denominator above 1920"), controlSmf through writeControl
- [x] T003 E64 perturbations and E02 swap in include/midigenesis/analysis/lab_perturb.h and src/analysis/lab_perturb.cpp: PyRandom (CPython random.Random), perturbStrength levels, perturb (displace, transpose-top, jitter; not applicable without a pitched non-drum note, drums = channel index 9), barTicks, swapPair, swapNotes

## Phase 3: User Story 1 - E59 controls (P1)

- [x] T004 [US1] `lab control` handler and catalog row in src/cli/studio_music_inputs.cpp (kind, seed required, --like SMF, shape in the result)
- [x] T005 [P] [US1] core.r7_lab_control in tests/r7/lab/lab_check.cpp: shape equals E59's shape and every song x kind x seed sha256 equals the pinned E59 values (tests/fixtures/r7/lab/expected/oracle.json); metre refusal; registered in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - perturbations and swap (P1)

- [x] T006 [US2] `lab perturb` handler and catalog row in src/cli/studio_music_inputs.cpp (displace, transpose-top, jitter with --strength 1..3 and --seed; swap with --plan and no seed needed; --plan with another kind or missing for swap exits 2; not_applicable writes nothing)
- [x] T007 [P] [US2] core.r7_lab_perturb in tests/r7/lab/lab_check.cpp: PyRandom draw test (getrandbits 32/64, randbelow, sample in both set-size branches, randint) against pinned random.Random outputs; every song x kind x level x seed sha256 and moved count equal E64; drum-only not_applicable; swap sha256 equal E02 on the development plans with a pair

## Phase 5: User Story 3 - catalog and CLI (P2)

- [x] T008 [US3] cli.r7_lab_control in tests/r7/lab/lab_cli.cmake on both hosts: control and perturb outputs equal the pinned sha256, failure exits (2, 3, 5, 7), dry run, repeat byte-identical, no absolute path, the real-output fixture regenerated and compared, condition-9 key-presence check; registered in tests/cli/CMakeLists.txt

## Phase 6: Polish and cross-cutting

- [x] T009 Run the Python oracle once (scratch script importing the unchanged e59/e64/e02 analysis.py); commit tests/fixtures/r7/lab/expected/oracle.json; record script, inputs by class, verdicts and path-map row proposals in specs/919-mg-919-studio-lab-control-and-perturb/equivalence.md
- [x] T010 Capture the real CLI outputs into tests/fixtures/r7/lab/real/ with a manifest
- [x] T011 Regenerate the command catalog, studio action audit and studio.py api block
- [x] T012 Release build and `ctest -R "^(core\.r7_lab_control|core\.r7_lab_perturb|cli\.r7_lab_control)$"` through the build token
- [x] T013 Group merge of main and full Release ctest; confirm `git diff main -- scripts/experiments` touches only the generated studio.py api block (FR-011)

## Dependencies

T002/T003 before T004/T006; T001 before T005/T007/T009; T009 before T005/T007/T008; T004/T006 before T008/T010; all
before T011-T013. US1 and US2 are independent after Phase 2.

## Implementation strategy

MVP: US1 (E59 controls, the pinned behaviour). Then US2 and the CLI story.

## Analysis (2026-12-07)

Coverage: FR-001..003 T002+T004+T005, FR-004 T003+T006+T007, FR-005 T003+T006+T007, FR-006 T003+T006+T007, FR-007 T004+T006,
FR-008 T004+T006+T008+T011, FR-009 T001+T009, FR-010 T008+T010, FR-011 T013; SC-001 T005, SC-002 T007, SC-003 T012,
SC-004 T008, SC-005 T008. Finding fixed in place (analyze): T006 lacked the --plan misuse exits and the optional swap
seed (edge cases, contract). No constitution conflict, no unresolved ambiguity, no duplicate requirement; the cli test name
(cli.r7_lab_control) covers both commands, stated in T008 and the plan.

## Phase 7: Convergence

- [x] T014 State in specs/919-mg-919-studio-lab-control-and-perturb/spec.md FR-011 that the only change under scripts/experiments is the generated client api block of studio.py (written by goldens_update CLASS=catalogs, as T011 requires), so T013 checks that `git diff main -- scripts/experiments` touches only that block per FR-011 (contradicts)
