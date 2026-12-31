# Implementation Plan: Model reference completeness against the MGL grammar (MG-2689)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add one Qt-free test, `mgl.model_reference_statements`, that takes every statement of the built-in grammar table, looks
for it in the lint-clean model reference (example lines and rule lines), and otherwise requires it in one recorded
grammar-page-only list whose entries docs/mgl/grammar.md describes. Three planted modes prove it rejects a missing
statement, a list entry absent from the page and a stale list entry. The reference text, its hashes and the plan
prompts do not change.

## Technical Context

- Language: C++20, mg_core only (no Qt, no mg_mcp). CMake test registration in tests/mgl/CMakeLists.txt.
- Inputs: `grammarProductions()` and `grammarRhsTerms()` (include/midigenesis/mgl/grammar_export.h:45, :54),
  `modelReferenceLintClean()` (include/midigenesis/mgl/examples.h), docs/mgl/grammar.md read from
  `${PROJECT_SOURCE_DIR}`.
- Output: one line per statement and `mgl_model_reference_statements: OK`; non-zero exit on any failure.
- No provider, no network, no file writes. Runtime well under 1 s.

## Real code read

- include/midigenesis/mgl/grammar_export.h:24-35 `GrammarProduction` (name, kind, rhs, ...); :45 `grammarProductions()`;
  :50-54 `GrammarTerm {quote, text}` and `grammarRhsTerms(rhs)` (quote `"` keyword, `'` contextual word, 0 a production
  name). The `statement` production's rhs is 19 production names separated by `|` (18 when this was planned; CUE came with grammar revision 9, MG-2339)
  (docs/mgl/grammar/mgl-1.grammar.json): composition, genre, style, channels, arrange, ppq, pickup, tempo, key, scale,
  tuning, meter, section, harmony, theme, phrase, track, patch. Each of those starts with one quoted keyword
  (`"COMPOSITION"`, `'GENRE'`, `'STYLE'`, `'CHANNELS'`, `'ARRANGE'`, `"PPQ"`, `"PICKUP"`, `"TEMPO"`, `"KEY"`,
  `'SCALE'`, `'TUNING'`, `"METER"`, `"SECTION"`, `"HARMONY"`, `"THEME"`, `"PHRASE"`, `"TRACK"`, `"PATCH"`).
- include/midigenesis/mgl/examples.h:10-14 `ModelExample`; :44-46 `modelExamples()`/`modelReference()` (older, frozen
  for prompt versions 1-3, 5, 6); :54-56 `kModelReferenceLintCleanSha256`, `modelExamplesLintClean()`,
  `modelReferenceLintClean()`; the comments at :35 and :38 already say TUNING and ANCHOR are "in the full grammar
  page, not in the prompt text".
