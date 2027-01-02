# Tasks: Model reference completeness against the MGL grammar (MG-2689)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/check-output.md, quickstart.md

**Feature CTest regex**:
`^(mgl\.model_reference_statements|test_mgl_schema|core\.plan_prompt_version_pinned|mgl\.served_guide_examples_lint_clean|core\.r6_mgl_grammar_conformance|governance\.r6_mgl_grammar_fresh)$`

**Touched areas (cycle-time rule 2b)**: `mgl\..*` (tests/mgl), plus `ctest --preset agent-ninja-product` because
tests/mgl/CMakeLists.txt changes.

**Planted faults** (each must make `mgl.model_reference_statements` fail; reverted before commit, except F1-F3, which
are the test's own built-in modes):

- F1 `extra_statement`: a statement production `foo = "FOO" ;` added to the statement list → `FAIL missing FOO`.
- F2 `not_on_page`: the `scale = "SCALE" word ;` line removed from the page text → `FAIL not_on_page SCALE`.
- F3 `stale_entry`: `TEMPO` added to the grammar-page-only list → `FAIL stale TEMPO`.
- F4 (manual, reverted): delete `TUNING` from `referenceGrammarPageOnly()` in src/mgl/examples.cpp → the main run fails
  with `FAIL missing TUNING`.
- F5 (manual, reverted): change `shownInReference` to accept the keyword anywhere on a line → the T004 case "a
  reference holding only the order line shows no statement" must fail.

## Phase 1: Setup

- [x] T001 Read include/midigenesis/mgl/grammar_export.h:24-58 and src/mgl/examples.cpp:206-273 again on the merged
  branch; stop and re-plan if the `statement` production or `referenceText` layout changed.

## Phase 2: Foundational

- [x] T002 Add `struct GrammarPageOnlyStatement { std::string keyword; std::string reason; };` and
  `const std::vector<GrammarPageOnlyStatement>& referenceGrammarPageOnly();` to include/midigenesis/mgl/reference_coverage.h
  (a header of its own), with a comment: data for the completeness check only, never part of the reference
  text (FR-003, FR-006).
- [x] T003 Define `referenceGrammarPageOnly()` in src/mgl/examples.cpp with CHANNELS, ARRANGE, SCALE, TUNING and CUE, each
  reason "kept out of the plan prompt for its byte budget; described in docs/mgl/grammar.md"; keywords unique
  (data-model: "keywords unique"). Do not touch `referenceText` or any example.

## Phase 3: User Story 1 - A grammar statement cannot go missing (P1)

**Independent test**: `mgl.model_reference_statements` passes on main with 19 statements, 14 `reference` and 5 `grammar_page` lines
and rejects F1-F3.

- [x] T004 [US1] Write tests/mgl/model_reference_statements_check.cpp (mg_core only; `mg_test_main.h`): functions
  `statementKeywords`, `shownInReference`, `describedOnPage`, `verdicts` as plan.md Design 2; output exactly as
  contracts/check-output.md. Include an inline case: a reference text holding only the order line
  ("- One statement per line, in this order: TEMPO, ...") shows no statement.
- [x] T005 [US1] In the same file run main first (fail on any FAIL line), then F1, F2, F3 on copies of the inputs; each
  must fail with its keyword; print `mgl_model_reference_statements: OK` only when all hold (FR-007, SC-002).
- [x] T006 [US1] Register in tests/mgl/CMakeLists.txt after the MG-724 block (:249-262): `mg_test_program(mg_core_tests
  model_reference_statements_check "${CMAKE_CURRENT_SOURCE_DIR}/mgl/model_reference_statements_check.cpp")`,
  `target_link_libraries(... PRIVATE mg_core)`, `mg_apply_flags`, `add_test(NAME mgl.model_reference_statements COMMAND
  mg_core_tests model_reference_statements_check "${PROJECT_SOURCE_DIR}")`, PASS_REGULAR_EXPRESSION
  `mgl_model_reference_statements: OK`, TIMEOUT 300. Re-run `cmake --preset windows-msvc-ninja` after the edit.
- [x] T007 [US1] Apply F4 and F5 by hand, confirm each fails, revert both. (Decision 494, 2026-12-31: not a risk area, so
  the two hand runs were not made; the ordinary test `mgl.model_reference_statements` with F1 to F3 is enough.)

## Phase 4: User Story 2 - The reference and the prompts stay byte-identical (P2)

**Independent test**: `test_mgl_schema`, `core.plan_prompt_version_pinned` and `mgl.served_guide_examples_lint_clean`
pass with no edit to their expected values.

- [x] T008 [US2] Run the feature regex; confirm `git diff` shows no change to `kModelReferenceSha256`,
  `kModelReferenceLintCleanSha256`, any example text or docs/mgl/ (FR-006, SC-003).

## Phase 5: Polish

- [x] T009 Run the touched-area tests `mgl\..*` and `ctest --preset agent-ninja-product` through the test token;
  record the counts in the report.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009. US2 needs US1's build only; no [P] tasks (one test file
and one registration).

## Implementation strategy

MVP is US1 (T001-T007); US2 is a check of bytes that this feature must leave alone.
