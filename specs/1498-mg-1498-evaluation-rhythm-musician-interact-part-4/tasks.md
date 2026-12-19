# Tasks: MG-1498 phase step length

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/phase-step.md](contracts/phase-step.md)
**Tests**: requested by the acceptance (`backlog.cap_0162.ac04_phase_step_length_setting`).

## Phase 1: Setup

- [X] T001 Register test program `phase_step_check` (runner mg_core_tests, links mg_core) as `backlog.cap_0162.ac04_phase_step_length_setting` with PASS_REGULAR_EXPRESSION "phase_step_check: OK" in tests/generators/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add a `step` argument (default 2) to `phaseOffset(bar, n, step)` = floor(bar / step) mod n and `phaseCycleBars(n, step)` = step x n in include/midigenesis/generators/minimalism_phase.h and src/generators/engines/minimalism_phase.cpp

## Phase 3: User Story 1 - set how often the second voice moves (P1)

**Independent test**: L = 1..4 over 16 bars, offset changes only at group starts; default equals the old rule.

- [X] T003 [US1] Declare ParamSpec `step_bars` (min 1, max 16, def 2, integer, "bars per phase step of the upper voice") on `mp_phase_shift` only, in registerMinimalismPhaseStrategies in src/generators/engines/minimalism_phase.cpp
- [X] T004 [US1] In phaseShift use step = in.param("step_bars") (2 when absent): offset phaseOffset(b, N, step); drift bar when b % step == step - 1, in src/generators/engines/minimalism_phase.cpp
- [X] T005 [US1] Test: offsets of the upper voice per bar for L = 1..4 (16 bars), drift bars, default equals the old rule floor(b / 2) mod N on 5 seeds and equals an explicit step_bars = 2 (default output hash c18f36e42ad3 unchanged in tests/catalog/parameter-contracts.tsv), refusal of 0, 17 and 2.5, in tests/core_standalone/phase_step_check.cpp

## Phase 4: User Story 2 - the setting survives save and reopen (P1)

**Independent test**: MGL with `PARAM step_bars = 3` parse, format, parse again: value 3 and identical notes.

- [X] T006 [US2] Test: MGL song with `ENGINE mp_phase_shift; PARAM step_bars = 3` is formatted and reparsed; the reopened track still has step_bars 3 and both compile to identical notes; the compiled upper voice moves every 3 bars, in tests/core_standalone/phase_step_check.cpp

## Phase 5: Polish

- [X] T007 Regenerate the catalogue fixtures and generated references that list strategy parameters (tests/catalog/metadata.json via catalog_metadata_tool metadata-write with the step_bars unit in src/generators/catalog_units.inc; tests/catalog/parameter-contracts.tsv via catalog_verify_tool params --write) with the project's own generator, and run the catalog and minimalism tests
- [X] T008 Build `mg_core_tests` targets and run `ctest -R "ac04_phase_step_length_setting|minimalism|catalog"` through the test token

## Dependencies

T001, T002 → T003 → T004 → T005, T006 → T007 → T008. US2 relies on US1's parameter.

## Implementation strategy

MVP is US1 (the parameter and rule); US2 is a test-only proof since strategy parameters already round-trip through MGL.
