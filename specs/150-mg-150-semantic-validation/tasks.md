# Tasks: MG-150 Semantic validation

**Input**: specs/150-mg-150-semantic-validation/ (plan, spec, research, data-model, contracts/semantic-rules.md)
**Tests**: Required (test-first; red phase before src/mgl/semantic.cpp exists).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/mgl/semantic.h: `SemanticOptions` (registry pointer, null = built-in), `SymbolTable` (name → index per kind; `trackOrder`, `themeOrder` with dependencies first, cycle members omitted), `SemanticResult` (`ok()` = no error diagnostics), `validateSemantics`, `pitchToMidi` (C4 = 60), `nearestName` (FR-001, FR-009)

## Phase 2: User Story 1 - references and engines (P1) MVP

- [X] T002 [P] [US1] tests/fixtures/mgl/semantic/cases.json: text plan → expected list of `code@path`, covering every code in contracts/semantic-rules.md (unknown references of each kind with hints, unknown/disabled engine, unknown/out-of-range params, params without engine, unknown role, role mismatch warning, unknown scale/pitch class/chord, every range rule, every contradiction, cycles, duplicates) (FR-002..FR-008, SC-002)
- [X] T003 [US1] tests/unit/test_mgl_semantic.cpp (out-of-line slots): valid fixtures (JSON + text) have zero errors against the built-in registry and `bass_octave`/`contour_arch` resolve; manifest iteration; suggestion hints ("did you mean MAIN?", `bass_octave`); injected registry with a disabled engine; JSON-origin documents report paths without locations, text-origin with locations (FR-001..FR-005, FR-009, SC-001)

## Phase 3: User Story 2 - contradictions and ranges (P1)

- [X] T004 [US2] Test slots: register low > high, motif/rhythm length mismatch, two unpositioned tempos, two meters at bar 1, params at registered min/max accepted and just outside refused (values read from the registry's ParamSpec), pitchToMidi table (C4=60, A4=69, B#3=60, Cb4=59, G9=127, C-1=0) (FR-006, FR-007)

## Phase 4: User Story 3 - cycles and ordering (P1)

- [X] T005 [US3] Test slots: track self-follow, 2- and 3-cycles, theme FROM cycles each reported once with `A -> B -> C -> A` style path; acyclic order puts dependencies first; 1000-node chain < 1 s and 1000-node cycle reported once (FR-008, SC-003)
- [X] T006 Record failing build to .autonomy/evidence/MG-150/red-phase-build.log
- [X] T007 Implement src/mgl/semantic.cpp per contracts/semantic-rules.md (FR-001..FR-010)
- [X] T008 Append semantic smoke (reference plan valid; unknown engine refused) to tests/core_standalone/mgl_check.cpp (FR-010)

## Phase 5: Polish & evidence

- [X] T009 Run Debug/Release/core gates; logs in .autonomy/evidence/MG-150/ (SC-004)
- [X] T010 Commit `feat(mg-150): ...` (no attribution trailers)

## Dependencies

T001 → T002 → T003, T004, T005 → T006 → T007 → T008 → T009 → T010. MVP: US1.

## Phase 6: Convergence

- [X] T011 Add a section TENSION out-of-range case to tests/fixtures/mgl/semantic/cases.json per FR-006 (partial)
