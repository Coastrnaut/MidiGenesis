# Tasks: Convert the paper claims, drift, lineage and tables harnesses to C++/CTest (MG-973)

**Input**: Design documents from `specs/973-mg-973-convert-paper-claims-lineage/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/converted-tests.md, quickstart.md; MG-970
Phase 2 (tests/r6/hb) and MG-971's tests/r6/hb/pyrandom.h on the branch

**Tests**: the converted programs and verdict drivers are the tests; proof tasks follow FR-004..FR-011.

**Ordering rule (FR-007, FR-011)**: program, map and mutation log land in the commit that deletes the old file.

**Gating**: claims and tables need MG-911; lineage needs MG-910; the re-pointed verdict tests need MG-912 (results,
cards check); the group's recording also waits on MG-955.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Run `git merge main`, commit it, and confirm MG-966, tests/r6/hb (hb_evidence) and tests/r6/hb/pyrandom.h are present
- [x] T002 Record sha256 "before" of every fixture under tests/r6/paper except citations (golden-lineage.json, fixtures/, report-golden.json, golden/results-summary.md, scenario.json) into specs/973-mg-973-convert-paper-claims-lineage/evidence/fixtures-sha256.txt
- [x] T003 Take the main property snapshot of the sixteen names (regex of SC-001) into specs/973-mg-973-convert-paper-claims-lineage/evidence/props-main.txt (retake after every later `git merge main`, C31)
- [x] T004 Recount the sites of the ten old files (rule of MG-970) into specs/973-mg-973-convert-paper-claims-lineage/evidence/inventory.txt; maps declare max(recount, 159-site inventory); the four T3 files keep 17/17/11/10 or more

## Phase 2: Foundational

- [x] T005 [P] Create tests/r6/hb/hb_claims_root.h and tests/r6/hb/hb_claims_root.cpp (counterpart of claims_common.py): planted experiments file, inventory, LF byte copy of the claim-table rules, frozen.json with the rules sha256 computed in the test, result and manifest files with entry hashes from `mg_evidence freeze write` (setup only); the independent reference Holm (step-down, ties by index, as `ref_holm`); `RULE` and `INVENTORY` constants copied verbatim
- [x] T006 [P] Create tests/r6/hb/decimal_text.h: half-even rounding of a decimal digit string to n places and the `.6g` rendering of the weights test, on digit strings only (no binary floating point, no product formatter)
- [x] T007 Add both to `hb_test_support` in tests/r6/hb/hb.cmake and build through the build token

## Phase 3: User Story 1 - claim-table guards keep exact assertions (P1) MVP

**Goal**: the four T3 claim-table CTests copy every condition exactly and run `mg_evidence claims holm|table` as subprocesses.
**Independent Test**: `ctest -R "^governance\.r6_(claim_table_rules|family_holm_once|claim_table_weights|claim_table_no_instrument_backing)$"` -> 4 pass; their maps hold only `exact` rows (55).

- [x] T008 [P] [US1] Write tests/r6/paper/claims/claim_table_rules.cpp (17 exact), claim_table_weights.cpp (11 exact, `.6g` via decimal_text) and claim_table_no_instrument_backing.cpp (10 exact): constants, reason strings, tolerances and expected values copied verbatim
- [x] T009 [US1] Write tests/r6/paper/claims/residual_family_holm_once.py (the stats.holm call-count assertion copied verbatim, planted root by path, `FAIL residual: evidence.family_table not found` when the Python claims code is gone, header naming the hand-over to MG-964/965, prints `residual_family_holm_once: OK` last) and tests/r6/paper/claims/family_holm_once.cpp (17 exact): residual run with `python -I`, exit 0 and OK line required, else `FAIL residual_family_holm_once.py`
- [x] T010 [US1] Switch the four registrations in tests/r6/experiments.cmake in place through `mg_r7_converted_test` (`ALLOW_INCLUDES` tests/harness and tests/r6/hb, `ALLOW_LINKS hb_test_support`, `SUBPROCESS_SCRIPTS` for the residual), TIMEOUT 300, LABELS governance, pass patterns from props-main.txt
- [x] T011 [US1] Write the four maps evidence/map-test_claim_table_rules.md, map-test_family_holm_once.md, map-test_claim_table_weights.md, map-test_claim_table_no_instrument_backing.md (exact rows only; residual rows name the residual file) and lint each
- [x] T012 [US1] Write and run evidence/mutation-claims.cases (each planted case plus one inverted condition per group, including a broken residual) into mutation-claims.log; every case fails on both sides
- [x] T013 [US1] Build and run the US1 regex through the build token; delete the four old test files in one commit with programs, maps and log; keep claims_common.py while any importer remains (grep), else delete it; update tests/r6/end_user_paths/honesty-reasons.json

## Phase 4: User Story 2 - lineage, tables and drift guards keep their verdicts (P1)

**Goal**: the nine lineage, tables and drift CTests run `mg_evidence lineage|tables render|tables drift` as subprocesses.
**Independent Test**: `ctest -R "^governance\.r6_(lineage_.*|tables_.*|drift_.*)$"` -> 9 pass.

- [x] T014 [P] [US2] Write tests/r6/paper/lineage/lineage_chain.cpp (18+3 with lineage_common.py's sites), lineage_check.cpp (12) and lineage_prov_schema.cpp (6); golden-lineage.json compared with the HA canonical JSON comparison, byte comparisons kept where the old test compared bytes
- [x] T015 [P] [US2] Write tests/r6/paper/tables/tables.cpp with mode render|deterministic|all_outcomes (37 shared): independent half-even re-rendering of scenario.json's decimal text via decimal_text.h, golden/results-summary.md compared by bytes, second write identical
- [x] T016 [P] [US2] Write tests/r6/paper/drift/drift.cpp with mode clean|planted|unmarked (28 shared): `pyrandomSelfCheck` first; study of 8 edit classes and 4 benign classes at 40 positions each on the fixture manuscript built from a read-only copy of docs/lab/paper/manuscript.md, seeds 20261203 + k (edit) and 20261203 + 8 + k (benign), numeral-spot, column-cell, plant and benign routines ported line by line; counts compared with report-golden.json
- [x] T017 [US2] Switch the nine registrations in tests/r6/experiments.cmake in place through `mg_r7_converted_test` with `ALLOW_LINKS hb_test_support` (TIMEOUT 300, LABELS governance, guards and pass patterns from props-main.txt)
- [x] T018 [US2] Write maps evidence/map-test_lineage_chain.md, map-test_lineage_check.md, map-test_lineage_prov_schema.md, map-test_tables.md, map-test_drift.md and lint each
- [x] T019 [US2] Write and run evidence/mutation-lineage.cases, mutation-tables.cases, mutation-drift.cases into .log files; every case fails on both sides
- [x] T020 [US2] Build and run the US2 regex through the build token; delete the old lineage, tables and drift test files with lineage_common.py (last importer) in per-area commits with programs, maps and logs; tests/r6/paper/citations untouched; update honesty-reasons.json

Drift note (2026-12-08, T013/T020): deleted the four claim-table, three lineage (with lineage_common.py) and the drift
harnesses. Kept as modules with no CTest: claims_common.py and tables/test_tables.py, both imported by
tests/evidence/claims/oracle.py (the MG-911 equivalence oracle; hand-over with MG-964/965). Their honesty entries are
removed (test_claim_table_rules.py stays for tests/r6/runner's test of the same name). The props regex of SC-001 holds
13 converted names plus the 3 re-pointed ones (16), as the spec counts.
US3 drift (T021): the committed repository holds no E41/E43/E44 result, so "edited result" and "unregistered metric"
are planted through the fold index on the copy (an index entry whose source sha256 differs from the result on disk; a
card-results file citing no.such_metric), not through a planted fold of real results.

## Phase 5: User Story 3 - re-pointed verdict tests obey the OK-line rule (P1)

**Goal**: `governance.r6_results_registry`, `docs.r6_validity_summary` and `governance.r6_validity_cards_cite_results` run cmake -P drivers over `mg_evidence results|cards check`.
**Independent Test**: each fails on its planted failing input (SC-005) and passes on the repository.

- [x] T021 [P] [US3] Write tests/r6/paper/verdicts/results_registry.cmake, validity_summary.cmake and validity_cards.cmake: write the old self-test's planted failing inputs into the work folder (missing row, changed outcome, file problem; one stale summary count; edited result, edited card, stale summary, unregistered metric), require a failing verdict on each, then require ok on the repository; print the unchanged OK line only when both hold, else `FAIL <case>` lines and a fatal error
- [x] T022 [US3] Re-point the three registrations in tests/governance/CMakeLists.txt (found by test name; lines 156-160 and 498-501 on main on 2026-12-07) keeping name, labels (governance / docs), timeouts (300, 300, 600), guards (`Python3_FOUND`; `Python3_FOUND AND TARGET midigenesis_ws`) and pass patterns, adding `FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL "`
- [x] T023 [US3] Write evidence/mutation-verdicts.cases (each planted input plus an ok verdict replaced by a failing one) and run into mutation-verdicts.log; run the three CTests through the build token

