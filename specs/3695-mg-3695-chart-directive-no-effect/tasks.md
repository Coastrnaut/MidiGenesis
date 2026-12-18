# Tasks: MG-3695 · CHART 3 warning for directives with no MIDI effect

**Input**: spec.md, plan.md, research.md, data-model.md and contracts/diagnostic.md in this folder.

## Phase 1: Foundational

- [x] T001 In src/mgl/chart_codes.cpp, add a kRead rule mapping the prefix `warning: ` plus the directive wording (`warning: SOUND writes nothing`, `warning: PROGRAM writes nothing`) to `chart.directive.no_effect` with severity W. It goes before any generic rule.
- [x] T002 In include/midigenesis/mgl/chart_check.h, set `kCheckRulesV3 = "mgchart-check/6"`. Add a comment naming MG-3695 and that CHART 3 gains the warning.

## Phase 2: User Story 1 - SOUND and PROGRAM warn in CHART 3 (P1)

- [x] T003 [US1] In src/mgl/chart_reader.cpp, at the end of `doSound` (after all value checks) and in the PROGRAM branch (after the existing note), call `say(n, ...)` when `v3()` with the data-model wording. Pass the line number into doSound.

## Phase 3: User Story 2 - Earlier versions unchanged (P1)

- [x] T004 [US2] Add planted cases to tests/mgl/chart_format3_check.cpp:
  - CHART 3 with SOUND and PROGRAM: two warnings on those lines, accepted, rules `/6`;
  - a bad SOUND: `chart.range.value` and no warning;
  - CHART 2 with the same lines: no `chart.directive.no_effect`, rules `/4`;
  - MIDI built with and without the two lines: identical, for both versions.

## Phase 4: User Story 3 - The reference names the code (P2)

- [x] T005 [US3] In docs/mgl/chart.md:
  - add `chart.directive.no_effect` to the refusal table as a warning (CHART 3: a SOUND or PROGRAM line, which writes nothing into the MIDI);
  - name it in the Refusals fields of `header.sound` and `pattern.program`.

## Phase 5: Polish

- [ ] T006 Build Release through the build token. Run the test-pool ctest `chart_reference|chart_format3|^(chart|mgl|nollm)\.` and the factory tests (`^(core|cli)\.factory_`). Record the results in quickstart.md.

## Dependencies

T001 and T002, then T003, then T004 and T005, then T006.
