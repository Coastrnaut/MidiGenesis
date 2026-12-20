# Tasks: No silent recorded-only MGL constructs (MG-1401)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/no-effect-constructs.md

## Phase 1: Setup

- [x] T001 Confirm the slot builds `mg_core_tests` and `midigenesis` (agent-ninja-release) and note the starting results of `^mgl\.` and `core.r6_mgl_version_corpus` in tests/ (no file change)

## Phase 2: Foundational

- [x] T002 Move the FOLLOW, THEME-beside-ENGINE and unplaced-PHRASE reports out of `reportUnrealized` in src/mgl/compiler.cpp, leaving GENRE only (FR-004)

## Phase 3: User Story 1 - FOLLOW and THEME are never silently ignored (P1)

**Independent test**: planted plans give `mgl.compile.no_effect` (warning) at the data-model paths with notes unchanged.

- [x] T003 [US1] In `directiveNoEffectDiagnostics` (src/mgl/directives.cpp) warn `mgl.compile.no_effect` for FOLLOW TRACK at `/tracks/i/follow` (FR-001)
- [x] T004 [US1] In src/mgl/directives.cpp warn for FOLLOW HARMONY on a track with ENGINE cells when it names a harmony other than the harmony (default `main`) of a section where the track plays ENGINE material, gives SNAP/TRANSPOSE, or the track also plays THEME cells; no report when realised (FR-001, FR-002)
- [x] T005 [US1] In src/mgl/directives.cpp warn for THEME beside ENGINE on the track (`/tracks/i/theme`) and in each IN block (`/tracks/i/overrides/k/theme`) (FR-001)

## Phase 4: User Story 2 - No-op constructs are warnings (P1)

- [x] T006 [US2] In src/mgl/directives.cpp warn for a PHRASE no track plays at `/phrases/i` (FR-003)
- [x] T007 [P] [US2] Describe `mgl.compile.no_effect` as emitted in src/mgl/diagnostic_registry.cpp and switch the `mgl.compile.unrealized` census plan in src/mgl/diagnostic_census.cpp to a GENRE plan (FR-005)

## Phase 5: Test

- [x] T008 Add tests/core_standalone/no_silent_recorded_only_check.cpp (mg_core_tests command `no_silent_recorded_only_check`) with the planted cases (eight reported, two silent) and note comparisons, and register `mgl.compile.no_silent_recorded_only` in tests/mgl/CMakeLists.txt (FR-008)

## Phase 6: Polish

- [x] T009 [P] Update the FOLLOW/THEME code lists and notes in src/mgl/grammar_export.cpp and src/mgl/coverage.cpp, regenerate docs/mgl/grammar/mgl-1.grammar.json with its writer, and adjust the FOLLOW sentence of docs/mgl/grammar.md (FR-005)
- [x] T010 [P] Add the row to "Recorded behaviour changes" in docs/mgl/grammar/versioning.md with the corpus note "no corpus document changed" (FR-007)
- [x] T011 Update tests that expected `mgl.compile.unrealized` for the moved constructs, then run `^mgl\.`, `core.r6_mgl_version_corpus`, the census and grammar checks (FR-006)

## Dependencies

T002 before T003..T006; T008 after T003..T006; T011 last. T007, T009, T010 in parallel.

## Implementation strategy

US1 is the MVP (the AC's FOLLOW/THEME cases); US2 completes the no-note rule.
