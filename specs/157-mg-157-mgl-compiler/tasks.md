# Tasks: MG-157 MGL compiler

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/compiler.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/fixtures/mgl/compile/ (unit tests are globbed from tests/unit/test_mgl_*.cpp) (FR-012)

## Phase 2: Foundational

- [X] T002 Declare `CompileLimits` (maxNotes 1,000,000), `CompileOptions` (seed default 1, registry, base, limits), `SourceMapEntry`, `SourceMap` (+ `forNote`), `CompileResult`, `compile`, `RequestProjection`, `toComposeRequest` in include/midigenesis/mgl/compiler.h (FR-002, FR-007, FR-009)
- [X] T003 [P] Write hand-computed fixtures: tests/fixtures/mgl/compile/exact.mgl (generator-free: pickup-free 3/4 + 4/4 meters, PPQ 96, harmony, theme track, patch) with oracle tests/fixtures/mgl/compile/oracle.json (exact notes, chords, sections, tracks computed by hand); reference plan tests/fixtures/mgl/compile/reference.mgl (its JSON form is produced in-test with dumpCanonical/loadJson); negative manifest tests/fixtures/mgl/compile/cases.json (SC-001, SC-004)
- [X] T004 Write failing tests/unit/test_mgl_compiler.cpp (exact oracle, determinism and MIDI digest, text vs JSON, source-map coverage, unrealized notes, negatives, locks, request projection, seeded property test) and the MG-157 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-157/red-phase-build.log

## Phase 3: User Story 1 - plan to score (P1)

- [X] T005 [US1] Implement the stage pipeline, per-cell generation with `GeneratorRegistry::run`, theme tiling, clipping, id allocation, patches, `validateComposition` and metadata in src/mgl/compiler.cpp (FR-001, FR-003, FR-004, FR-006, FR-011, FR-013)

## Phase 4: User Story 2 - stable MIDI (P1)

- [X] T006 [US2] Ensure deterministic substreams and id order; record the reference MIDI SHA-256 in tests/fixtures/mgl/compile/oracle.json from the first green run and assert it in tests/unit/test_mgl_compiler.cpp (FR-005, SC-002)

## Phase 5: User Story 3 - source map and diagnostics (P2)

- [X] T007 [US3] Build source-map entries for tracks, sections, chords, generated/theme/patch/base notes and emit `mgl.compile.unrealized`, `empty_track`, `clipped`, `no_sections` notes in src/mgl/compiler.cpp (FR-007, FR-008)

## Phase 6: User Story 4 - request projection (P2)

- [X] T008 [US4] Implement `toComposeRequest` with `mgl.compile.request_lossy` notes in src/mgl/compiler.cpp (FR-009)

## Phase 7: User Story 5 - locks on recompile (P2)

- [X] T009 [US5] Implement base merge: timeline check, locked sections/chords/tracks/notes with typed refusals in src/mgl/compiler.cpp (FR-010)

## Phase 8: Polish

- [X] T010 [P] Append §9.6 (compiler) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-012)
- [X] T011 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-157/ (SC-006)

## Dependencies

T002-T003 → T004 (red) → US1 → US2 → US3 → US4 → US5 → Polish (src/mgl/compiler.cpp shared, so stories are sequential). T003 and T010 are parallel.

## Implementation Strategy

MVP = US1 + US2 (the acceptance criterion); US3..US5 complete scope.

## Phase 9: Convergence

- [X] T012 Report harmony `voicing` (voiced pitches are not stored in the score) and `modulations` (no score key changes are written; chords are resolved in the modulated key) as `mgl.compile.unrealized` notes in src/mgl/compiler.cpp with a test in tests/unit/test_mgl_compiler.cpp per FR-008 (partial)
