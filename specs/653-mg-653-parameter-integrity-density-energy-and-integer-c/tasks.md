# Tasks: Parameter integrity: density, energy and integer checks (MG-653, R6-015)

**Input**: spec.md, plan.md, data-model.md, contracts/cli-param-integrity.md, quickstart.md
**Tests**: required (test-first). Named tests: `core.r6_energy_response`, `cli.r6_param_integrity`.

## Phase 1: Setup

- [ ] T001 Record the pre-feature default-energy fingerprints of the six drum engines (catalogue fixture, 4 bars, register 35..81, seed 7) from the current build for pinning in tests/core_standalone/r6_energy_response_check.cpp
- [ ] T002 Register `core.r6_energy_response` (program r6_energy_response_check) and `cli.r6_param_integrity` (cmake -P tests/cli/r6_param_integrity.cmake) in tests/CMakeLists.txt; re-run `cmake --preset windows-msvc`

## Phase 2: Foundational

- [ ] T003 Add `cli/param_parse.cpp` to `add_executable(midigenesis ...)` in src/CMakeLists.txt (still `target_link_libraries(midigenesis PRIVATE mg_core)` only) and create the empty module src/cli/param_parse.h / src/cli/param_parse.cpp

## Phase 3: User Story 1 - Every drum energy value acts (P1)

**Independent test**: `core.r6_energy_response`

- [ ] T004 [US1] Write tests in tests/core_standalone/r6_energy_response_check.cpp: grid 0.0..1.0 step 0.1 adjacent fingerprints differ for all 6 engines (60 pairs), 0.1 vs 0.4 differ, total velocity non-decreasing, total and mean higher at 1.0 than at 0.0, default fingerprint equals the T001 pins, catalogue version == 2, energy description mentions the continuous velocity response; confirm it fails before T005-T006
- [ ] T005 [US1] Apply the energy velocity factor `1 + 0.5 * (energy - 0.7)` (times the velocity scale, lround, clamp 1..127) to every hit in `generateDrums` in src/generators/rhythm_arrangement.cpp
- [ ] T006 [US1] Register the six drum strategies with version 2 and extend the `energy` description in src/generators/catalog.cpp
- [ ] T007 [US1] Update step `drum_energy` in tests/core_standalone/chord_aware_engines_check.cpp to compare pattern fingerprints (onsets and keys, velocity ignored) so the threshold documentation check stays valid

## Phase 4: User Story 3 - Fractional and malformed CLI values (P1)

**Independent test**: `cli.r6_param_integrity`

- [ ] T008 [US3] Write tests/cli/r6_param_integrity.cmake cases for US3 scenarios 1-8 (rounded warning `cli.param_rounded`, `--strict` exit 5 with no files, integer `pulses=7.5` equals `pulses=7`, malformed values exit 2, duplicate exit 2, option rounding `cli.option_rounded` for `--bars/--start-bar/--seed`, generate `--seed 7.5` and `--tempo 120abc`, as-given values silent, MGL `mgl.sem.param_truncated` kept), writing a transcript; confirm it fails before T009-T011
- [ ] T009 [US3] Implement `parseNumber`, `parseParamItems`, `resolveParam`, `wholeOption` and `ParamRecord` in src/cli/param_parse.h / src/cli/param_parse.cpp (actions `as_given`, `default`, `rounded`, `no_effect`; codes `cli.param_rounded`, `cli.option_rounded`, `cli.param_no_effect`)
- [ ] T010 [US3] Use the parser in `cmdPreview` (params, `--seed`, `--bars`, `--start-bar`, `--strict`) in src/cli/main.cpp; range check on the requested value (`registry.param_range`, exit 5)
- [ ] T011 [US3] Use the parser in `requestFrom` for generate `--seed` and `--tempo` in src/cli/main.cpp (thread `--strict`)

## Phase 5: User Story 4 - No-effect values reported (P1)

- [ ] T012 [US4] Add cases to tests/cli/r6_param_integrity.cmake: a non-default value with unchanged output warns `cli.param_no_effect` (exit 0, also with `--strict`), `energy=0.1` on drums_rock prints no such warning, a value equal to the default records action `default`
- [ ] T013 [US4] Implement the rerun-at-default comparison in `cmdPreview` in src/cli/main.cpp

## Phase 6: User Story 2 - Drum velocity parameter (P2)

- [ ] T014 [US2] Add velocity cases to tests/core_standalone/r6_energy_response_check.cpp (0.5 vs 1.5: same onsets/keys, higher mean; 1.0 equals absent; 3.0 refused `registry.param_range`; parameter is opt-in)
- [ ] T015a [US2] Add the opt-in `energy_velocity` switch (integer 0..1, default 1) in src/generators/catalog.cpp and include/midigenesis/generators/generators.h; set it to 0 in the full-song engine in src/generators/song.cpp; tests in tests/core_standalone/r6_energy_response_check.cpp (0 = threshold-only, default unchanged, declaration)
- [ ] T015b [US2] Keep section ENERGY threshold-only for drum engines in src/mgl/compiler.cpp unless `PARAM energy_velocity` is given; MGL cases in tests/core_standalone/r6_energy_response_check.cpp (PARAM energy acts, section ENERGY pinned, opt-in acts)
- [ ] T015 [US2] Add `velocityScale` to `DrumSpec` in include/midigenesis/generators/generators.h and declare `{"velocity", 0.25, 1.5, 1.0, ..., integer false, optIn true}` on the drum strategies in src/generators/catalog.cpp

## Phase 7: User Story 5 - Parameter record manifest (P2)

- [ ] T016 [US5] Add manifest cases to tests/cli/r6_param_integrity.cmake (schema `midigenesis.param_record` version 1 with fields per data-model.md, two runs byte-identical, missing folder exit 3)
- [ ] T017 [US5] Implement `--manifest FILE.json` (atomic write, deterministic key order, no paths/timestamps) in src/cli/main.cpp and update the usage line

## Phase 8: Polish and evidence

- [ ] T018 Update docs naming drum energy behaviour (docs/mgl/model-reference.md or catalogue docs if they state the threshold-only response) and the CLI usage text
- [ ] T019 Build windows-msvc-release (belownormal, -j 8); re-pin any golden that changed only because of the versioned energy change and list each in the evidence
- [ ] T020 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_energy_response|cli\.r6_param_integrity)"` reports Total Tests: 2
- [ ] T021 Run the named tests; merge main; rebuild; run the full Release ctest (-j 8, belownormal); core-release build/tests skipped (B6, the gate covers them)
- [ ] T022 Write evidence under .autonomy/evidence/MG-653/ (commands, exit codes, log sha256, revision, transcript)
- [ ] T023 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), final report (P9)

## Dependencies

Setup (T001-T002) -> Foundational (T003) -> US1 (T004-T007) and US3 (T008-T011) in parallel -> US4 (needs T010) -> US2 (needs T005) -> US5 (needs T010) -> Polish.

## Parallel examples

- T004 (core test file) and T008 (CLI test script) touch disjoint files.
- T005/T006 (generators) and T009 (cli parser) touch disjoint files.

## Implementation strategy

MVP = US1 + US3 (the two silent-ignore defects); then US4, US2, US5; then evidence.