## Phase 6: User Story 4 - provably equivalent, no gap (P1)

**Independent Test**: allow-list, holdout-name and honesty checks pass; props-compare shows zero differences for the thirteen converted names and only the FAIL pattern for the three re-pointed ones.

- [x] T024 [US4] After the last `git merge main`, retake props-main.txt (C31), take evidence/props-branch.txt and run props-compare; zero differences for the thirteen converted names, only the added FAIL pattern for the three re-pointed names (SC-004)
- [x] T025 [US4] Record the "after" fixture hashes; identical to "before"
- [x] T026 [US4] Run `ctest -R "^governance\.(r7_test_oracle_allowlist|r7_tests_no_holdout_names|r6_test_honesty)$"` through the build token; all pass; map total at least 159 and the four T3 maps 100% exact
## Phase 7: Polish

- [x] T027 Grep the new sources for subject includes, literal holdout folder names and user home paths (prune out/r6-holdout first); none found
- [x] T028 Run the full Release ctest through the build token after the final `git merge main`; report per feature

## Dependencies

- Phase 1 -> Phase 2 -> US1 and US2 (independent; T016 needs MG-971's pyrandom.h). US3 needs only Phase 1 and MG-912.
- US4 (Phase 6) after US1-US3; Polish last.

## Parallel execution

- T005 and T006 in parallel. US1: T008 beside T009. US2: T014, T015, T016 in parallel. US3 in parallel with US1/US2.

## Implementation strategy

MVP = US1 (the T3 claim-table tests). US3 can land early because its subject (MG-912) passed before MG-955.

Closing notes (2026-12-08, slot-3):
- T024: props-main.txt held only the thirteen converted names, so props-compare runs with
  `-DADDED=docs.r6_validity_summary;governance.r6_results_registry;governance.r6_validity_cards_cite_results`:
  `properties: OK tests=13`. Against their old registrations (git diff origin/main -- tests/governance/CMakeLists.txt)
  the three re-pointed names keep their labels, PASS_REGULAR_EXPRESSION and timeouts; they gain the
  FAIL_REGULAR_EXPRESSION `(^|[\r\n])FAIL ` (validity_cards narrows its old bare `FAIL`) and an `if(TARGET mg_evidence)`
  guard (SC-004).
- T025: all twenty-one "before" fixtures re-hashed after the merge; identical (evidence/fixtures-sha256.txt).
- T027: grep clean (no subject includes, holdout folder names or home paths in the new sources).
- Final run (2026-12-08, after merging origin/main b79a2c0ca, cycle-time rule 2 targeted run instead of the full suite):
  `^(governance|docs)\.|^research\.r6_e15_entry|^core\.r7_|^evidence\.` 451/451 passed (2 skipped: corpus census and
  stored-corpus critique, recorded sources lost), including the 34 converted and re-pointed MG-971/973 tests,
  r7_test_oracle_allowlist, r7_tests_no_holdout_names, r6_test_honesty and cmake_script_policy. The previous run had
  found two defects, fixed in 531aee5c5: the (a|b) multi-mode NAMEs hid the ALLOW lists from the allow-list checker (now
  the trailing `*` pattern) and the verdict -P scripts lacked cmake_minimum_required. Goldens pins OK (1150 files).
- Converge (2026-12-08): no findings; tasks.md otherwise unchanged.
