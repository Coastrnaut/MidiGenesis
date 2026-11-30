# Tasks: MG-149 Parser and AST

**Input**: specs/149-mg-149-parser-and-ast/ (plan, spec, research, data-model, contracts/text-grammar.md)
**Tests**: Required (test-first; red phase before src/mgl/parser.cpp exists).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/mgl/parser.h: `ParseLimits` (`lex`, `maxDepth` = 8 nested repeat groups, `maxDiagnostics` = 100), `ParseResult` (document present iff no error diagnostics), `parseText`, `parseAny` (FR-001, FR-009)

## Phase 2: User Story 1 - text roundtrip (P1) MVP

- [X] T002 [P] [US1] Write tests/fixtures/mgl/text/time_and_groups.mgl as the text twin of valid/time_and_groups.json (every statement/item form: PPQ, PICKUP, TEMPO BPM/AT BAR/BEAT, METER AT BAR, KEY with sharp, SECTION blocks, named/unnamed HARMONY with multi-chord bars and nested repeat groups, THEME FROM, MOTIF with R, RHYTHM tuplets/dots, TRACK with ROLE/FOLLOW TRACK/REGISTER/PARAM/SECTIONS/CHANNEL/PROGRAM) (FR-003, SC-001)
- [X] T003 [US1] tests/unit/test_mgl_parser.cpp (out-of-line slots): every text/X.mgl with a valid/X.json twin parses to byte-identical canonical JSON and reloads to the same AST; keyword-as-name (`SECTION THEME`), optional `;`, `BPM`/`BAR` variants, default harmony name, lowercased enums, source locations on statements; parseAny dispatch (FR-002..FR-005, FR-009)

## Phase 3: User Story 2 - recovery and multiple diagnostics (P1)

- [X] T004 [P] [US2] tests/fixtures/mgl/parse/errors.json: input → expected `code@line:col` list: missing header, MGL 2, unknown statement, lowercase keyword (hint), missing number, bad pitch, bad chord, bad duration in RHYTHM, bad beat, METER with dots, PICKUP 1/3, duplicate COMPOSITION, duplicate ENGINE, unclosed block, bad repeat `x0`, bad KEY, unknown development, multi-error (4 statements) (FR-006, FR-008, SC-002)
- [X] T005 [US2] Test slots: manifest iteration; lexer + parser errors combined; no document on any error; hints present (FR-006, FR-008)

## Phase 4: User Story 3 - deep, huge, hostile input (P1)

- [X] T006 [US3] Test slots: nesting 40 → one `mgl.parse.too_deep` and parsing continues; 100000 `{` and 100000 `[` inside HARMONY terminate < 1 s with ≤ 101 diagnostics; > 1 MiB → `mgl.lex.too_large`; 3000 seeded mutations of text fixtures: no crash, document iff no errors (FR-007, SC-003, SC-004)
- [X] T007 Record failing build to .autonomy/evidence/MG-149/red-phase-build.log
- [X] T008 Implement src/mgl/parser.cpp per contracts/text-grammar.md with final schema re-validation (FR-001..FR-010)
- [X] T009 Append parse smoke (reference text parses; equals JSON load) to tests/core_standalone/mgl_check.cpp (FR-010)

## Phase 5: Polish & evidence

- [X] T010 Run Debug/Release/core gates; logs in .autonomy/evidence/MG-149/ (SC-005)
- [X] T011 Commit `feat(mg-149): ...` (no attribution trailers)

## Dependencies

T001 → T002 ∥ T004 → T003, T005, T006 → T007 → T008 → T009 → T010 → T011. MVP: US1.

## Phase 6: Convergence

- [X] T012 Test that text input violating a schema-only rule (300-byte COMPOSITION title) is refused through the final re-validation with `mgl.schema.string_length` located at the statement, in tests/unit/test_mgl_parser.cpp per FR-004 (partial)
- [X] T013 Test duplicate KEY, PICKUP, PPQ and a repeated MGL header report `mgl.parse.duplicate_statement` in tests/unit/test_mgl_parser.cpp per Spec Edge Cases (partial)
