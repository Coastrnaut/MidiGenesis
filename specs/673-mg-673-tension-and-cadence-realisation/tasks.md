# Tasks: TENSION and CADENCE realisation (MG-673, R6-013)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/realisation.md, quickstart.md
**Tests**: required (test-first): `core.r6_tension_realised`, `core.r6_cadence_realised`; existing suites (`core.mgl_`,
`mgl.`, `unit.`) stay green.

## Phase 1: Setup

- [x] T001 Register `core.r6_tension_realised` (program `r6_tension_realised_check`, fixture dir argument) and `core.r6_cadence_realised` (program `r6_cadence_realised_check`) with PASS_REGULAR_EXPRESSION `...: OK` in tests/core/CMakeLists.txt; re-run `cmake --preset windows-msvc`

## Phase 2: Foundational

- [x] T002 Add `gen::CadenceCue` {start, end, type, root, targets} and `gen::FormCue` {sectionIndex = -1, sectionCount = 0, optional tension, cadences} and `StrategyInput::form` (default empty) in include/midigenesis/generators/math.h
- [x] T003 Declare `gen::applyTensionShape(notes, tension, role, ctx, low, high, rng)` in include/midigenesis/generators/tension.h and `mgl::cadenceMet` / `mgl::tensionRealisationDiagnostics` in include/midigenesis/mgl/directives.h (stubs that do nothing / report met, so the red tests compile)

## Phase 3: User Story 1 - A declared tension curve is audible (P1)

**Goal**: TENSION realised in density, register and dynamics; ne_* read the cue. **Independent test**: `core.r6_tension_realised`.

- [x] T004 [US1] Write tests/core_standalone/r6_tension_realised_check.cpp: planted R6-004 songs (plan §Planted fixtures, seeds 1-3) with Spearman(declared, realised index) >= 0.7 per song and seed and each component > 0 (US1-1, US1-2); monotone pair 0.9 vs 0.1 with register and duplicate checks (US1-3); no-TENSION byte identity against a hash list captured from the pre-feature build of main f75e3cb3 before implementation (US1-4); TENSION 0.5 identity (US1-5); drums dynamics-only (US1-6); `ne_piecewise_target` run directly with and without a FormCue tension 0.9/0.1 (US1-7); TENSION flags on a theme-only and a drums-only section, none on realised sections (US3-1, US3-2, US3-4)
- [x] T005 [US1] Build and run `core.r6_tension_realised`; record the red result in .autonomy/evidence/MG-673/<stamp>/red.log
- [x] T006 [US1] Implement `gen::applyTensionShape` (density: onset-group removal/splitting, register: octave moves; share |t - 0.5|, drums no-op) in src/generators/tension.cpp
- [x] T007 [US1] Shift per-bar targets by the declared tension offset when `in.form.tension` is set in src/generators/narrative_energy.cpp
- [x] T008 [US1] In src/mgl/compiler.cpp: build the FormCue (section index/count, tension, cadence cues in the section) for every ENGINE cell, and call `applyTensionShape` after `applyTension` with substream `mgl/<track>/<section>/tension_shape`
- [x] T009 [US1] Implement `tensionRealisationDiagnostics` (theme-only / muted: declared but not realised; drums-only: realised as dynamics only) in src/mgl/directives.cpp and append its warnings in src/mgl/compiler.cpp
- [x] T010 [US1] Build and run `core.r6_tension_realised` green

## Phase 4: User Story 2 - Cadence targets are met at declared ends (P1)

**Goal**: every played cadence point meets its targets; phrase_* read the cue. **Independent test**: `core.r6_cadence_realised`.

- [x] T011 [US2] Write tests/core_standalone/r6_cadence_realised_check.cpp: planted plans (4 types x keys C_MAJOR, G_MAJOR, F_MAJOR, D_MINOR x lead variants melody / `phrase_sentence` / `ne_piecewise_target`, seeds 1-5, 8-bar section: points at bars 4 and 8) checking lead arrival pc and hold, bass root, chord top (US2-1, US2-2); no-CADENCE no-TENSION byte identity (US2-3); DENSITY 0 flag (US3-3); no false flag (US3-4)
- [x] T012 [US2] Build and run `core.r6_cadence_realised`; record the red result in the same red.log
- [x] T013 [US2] Place the cadence arrival at the cue's cadence points in src/generators/phrase_architecture.cpp
- [x] T014 [US2] Implement `mgl::cadenceMet` in src/mgl/directives.cpp
- [x] T015 [US2] In src/mgl/compiler.cpp record `cadenceMet` per cadence point and pitched ENGINE cell and warn `mgl.compile.no_effect` at `/harmonies/<h>/cadences` for a point with cells where none has a note or one with a note misses its target (naming the tracks)
- [x] T016 [US2] Build and run `core.r6_cadence_realised` green

## Phase 5: User Story 3 - Unrealised declared fields are flagged (P2)

**Goal**: declared-not-realised warnings (covered by T004/T009 and T011/T015). **Independent test**: the flag parts of both named tests.

- [x] T017 [US3] Confirm both named tests assert presence and absence of each warning (path, code, message words from contracts/realisation.md) in tests/core_standalone/r6_tension_realised_check.cpp and tests/core_standalone/r6_cadence_realised_check.cpp

## Phase 6: Polish and cross-cutting

- [x] T018 Update the `section.tension` description in src/mgl/coverage.cpp and regenerate docs/mgl/coverage-matrix.md (the model reference text in src/mgl/examples.cpp stays unchanged: prompt pins belong to the prompt-kit chore; plan.md Known issues)
- [x] T019 Run the full Release ctest; re-pin every pinned hash that moved because its plan declares TENSION or CADENCE, listing old and new hash in plan.md `Known issues` (FR-008)
- [x] T020 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)"` gives Total Tests: 2
- [x] T021 Run the named tests in windows-msvc-release (core-release build and tests: skipped in the slot per lead override B6; the gate covers them)
- [x] T022 Write evidence under .autonomy/evidence/MG-673/<stamp>/ (README: command, exit code, log sha256, revision; `%USERPROFILE%` redaction)
- [x] T023 Checklist count: `grep -c "\- \[ \]" specs/673-mg-673-tension-and-cadence-realisation/checklists/*.md` prints 0 for each file
- [x] T024 Merge main, Release build, full Release ctest, final P9 report

## Dependencies

- T001-T003 before every story. US1 (T004-T010) and US2 (T011-T016) both edit src/mgl/compiler.cpp and src/mgl/directives.cpp, so they run in sequence (US1 first). US3 depends on US1 and US2. Polish last.

## Parallel opportunities

- T006 (tension.cpp) and T007 (narrative_energy.cpp) touch disjoint files; T013 (phrase_architecture.cpp) and T014 (directives.cpp) too. Everything else is sequential.

## Implementation strategy

- MVP: US1 (tension curve realised and flagged). Then US2 (cadence check and flag), then polish and hash re-pinning.
