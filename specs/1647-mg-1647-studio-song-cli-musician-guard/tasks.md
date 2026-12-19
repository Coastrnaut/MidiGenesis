# Tasks: An expectation explanation that names only what the model reads

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/melody-expectancy.md](contracts/melody-expectancy.md)

**Tests**: requested by the acceptance (`backlog.cap_0233.ac01_expectation_explanation_only_model_inputs`).

## Phase 1: Setup

- [X] T001 Register `expectancy_explain_check` (mg_core_tests) and the test `backlog.cap_0233.ac01_expectation_explanation_only_model_inputs` (PASS_REGULAR_EXPRESSION "expectancy_explain_check: OK") in `tests/analysis/CMakeLists.txt`

## Phase 2: Foundational

- [X] T002 Add `ExpectancyInputs` {pitchBeforePrevious (-1 = absent), previousPitch, pitch}, `kExpectancyInputNames` = {"pitch_before_previous", "previous_pitch", "pitch"} and `breakdown(const ExpectancyInputs&)` in `include/midigenesis/generators/melodic_expectation.h` and `src/generators/melodic_expectation.cpp`; the three-argument `breakdown` calls it, so scores are unchanged

## Phase 3: User Story 1 - See why a melody note is expected or surprising (P1)

**Independent test**: five planted changes leave the explanation byte-identical; one changed pitch changes it; names equal the model list.

- [X] T003 [US1] Write `tests/core_standalone/expectancy_explain_check.cpp`: a song with a lead and a bass; the explanation's `model_inputs` equal `kExpectancyInputNames`; every note's `inputs` keys are exactly those names; plant loudness, length, program, channel and an extra track one at a time and compare the JSON bytes; change one melody pitch and see notes i..i+2 change; the second note has `pitch_before_previous` null and total = proximity; a one-note melody gives `too_short`; no pitched track is refused
- [X] T004 [US1] Add `melodyTrack()`, `melodyLine()`, `explainExpectancy()` and `expectancyExplanationJson()` in `include/midigenesis/analysis/expectancy_explain.h` and `src/analysis/expectancy_explain.cpp` (highest note per start; lead role first, else first pitched non-drum track; values rounded once to 6 decimals; schema `mg.studio.melody_expectancy/1`)
- [X] T005 [US1] Add `studio melody expectancy` in `src/cli/studio/studio_song_measure.cpp` (closed params `branch`, `track`; `studio.usage.track` exit 2; side effect read; examples: one explanation with exit 0 and one `--params` with an extra input refused with exit 2, FR-005), declare `addSongMeasureCommands` in `src/cli/studio/studio_core.h` and call it in `src/cli/studio/studio_commands.cpp`

## Phase 4: Polish

- [X] T006 Regenerate the command catalogue, CLI reference, interface index and studio action audit with `cmake/regen_generated.cmake`
- [X] T008 Build Release and run the feature test, `generators.*expect*` and the studio catalogue suites

## Dependencies

T002 before T004; T004 before T005; T003 is written before T004 and run after it.

## Parallel example

T003 (test) and T002 (model) touch different files.

## Implementation strategy

One story; the command (T005) is a thin layer over the core function so the check covers both.

- Deferred (not a task of this branch): the `tests/test-audit.tsv` row comes from the lead's census regeneration (`mg_repo_check test-audit --write` on the release census); owner rule 2026-12-19, minimal builds and own tests, leaves it to the gate.

## Converge 2026-12-19

Assessed the code against spec, plan and tasks after the targeted build: no unbuilt work; nothing appended.