- src/mgl/examples.cpp:206-215 lint-clean examples = older ones with `lintCleanReplacements()` (:113); :219-268
  `referenceText`: rule lines start `- ` (:225-262), examples are written in ```` ```mgl ```` fences (:265). Rule lines
  that show statements: `- KEY is`, `` - `TEMPO 96` ``, `` - `SECTION name ...` ``, `- TRACK uses`, `` - `GENRE POP` ``,
  `` - `STYLE LOFI` ``, `- PATCH TRACK`, `- PICKUP adds`. Example lines show COMPOSITION, PPQ (:175), PICKUP (:190),
  TEMPO, KEY, METER, SECTION, HARMONY, THEME, PHRASE (:156), TRACK, PATCH. CHANNELS, ARRANGE, SCALE and TUNING appear
  in neither.
- docs/mgl/grammar.md:59, :60, :65, :66 hold the grammar lines `channels    = "CHANNELS" "REPEAT" ;`,
  `arrange     = "ARRANGE" "ENERGY" ;`, `scale       = "SCALE" word ;`, `tuning      = "TUNING" word number { number } ;`
  (the page writes contextual words in double quotes too).
- tests/mgl/CMakeLists.txt:232-244 (MG-831) and :249-262 (MG-724) show the pattern: `mg_test_program(mg_core_tests
  <prog> <src>)`, `target_link_libraries(<prog> PRIVATE mg_core)`, `mg_apply_flags`, `add_test(... COMMAND
  mg_core_tests <prog> "${PROJECT_SOURCE_DIR}")` and `PASS_REGULAR_EXPRESSION "<prog>: OK"`.
- Unchanged-bytes guards already on main: `test_mgl_schema` (tests/unit/test_mgl_schema.cpp:318-323 compares the
  reference SHA-256), `core.plan_prompt_version_pinned` (tests/prompt_kit.cmake:43), `mgl.served_guide_examples_lint_clean`
  (tests/mgl/CMakeLists.txt:281).

## Design

1. **Recorded list** (FR-003): in include/midigenesis/mgl/reference_coverage.h (a header of its own) add
   `struct GrammarPageOnlyStatement { std::string keyword; std::string reason; };` and
   `const std::vector<GrammarPageOnlyStatement>& referenceGrammarPageOnly();`; define it in src/mgl/examples.cpp with the
   five entries, CHANNELS, ARRANGE, SCALE, TUNING and CUE (reason: the plan prompt byte budget; the statement is in docs/mgl/grammar.md). It is not used by
   `referenceText`, so the reference bytes stay the same (FR-006).
2. **Check** (FR-001..005), all in the new test file tests/mgl/model_reference_statements_check.cpp:
   - `statementKeywords(productions)`: terms of the `statement` rhs with quote 0 (production names), each mapped to the
     text of the first quoted term of that production.
   - `shownInReference(text, keyword)`: walk lines; inside an ```` ```mgl ```` fence a line whose first word (after
     leading spaces) is the keyword; outside, a line starting `- ` whose first word after removing backticks is the
     keyword.
   - `describedOnPage(page, production, keyword)`: a line that, after leading spaces, starts with the production name,
     then spaces, `=`, spaces, then the keyword in double or single quotes.
   - `verdicts(...)` returns per statement `reference`, `grammar_page` or a failure text; list entries that are shown in
     the reference fail as `stale`, list entries not described fail as `not_on_page`, statements in neither fail as
     `missing` (naming "model reference" and "docs/mgl/grammar.md").
3. **Planted modes** (FR-007), argument 2: `extra_statement` (adds a production `foo = "FOO" ;` to the statement list),
   `not_on_page` (removes the `scale` grammar line from the page text), `stale_entry` (adds `TEMPO` to the list). Each
   must fail with the planted keyword in the output; the test passes when the check passes on main and every planted
   mode is rejected.

## Tests

- New: `mgl.model_reference_statements` (tests/mgl/CMakeLists.txt, next to the MG-724 block), mg_core only, argument
  `${PROJECT_SOURCE_DIR}`; PASS_REGULAR_EXPRESSION `mgl_model_reference_statements: OK`.
- Unchanged and rerun: `test_mgl_schema`, `core.plan_prompt_version_pinned`, `mgl.served_guide_examples_lint_clean`,
  `core.r6_mgl_grammar_conformance`, `governance.r6_mgl_grammar_fresh`.

## Constitution Check

- I Native toolchains: C++/CMake only, Windows of record. Pass.
- II Offline, deterministic core: mg_core only, no Qt, no network. Pass.
- III Modular engines: no engine change. Pass.
- IV MIDI correctness: no MIDI output change; reference and prompt bytes pinned. Pass.
- V Proportionate verification: one test with three planted faults. Pass.
- VI No unsupported claims: no metric row, no CHART change, no quality claim. Pass.
- VII Provenance and licence: no music copied. Pass.
- MGL: no grammar change, no grammar revision; prompt versions unchanged, so no research ruling is needed.

## Project Structure

```text
include/midigenesis/mgl/reference_coverage.h  # GrammarPageOnlyStatement, referenceGrammarPageOnly()
src/mgl/examples.cpp                      # + the five-entry list
tests/mgl/model_reference_statements_check.cpp   # new
tests/mgl/CMakeLists.txt                  # + registration
```

## Complexity Tracking

None. Estimate about 1.5 h; no split.
