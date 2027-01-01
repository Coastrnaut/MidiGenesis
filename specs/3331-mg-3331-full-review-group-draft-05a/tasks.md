# Tasks: MG-3331 Control response at a fixed seed

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-response.md, quickstart.md

**Feature regex**: `^(backlog\.mg3331\.|cli\.studio_plan_response$)`.

**Touched-area regexes** (cycle-time rule 2):
- `^(cli\.studio\.|cli\.studio_plan|core\.r6_energy_response|test_r6_studio_plan)`;
- `ctest --preset agent-ninja-product`, because tests/ and CMake files change.

**State 2026-12-31**: written with research's five sentences (spec, session 2026-12-25), syntax checked only. Not built, no test
run and no planted fault run. Every task stays open until a build, the runs and an outside reader. The older text of the tasks (one
status per track in an order of precedence, notes per beat) is replaced by the text below.

**Planted faults** (each must make its check fail):
- `inactive-as-small-change`: an inactive track with bars and counts of 0 (`ac01_inactive`);
- `override-as-inactive`: an overridden track given as `inactive` (`ac11_overridden`);
- `cause-instead-of-change`: an overridden track given as `same` while its velocities move (`ac11_overridden`, CLI);
- `velocity-folded`: a velocity change counted as one note removed and one added (`ac02_notes_per_bar`, `ac03_notes_vs_velocity`);
- `mean-of-the-bar`: the difference of the bar means instead of the mean over pairs (`ac02_notes_per_bar`: -6 instead of 10);
- `per-beat`: density per beat of the metre (`per_quarter_in_other_metre`);
- `density-as-parameter`: DENSITY matched with the engine's `density` (`density_is_not_the_parameter`);
- `no-line-as-same`: a control that changes no line reported as `same` (`ac05_refused`, CLI);
- `clamp-silent`: an out-of-range value compiled instead of refused (`ac05_refused`, CLI);
- `second-control`: the B plan also changes TENSION (`ac08_one_control`).

## Phase 1: Setup

- [x] T001 Create include/midigenesis/mgl/plan_response.h with the types of data-model.md, `LoadFn`, `EngineParamFn`,
  `controlResponse`, `registeredEngineParam` and `toJson`.

## Phase 2: Foundational

- [x] T002 In src/mgl/plan_response.cpp: the refusals before any compile (value, same_value, section, no_line); the lines in
  which the two plans differ and `only_this_control`; both songs through the LoadFn, `unavailable` with the value that failed;
  `arrangement_same` (sections with name, first bar and length; track names), without an exception for the test part of `--probe`.
- [x] T003 Create tests/core_standalone/plan_response_check.cpp, whose plan text is written in the file, and register it in
  tests/core/CMakeLists.txt, one CTest test `backlog.mg3331.<case>` per case. The plan has drums (`energy` and `velocity`, with
  `IN CHORUS { PARAM energy = 0.5 }`), a bass, a pad whose engine has neither `energy` nor `swing`, and a lead that writes
  `PARAM density = 2`.

## Phase 3: User Story 1 - what one control changed, bar by bar (P1)

- [x] T004 [US1] In plan_response.cpp, the per-track and per-bar comparison of FR-003 and FR-004.
- [x] T005 [US1] Cases:
  - `ac02_notes_per_bar` (CX007-0232): exact counts, the paired mean, both means and notes per quarter note on a planted song;
    `doubled_note`, `per_quarter_in_other_metre`;
  - `ac03_notes_vs_velocity` (CX007-0238): the pad has 0 added, 0 removed and louder notes, on the product's own songs;
  - `ac04_fields_apart` (CX012-0008): articulation, controllers and notes at the limit have their own fields;
  - `ac07_per_instrument` (CX014-0208): every track has name, role and engine;
  - `ac08_one_control` (CX015-0023 and CX017-0039): two SECTION lines, `only_this_control`, `arrangement_same`, and another
    arrangement named;
  - `ac10_section` (CX016-0056): only the chorus line and the chorus bars; a planted change outside is counted under `outside`;
  - AC-9 (CX015-0169) is covered by the exact counts of `ac02_notes_per_bar`: no hash can give them.

## Phase 4: User Story 2 - why nothing changed (P1)

- [x] T006 [US2] In plan_response.cpp, the causes apart from the result, and the effective values with their step (FR-002).
- [x] T007 [US2] Cases:
  - `ac01_inactive` (CX002-0003): swing on the test part; the pad is `same` and `inactive`; a swing engine without the setting is
    `not_set`;
  - `ac06_effective` (CX014-0179): effective values and steps; a planted whole-number engine gives `rounded`, and
    `unchanged_at_seed` when the values stay apart;
  - `ac11_overridden` (CX016-0105): beside `changed` with energy, and beside `same` with DENSITY;
  - `density_is_not_the_parameter`, `added_removed`.

## Phase 5: User Story 3 - values that cannot be compared (P2)

- [x] T008 [US3] The row `plan response` in src/cli/studio/studio_plan.cpp, beside the plan rows (contract).
- [x] T009 [US3] `ac05_refused` (CX012-0064), `unavailable` and `repeat` in the core check, and
  tests/cli/studio/plan/plan_response_cli.cmake, registered as `cli.studio_plan_response`: both studio programs, the person's
  text, an unavailable value with exit 0, the six usage refusals, equal bytes, no file written, and a stored song that keeps its
  newest version (SC-003). Then renew command-catalog.md, cli-reference.md and interface-index.json with their generator.

## Phase 6: Polish

- [x] T010 Through the test pool, run the feature regex, the touched-area regexes and agent-ninja-product, and report the
  result. No provider calls; mg_core stays Qt-free.
  - The ten planted faults were not run. Decision 494 applies: none of the five areas. Ordinary tests: backlog.mg3331.* and cli.studio_plan_response (gate 41).

## Dependencies

- T001 comes first, then T002 and T003.
- T004 and T005 follow T002.
- T006 and T007 follow T004.
- T008 and T009 follow T006.
- T010 comes last.

The split MG-3331c is the studio window view. MG-3331b was not needed: this feature holds all causes.
