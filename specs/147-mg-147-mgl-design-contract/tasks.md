# Tasks: MG-147 MGL design contract

**Input**: Design documents from `specs/147-mg-147-mgl-design-contract/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/mgl-ast-v1.md

**Tests**: Required (constitution V, test-first). Tests are written and the failing build recorded before implementation.

## Phase 1: Setup

- [X] T001 Add `mgl` to `MG_CORE_MODULES` in src/CMakeLists.txt so `src/mgl/*.cpp` builds into `mg_core` (FR-012)
- [X] T002 Register Qt-free executable `mgl_core_check` (tests/core_standalone/mgl_check.cpp) as CTest `core.mgl_standalone` in tests/CMakeLists.txt, outside the Qt guard (FR-012)

## Phase 2: Foundational

- [X] T003 Declare `Severity`, `SourceLocation`, `Diagnostic`, `DiagnosticSink` (cap 100, then one `mgl.too_many_diagnostics`), `formatDiagnostic`, `hasErrors` in include/midigenesis/mgl/diagnostic.h (FR-005, FR-006)
- [X] T004 Declare AST in include/midigenesis/mgl/ast.h per data-model.md: `kMglVersion = 1`, `Duration` (num/den reduced, dots 0..2, tuplet), `BeatPosition` (bar 1-based, beat `mg::Rational`), `KeySpec`, `TempoStmt`, `MeterStmt`, `SectionStmt`, `HarmonyBar` (recursive group+repeat), `HarmonyStmt`, `ThemeStmt`, `FollowSpec`, `TrackStmt`, `Document`, `LoadLimits` (1 MiB, depth 32, 100000 elements, 100 diagnostics), `LoadResult`, `loadJson`, `fromJson`, `toJson`, `dumpCanonical`, notation helpers `isIdentifier` ("[A-Za-z_][A-Za-z0-9_]*, 1..64"), `isPitch`, `isChordSymbol`, `Duration::parse/toString`, `parseBeat/beatToString` (FR-001, FR-007, FR-008, FR-009, FR-010)

## Phase 3: User Story 1 - versioned JSON exchange (P1) MVP

**Independent test**: valid fixtures load and re-dump byte-identically; invalid fixtures refused with expected code/path.

- [X] T005 [P] [US1] Write valid canonical fixtures tests/fixtures/mgl/valid/{minimal.json,reference_plan.json,time_and_groups.json} (reference_plan mirrors the autocreator.md example) (SC-001)
- [X] T006 [P] [US1] Write invalid fixtures tests/fixtures/mgl/invalid/*.json and manifest invalid/expected.json mapping file → {code, path} covering: not_object, missing_version, unsupported_version, version string, unknown_field (root and nested), missing_field, null_value, type, empty array, identifier, enum, pitch, chord, duration, beat, json_parse (duplicate key) (SC-002)
- [X] T007 [US1] Write tests/unit/test_mgl_ast.cpp: valid fixtures load+redump identical; invalid manifest codes/paths; ≥5 independent errors → ≥5 diagnostics in deterministic order; notation round trips (durations incl. dots/tuplets/shorthand normalisation, beats); programmatic Document → toJson → fromJson equality (FR-002..FR-006, FR-010, SC-003)
- [X] T008 [US1] Record failing build to .autonomy/evidence/MG-147/red-phase-build.log (constitution V)
- [X] T009 [US1] Implement diagnostics in src/mgl/diagnostic.cpp (FR-005, FR-006)
- [X] T010 [US1] Implement notations in src/mgl/notation.cpp (FR-008, FR-010)
- [X] T011 [US1] Implement strict loader and canonical serializer in src/mgl/ast_json.cpp (FR-002, FR-003, FR-004, FR-014)

## Phase 4: User Story 2 - single canonical score (P1)

- [X] T012 [US2] Add `static_assert`s (beat is `mg::Rational`, `Duration::value()` returns `mg::Rational`) in src/mgl/ast_json.cpp and a conformance test in tests/unit/test_mgl_ast.cpp asserting the full-feature document's JSON contains no `notes`/`controls`/`events` keys at any depth (FR-007, SC-005)

## Phase 5: User Story 3 - text syntax mapping (P2)

- [X] T013 [US3] Check in tests/fixtures/mgl/text/reference_plan.mgl (text form of reference_plan.json per contract §3) for MG-149's text→AST equality test; contract table already maps every node (FR-013)

## Phase 6: User Story 4 - safety and resources (P2)

- [X] T014 [US4] Add tests in tests/unit/test_mgl_ast.cpp: identifiers `../x`, `C:\\x`, `http://x`, `$(cmd)` refused (`mgl.schema.identifier`); 1 MiB + 1 document → `mgl.schema.too_large`; depth 40 → `mgl.schema.too_deep`; 100001 elements → `mgl.schema.too_many_elements`; 150 errors → 100 + `mgl.too_many_diagnostics`; each under 1 s (FR-008, FR-011, SC-004)

## Phase 7: Polish & evidence

- [X] T015 Write tests/core_standalone/mgl_check.cpp (load reference document from an embedded string, re-dump, refuse an invalid one; prints `mgl_check: OK`) (FR-012)
- [X] T016 Run Debug, Release and core preset build+CTest; save logs under .autonomy/evidence/MG-147/ (SC-006)
- [X] T017 Commit `feat(mg-147): ...` with spec artifacts, code, tests, fixtures and evidence (no attribution trailers)

## Dependencies

T001-T004 → US1 (T005-T011) → US2 (T012), US4 (T014) → T015-T017. US3 (T013) independent after T005.
Parallel: T005 ∥ T006 ∥ T013.

## Implementation Strategy

MVP = US1 (loader + fixtures). US2/US4 add conformance and resource tests on the same module.

## Phase 8: Convergence

- [X] T018 Add tests in tests/unit/test_mgl_ast.cpp for a UTF-8 title (accepted, re-dumped) and an invalid-UTF-8 title (`mgl.schema.encoding`) per Spec Edge Cases (partial)
- [X] T019 Time each resource refusal individually (< 1 s each) in tests/unit/test_mgl_ast.cpp per SC-004 (partial)
- [X] T020 Add a programmatic `fromJson` test with harmony groups nested deeper than `LoadLimits::maxDepth` expecting `mgl.schema.too_deep` per FR-011 (partial)