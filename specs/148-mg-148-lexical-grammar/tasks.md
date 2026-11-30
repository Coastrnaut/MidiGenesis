# Tasks: MG-148 Lexical grammar

**Input**: specs/148-mg-148-lexical-grammar/ (plan, spec, research, data-model, contracts/lexical-grammar.md)
**Tests**: Required (test-first; red phase recorded before src/mgl/lexer.cpp exists).

## Phase 1: Setup

- [X] T001 Declare the lexer API in include/midigenesis/mgl/lexer.h per data-model.md: `TokenKind` (17 kinds), `Token`, `LexLimits` (maxBytes 1 MiB, maxTokens 200000, maxStringBytes 4096, maxWordLength 64, maxDiagnostics 100), `LexResult`, `lex`, `tokenKindName`, `isKeyword`, `keywords`, `dumpTokens` (FR-001..FR-004, FR-012)

## Phase 2: User Story 1 - exact tokenization (P1) MVP

- [X] T002 [P] [US1] Golden inputs + expected dumps in tests/fixtures/mgl/lex/: reference_plan (copy of text/reference_plan.mgl), numbers_fractions, strings_escapes, symbols_chords, comments_lines (CRLF/CR/LF, BOM, block comments), punctuation_ranges (SC-001)
- [X] T003 [US1] tests/unit/test_mgl_lexer.cpp (slots declared in class, defined out of class): golden comparison for every lex/*.mgl; determinism; keyword case sensitivity; value fields (intValue, number, decoded strings); column counting with non-ASCII inside strings (FR-001..FR-008, FR-012)

## Phase 3: User Story 2 - located diagnostics (P1)

- [X] T004 [P] [US2] tests/fixtures/mgl/lex/errors.json: input → expected `code@line:col` list for unterminated string, invalid escape, control char, unterminated comment, malformed number (12abc, 1/4x, -1/4), number_too_long, unexpected char ($, `, \, #, lone /), non-ASCII outside strings, multi-error input (≥4) (FR-009, FR-011, SC-002)
- [X] T005 [US2] Test slot iterating errors.json; checks recovery: tokens after an error keep exact locations (FR-009)

## Phase 4: User Story 3 - caps and hostile input (P1)

- [X] T006 [US3] Test slots: too_large (1 MiB + 1), too_many_tokens (custom small limit and default), word_too_long, string_too_long, invalid_utf8 (overlong, surrogate, truncated, stray continuation) at exact columns, diagnostic cap 100 + `mgl.too_many_diagnostics`; 1 MiB valid input < 1 s; 5000 seeded random/mutated inputs terminate with EndOfInput and ≤ 101 diagnostics (FR-010, SC-003, SC-004)
- [X] T007 Record failing build to .autonomy/evidence/MG-148/red-phase-build.log
- [X] T008 Implement src/mgl/lexer.cpp per contracts/lexical-grammar.md (FR-001..FR-013)
- [X] T009 Append lexer smoke (reference plan lexes with zero diagnostics; `$` refused) to tests/core_standalone/mgl_check.cpp (FR-013)

## Phase 5: Polish & evidence

- [X] T010 Run Debug/Release/core gates; logs in .autonomy/evidence/MG-148/ (SC-005)
- [X] T011 Commit `feat(mg-148): ...` (no attribution trailers)

## Dependencies

T001 → T002..T006 (parallel fixtures) → T007 → T008 → T009 → T010 → T011.

## Phase 6: Convergence

- [X] T012 Time the too_large and default too_many_tokens refusals (< 1 s each) in tests/unit/test_mgl_lexer.cpp per SC-003 (partial)
- [X] T013 Document that CRLF/lone-CR/BOM cases live in the lineEndingsBomAndColumns slot (git autocrlf would normalise fixture line endings) per T002 (partial)
