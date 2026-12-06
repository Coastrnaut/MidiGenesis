# Tasks: Critique statement splitter (MG-723)

**Input**: specs/723-mg-723-critique-statement-splitter-with-a-recall-test-o/ (spec, plan, data-model, contracts/splitter-api.md)
**Tests**: required, test-first: core.r6_critique_splitter, core.r6_critique_splitter_real_recall.
**Gate**: implement starts only after MG-701 (tests/r6/critique/validation_set/) is on main (`git merge main`).

## Phase 1: Setup

- [x] T001 Merge main once MG-701 has landed and confirm tests/r6/critique/validation_set/manifest.json and scripts/experiments/critique_templates.json exist in the slot
- [x] T002 Add the header include/midigenesis/orchestration/critique_check.h (CritiqueStatement per data-model.md: direction "above | below | rises | falls | null", reason "taste | advice | listening | language | no_claim | null"; splitCritique, critiqueStatementsJson, critiqueMetricAliases) and an empty src/orchestration/critique_check.cpp registered in the mg_core sources (src/CMakeLists.txt or the orchestration source list)

## Phase 2: Foundational

- [x] T003 Register core.r6_critique_splitter and core.r6_critique_splitter_real_recall in tests/core/CMakeLists.txt (mg_test_program, PASS_REGULAR_EXPRESSION on the OK lines) and re-run `cmake --preset windows-msvc-ninja`

## Phase 3: User Story 1 - atomic statements on the frozen set (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^core\.r6_critique_splitter$"`

- [x] T004 [US1] Write tests/r6/critique/splitter/splitter_check.cpp first: load the set through manifest.json (sha256Hex of every listed file, refusal names the file), compare each statement's split parts with the recorded stated parts (number and precision, registry metric or none for invented names, section via facts.json spans and ordinals, direction, not-checkable for taste_advice), per-song joined paragraphs keep the count and order, two runs byte-identical, the embedded alias table equals critique_templates.json aliases, a planted manifest mismatch is refused
- [x] T005 [US1] Implement sentence and clause cutting (plan D1, D7) in src/orchestration/critique_check.cpp
- [x] T006 [US1] Implement numbers and precision (plan D2: percent -> fraction, precision 0.5 x 10^-decimals, /100 for percents), metric recognition (plan D3: registry ids, frozen aliases, unrecognised phrase), locators (D4), directions (D5), hedges, not-checkable rules (D6, language > 30% non-ASCII letters) in src/orchestration/critique_check.cpp
- [x] T007 [US1] Implement critiqueStatementsJson canonical output (sorted keys, fixed number text) in src/orchestration/critique_check.cpp

## Phase 4: User Story 2 - real-text recall (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^core\.r6_critique_splitter_real_recall$"`

- [x] T008 [US2] Write tests/r6/critique/splitter/real_recall_check.cpp: read tests/r6/critique/stored/manifest.json, verify source and item hashes (failure names the item), split the pointed finding text, derive references from cited fact ids (fact text metric and value), count matched (metric id or alias, or value within its written precision), `no reference` statements, write the report to the output path given by ctest (build tree) and, only with `--write`, to tests/r6/critique/splitter/real-text-recall.json (no reply text, FR-010); with sources absent print `skip: recorded critique sources not available (...)` naming them and the OK line, writing nothing
- [x] T009 [US2] Add tests/r6/critique/splitter/README.md (what is measured, small n, skip rule, privacy)

## Phase 5: Polish

- [x] T010 Pins-manifest class for the new fixtures/outputs (`cmake -DCLASS=pins -P cmake/goldens_update.cmake`) and honesty reasons if a test program needs one
- [x] T011 Build agent-ninja-release through the build token; run both named tests and `^(governance|docs)\.`

## Dependencies

T001 gates everything (MG-701 on main). T002-T003 before US1; US1 (splitter) before US2 (uses the splitter).

## Implementation strategy

MVP is US1 on the frozen set; US2 adds the real-text recall.

## Implementation notes

- T001: MG-701 landed on main in 8a3cbd442; merged into this branch (e73b305da).
- T002: no source-list edit was needed: src/CMakeLists.txt globs src/orchestration/*.cpp into mg_core.
- T004: the per-statement section is compared only when the record carries the `locator` form tag; 30 invented-metric
  records name their source section although their text states no locator. The manifest loader
  (tests/r6/critique/splitter/critique_set.h) is shared with the MG-741 matcher check.
- T005 (D1): the "lower-case continuation" exception was dropped: statements such as "main-05 reaches ..." start in
  lower case, so a sentence ends at . ! ? followed by white space unless the period closes a known abbreviation.
- T005 (D5): "falls/drops in <locator>" is a location, not a direction (as the MG-701 records state it); "the median is
  above <song>" inverts to below.
- T008: the item hash uses mg::Json canonical dump; it is unverified against Python's canonical form because the
  recorded sources are absent on this machine (the check skips).
- Result: 600/600 statements with the recorded parts; real-text recall skipped (sources absent).
- T010: CHECK_PINS reports OK; the splitter adds no committed output with hashes (the real-recall report stays in the
  build tree while the sources are absent); mg_core_tests.exe is already in the honesty reasons (test-runners).
- T011: full Release ctest on the merged branch: 1562/1562 passed (named tests and governance/docs included).

## Phase 6: Convergence

- [ ] T012 Cut a clause at ", " in src/orchestration/critique_check.cpp when each side carries a metric and its own number, direction or locator (the first such comma), with a planted case in tests/r6/critique/splitter/splitter_check.cpp and the 600 frozen statements still one statement each per FR-002 (partial)
- [ ] T013 Hash the pointed item with a Python-compatible canonical writer (sorted keys, "," and ":" separators, non-ASCII kept, Python float repr) in tests/r6/critique/splitter/real_recall_check.cpp, with known-answer checks that run even when the sources are absent, per FR-008 (partial)
- [ ] T014 Record the plan D1 (no lower-case continuation exception) and D5 ("falls/drops in <locator>" is a location; "the median is above <song>" inverts) deviations under Known issues in specs/723-mg-723-critique-statement-splitter-with-a-recall-test-o/plan.md per plan D1/D5 (contradicts)
