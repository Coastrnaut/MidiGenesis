# Tasks: MG-156 Canonical formatter

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/formatter.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/fixtures/mgl/format/ (unit tests are globbed from tests/unit/test_mgl_*.cpp) (FR-009)

## Phase 2: Foundational

- [X] T002 Declare `OutputForm`, `FormatResult`, `formatText`, `formatSource`, `MigrationStep` (from, to = from + 1, name, transform), `MigrationRegistry` (+ `builtin()`), `MigrationResult`, `detectVersion`, `migrateJson` in include/midigenesis/mgl/format.h; add `comments` to `LexResult` in include/midigenesis/mgl/lexer.h (FR-001..FR-007)
- [X] T003 [P] Write hand-written fixtures: tests/fixtures/mgl/format/reference_plan.loose.mgl and golden tests/fixtures/mgl/format/reference_plan.canonical.mgl, legacy round-1 plans tests/fixtures/mgl/format/legacy_*.json with hand-written tests/fixtures/mgl/format/legacy_*.expected.json, refusal manifest tests/fixtures/mgl/format/migrate_cases.json (SC-002, SC-004)
- [X] T004 Write failing tests/unit/test_mgl_format.cpp (fixture round-trips over all MGL fixture folders, golden text, 1,000 generated plans, idempotence, text↔JSON stability, refusals, comments, migrations, injected registry) and the MG-156 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-156/red-phase-build.log

## Phase 3: User Story 1 - canonical text (P1)

- [X] T005 [US1] Implement `formatText` for every construct with `mgl.fmt.unrepresentable` refusals in src/mgl/format.cpp; accept a keyword-named harmony in src/mgl/parser.cpp (FR-001..FR-003)

## Phase 4: User Story 2 - deterministic JSON (P1)

- [X] T006 [US2] Normalize `clear` without `target` to `all` on load in src/mgl/ast_json.cpp; implement `formatSource(..., OutputForm::Json)` in src/mgl/format.cpp (FR-004)

## Phase 5: User Story 3 - migrations (P1)

- [X] T007 [US3] Implement `detectVersion`, `migrateJson` (refusals `mgl.migrate.bad_version`, `unsupported_version`, `newer_version`, `unknown_format`, `no_path`) and the built-in step `round1_song_plan_to_mgl1` (`mgl.migrate.dropped_field` notes, `mgl.migrate.invalid_legacy`) in src/mgl/format.cpp (FR-005, FR-006)

## Phase 6: User Story 4 - comments policy (P2)

- [X] T008 [US4] Count comments in src/mgl/lexer.cpp and report `mgl.fmt.comments_dropped` from `formatSource` in src/mgl/format.cpp (FR-007)

## Phase 7: Polish

- [X] T009 [P] Append §9.5 (formatter and versioning) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md and update its §7 Versioning wording (FR-008)
- [X] T010 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-156/ (SC-005)

## Dependencies

T002-T003 → T004 (red) → US1 → US2 → US3 → US4 → Polish (src/mgl/format.cpp shared). T003 and T009 are parallel.

## Implementation Strategy

MVP = US1 (the parse-format-parse identity); US2 and US3 complete the acceptance criterion; US4 completes scope.
