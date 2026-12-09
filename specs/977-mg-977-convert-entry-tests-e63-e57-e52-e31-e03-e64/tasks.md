# Tasks: Convert the in-process entry tests e63, e57, e52, e31, e03 and e64 to fixture-fed CTest tests

**Input**: Design documents from `specs/977-mg-977-convert-entry-tests-e63-e57-e52-e31-e03-e64/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md
**When implementable**: M1 (MG-930..934), M2 (MG-936, MG-937) and M3 (MG-938, itself parked until M1 and C29) merged with
their entry commands and equivalence reports; HA (MG-966..969), HB (MG-970..973), HC (MG-974..975) merged. Implement does
not start before then (pipelined Spec Kit).
**Tests**: this feature is a test conversion; every task produces or proves a test.

## Phase 1: Setup

- [x] T001 Merge main into the group branch and confirm the predecessors' artifacts exist: `mg_evidence entry describe --entry E63|E57|E52|E31|E03|E64`, `entry step` for E57 (random-plans), E52 (passages), E31 (briefs), E64 (perturbations, writer), tests/harness/ (mg_test_harness, mutation_driver.cmake), tests/r6/r7/recorded-fixtures.json, the MG-975 kit helper, tests/r6/r7/residual_template.py and the stand-in under tests/r6/holdout/; record their commits in specs/977-mg-977-convert-entry-tests-e63-e57-e52-e31-e03-e64/evidence/predecessors.md (done: evidence/predecessors.md; main 630d83e43 merged)
- [x] T002 Re-verify every condition-10 citation marked "HD" in the spec annex at the merge-base, including the E52 fixtures-generate data-model difference (src/cli/studio_theory_fixtures.cpp:183, 196-197) and the absence of an `album links` emitter for E31; write corrections (if any) to specs/977-.../amendments/001.md (never edit spec.md after its gate); record the E52 data-model difference and the missing E31 `album links` emitter as reported gaps for the lead in specs/977-.../evidence/equivalence-notes.md (spec Edge Cases) (done: amendments/001.md (32 rows: 27 confirmed, 5 corrected, 0 reclassified); E52 fixtures-generate data-model difference and the absent E31 `album links` emitter confirmed in evidence/equivalence-notes.md)
- [x] T003 Take the T2 property snapshot of main with `props-snapshot` (REGEX `^research\.r6_e(63|57|52|31|03|64)`) into specs/977-.../evidence/props-before.txt and write specs/977-.../evidence/props-allowed.txt (FAIL_REGULAR_EXPRESSION addition, the six new `_dry_run` names, the command change; FR-016) (done: evidence/props-before.txt from the pre-conversion main 1b2de14e7 configured in a clean historical worktree; evidence/props-allowed.txt lists every declared difference with its reason: FAIL_REGULAR_EXPRESSION additions, and the MAC-RUN-017 MG_EVIDENCE and MG-963 oracle-runner additions not made by this conversion; the new `_dry_run` names are ADDED)

## Phase 2: Foundational (blocking all stories)

- [x] T034 Write tests/harness/entry_run.h (header only; standard library and tests/harness headers only): RunFolder (recorded calls in the runner's MG-909 listing form with sha256, run files, steps.json, mutations drop-line / change-after-listing / remove file / remove listing / other run id), analyze/step/describe subprocess runners with parsed JSON, and `at()` path helpers; shared by MG-976..MG-977 (and usable by MG-978..982) (done: tests/harness/entry_run.h)
- [x] T035 Per entry, register the converted program from a fragment tests/r6/eNN/eNN.cmake (mg_r7_converted_test with empty ALLOW_INCLUDES/ALLOW_LINKS) included by tests/r6/experiments.cmake in place of the old add_test's command; old CTest name, labels, timeout and pass pattern unchanged (done: registered from tests/r6/eNN/eNN.cmake or tests/r6/experiments.cmake with mg_r7_converted_test)
- [x] T036 For each old test file a research.r7_equiv_eNN harness imports (Sim class), keep the file on disk unregistered instead of deleting it (spec FR-013 exception), and list it in specs/977-mg-977-convert-entry-tests-e63-e57-e52-e31-e03-e64/evidence/kept-old-files.md (done: evidence/kept-old-files.md)

- [x] T004 Record the old verdicts: run each old test_eNN.py on the merged tree and save the case-level log (planted case names and verdicts) to specs/977-.../evidence/old-baseline.log; export the old oracle with `mg_evidence equiv export --old-rev` for the mutation run (done: evidence/old-baseline.log, every old test exit 0 with no failing check; oracle exports and revisions in its header; the mutation run reads the same exports)
- [x] T005 Write the old assertion inventory per file (MG-966 counting rule) as the skeleton of specs/977-.../evidence/assertion-map-eNN.md for the six entries (E63 29, E57 26, E52 38, E31 36, E03 41, E64 34) (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)

## Phase 3: User Story 1 - Fixture-fed tests (P1) MVP

Independent test: `ctest -R "^research\.r6_e(63|57|52|31|03|64)$"` prints each OK line.

- [x] T006 [P] [US1] Capture the E63 real-shaped fixtures (adherence, lab arm with manifest.grammar and defaulted) on D inputs, append rows to tests/r6/r7/recorded-fixtures.json and list them with sha256 and class in tests/r6/e63/fixtures/manifest.json ("every file in fixtures/ is listed; every P file names its base real-shaped fixture; no I file is an outcome"); sealed-brief cases use only the tests/r6/holdout stand-in (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T007 [P] [US1] Same for E57 in tests/r6/e57/fixtures/ (adherence, lab arm with constraint_set/key/genre, snapshot and reproduce files) (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T008 [P] [US1] Same for E52 in tests/r6/e52/fixtures/ (catalog, theory key, key batch, fixtures generate as written by the emitter, error envelope) (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T009 [P] [US1] Same for E31 in tests/r6/e31/fixtures/ (auto album, auto log, album arc, album relations, album duplicates on tests/fixtures/album/*.mgl); the `album links` keys only as P files labelled "emitter absent" (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T010 [P] [US1] Same for E03 in tests/r6/e03/fixtures/ (catalog, plan set, smf dump --notes, export) on tests/fixtures/mgl/genres/*.mgl; R6-004 songs only as I intermediates (note hashes, plan-set records) (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T011 [P] [US1] Same for E64 in tests/r6/e64/fixtures/ (analyze report metrics, catalog, metric cards, export files, smf dump notes, lab perturb) (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T012 [P] [US1] Write the E63 planted fixtures for its 8 planted cases and tests/r6/e63/test_e63.cpp check blocks 1-3 (manifest, baseline, planted cases) against hand-written constants, including the sha256 pin of scripts/experiments/prompt_attributes.json (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T013 [P] [US1] Write the E57 planted fixtures for its 4 planted cases and tests/r6/e57/test_e57.cpp blocks 1-3, feeding `entry step --step random-plans` per attempt in the step-list order (FR-017); pin seed 2026 primary and seed 7 description (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T014 [P] [US1] Write the E52 planted fixtures for its 8 planted cases (including the BAR_P0 support key batch and the FR-002 group-hash match and mismatch fixtures-generate outputs) and tests/r6/e52/test_e52.cpp blocks 1-3, running `entry step --step passages` then analyze once (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T015 [P] [US1] Write the E31 planted fixtures for its 6 planted cases (with the raw-table checks of the crash case) and tests/r6/e31/test_e31.cpp blocks 1-3, running `entry step --step briefs` then analyze once (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T016 [P] [US1] Write the E03 planted fixtures for its 8 planted cases and tests/r6/e03/test_e03.cpp blocks 1-3; the check that the analysis source does not name the holdout builds the text at run time from the `@HOLDOUT@` token (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T017 [P] [US1] Write the E64 planted fixtures for its 8 planted cases and tests/r6/e64/test_e64.cpp blocks 1-3, feeding `entry step --step perturbations` and `--step writer` per song (FR-017); pin the card_inputs format-loss rule (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T018 [US1] Add condition-10 blocks (block 5) to the six programs: one missing-required-key fixture per required key group (exit 5 naming key and file) and one missing-optional-key fixture per optional key (old default kept), per the spec annex (done: missing-required-key block (exit 5 entry.validation.missing_key))
- [x] T019 [US1] Add condition-5 blocks (block 6): one planted raise case per entry (E63 adherence without score_vs_plan, E57 lab arm without constraint_set, E52 key without mode, E31 auto album without outcome, E03 smf dump without notes, E64 export without files); log the old oracle's `analysis_error:<PythonType>` and mark the type name as the declared difference in specs/977-.../evidence/equivalence-notes.md (done: planted raise block; analysis_error type name is the declared difference)
- [x] T020 [US1] Move the dry runs into tests/r6/eNN/test_eNN_dry_run.cpp for all six (runner subprocess, old dry-run assertions copied exactly; E52's three phases in one test; E63 on the stand-in holdout) (done: all six; E63 on the synthetic stand-in holdout in tests/r6/e63/test_e63_dry_run.cpp, rows E63D-01..05 of evidence/test_e63.assertion-map.md; research.r6_e63_dry_run keeps its name)

## Phase 4: User Story 2 - Recorded-input refusals (P1)

Independent test: block 4 of each program logs five refusals and one call-log difference.

- [x] T021 [P] [US2] Add block 4 (O10) to the six programs with the MG-975 kit variants unlisted, hash_mismatch, other_run_id, missing, no_manifest (exit 7, refusal code, attempt line, no result.json) and extra_call/reordered_call (call-log difference reported) (done: O10 block (unlisted, hash_mismatch, other_run_id, missing, no_manifest, call-log differences))

## Phase 5: User Story 3 - T3 exact assertions (P1)

Independent test: the maps of E63, E52, E31, E03 list every T3 assertion as kind `exact`.

- [x] T022 [P] [US3] Fill the `exact` rows: E63 sealed briefs never read (old 153, 171-174, 239-240), E52 `as` arm not run (old 120-123), E31 B-C (old 142-144, 149) plus the new B = C contract check, E03 ENERGY (old 134, 140, 154-156, 193-195, 211-213) in specs/977-.../evidence/assertion-map-eNN.md (done: exact rows in the six maps)
- [x] T023 [US3] Add the new E31 check of the record the merged MG-937 contract defines for B = C to tests/r6/e31/test_e31.cpp; if the contract defines no not_estimable record, assert the contract as merged and report the gap to the lead in specs/977-.../evidence/equivalence-notes.md (done: the merged MG-937 contract defines no not_estimable record for B = C (an ordinary B-C paired row plus b_c_by_construction true); new check E31-BC asserts that contract on a planted support run with arm-C links replies equal to arm B; gap reported in evidence/equivalence-notes.md (T023 section); research.r6_e31 passed (evidence/test_e31.bc-run.log))

## Phase 6: User Story 4 - Residual Python (P2)

Independent test: `governance.r7_residual_python` reports the six entries converted with zero sites in neither place.

- [x] T024 [US4] Write tests/r6/e52/residual_e52.py (BAR_P0 describe check) from the MG-975 template, constants only through `mg_evidence entry describe`; add block 7 (residual subprocess, `residual_e52: OK` required) to tests/r6/e52/test_e52.cpp (done: no residual_e52.py needed (FR-012): BAR_P0 is read through mg_evidence entry describe in test_e52.cpp, and every e52/e63/e57/e31/e03/e64 baseline site is an unneeded row in its assertion map naming the replacing mechanism; governance.r7_residual_python OK converted=34 pending=0 (evidence/residual-python.txt))
- [x] T025 [US4] Add every baseline and extra site (E52 17, E03 11, E57 2, E64 2, E63 1, E31 1, plus the annex extras) with its disposition (residual or `unneeded: <mechanism>`) to the six maps (done: every site has a row in its map; E63 line 156 (FR-008 file-text check) is listed as an open gap)

## Phase 7: User Story 5 - Names, properties and verdicts (P1)

Independent test: props-compare OK; mutation run OK.

- [x] T026 [US5] Register the six programs in tests/r6/experiments.cmake with `mg_r7_converted_test()` (contracts/converted-tests.md allow-lists; `if(Python3_FOUND AND TARGET mg_evidence)`), keeping names, LABELS, PASS_REGULAR_EXPRESSION, TIMEOUT (E63 900, E57 900, E52 600, E31 900, E03 1200, E64 300) and E03 PROCESSORS 2, adding FAIL_REGULAR_EXPRESSION `FAIL [A-Za-z0-9_.-]+:`; register the six dry-run tests inside `if(TARGET midigenesis_ws)` with the contract timeouts (new names, so not a T2 difference; E03 dry run keeps PROCESSORS 2) and add their keys to tests/honesty-reasons.json (done: mg_r7_converted_test registrations; dry-run tests listed in honesty-reasons.json)
- [x] T027 [US5] Add block 8 (sha256 pin of scripts/experiments/frozen.json) to each program; confirm `freeze --check` OK and no diff in the FR-014 files (frozen.json, multiplicity_registry.json, prompt_attributes.json, holdout_attributes.json, docs/lab/engineering/protocol/prompts/tuning.json and holdout.json, tests/fixtures/r6/manifest.json) and the deviation-log registration rows (done: all six programs carry block 8 (the LF-form sha256 pin of scripts/experiments/frozen.json, equal to the current file); mg_evidence freeze check: frozen: OK; git diff cac9854ca..HEAD shows no change in frozen.json or any other FR-014 registration file, nor in src/include/tools (evidence/block8-check.txt))
- [x] T028 [US5] Write specs/977-.../evidence/mutation-cases.txt (every planted case plus one `<group>-inv-<n>` per assertion group) and run the MG-966 mutation driver on old and new; save the log as specs/977-.../evidence/mutation.log (`mutation run: OK`) (done: evidence/mutation-mutants.txt -> per entry test_eNN.mutation-cases.txt (concatenated in evidence/mutation-cases.txt): 20 cases, one baseline per program and one analysis-inv (and dry-run-inv for E63) per map group, every case agreeing old = new; evidence/mutation.log ends 'mutation run: OK cases=20 entries=6'; map-lint with -DCASES OK for all six maps (evidence/map-lint-cases.txt))
- [x] T029 [US5] Run `map-lint` on the six maps and `props-compare` against props-before.txt with props-allowed.txt; save outputs to specs/977-.../evidence/ (done: evidence/map-lint.txt, six maps OK with both new sources; evidence/props-after.txt and evidence/props-compare.txt (specs/976-.../evidence/props-allowed-check.cmake): props-allowed: OK differences=23 allowed-lines=23)
- [x] T030 [US5] In the same commit as the proof, delete tests/r6/e63/test_e63.py, tests/r6/e57/test_e57.py, tests/r6/e52/test_e52.py, tests/r6/e31/test_e31.py, tests/r6/e03/test_e03.py and tests/r6/e64/test_e64.py (done: tests/r6/e03/test_e03.py and tests/r6/e64/test_e64.py deleted in the commit of the mutation proof; e63, e57, e52 and e31 stay because their equivalence harnesses import them (T036, evidence/kept-old-files.md))

## Phase 8: Polish and cross-cutting

- [x] T031 Run `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`, `governance.r7_fixture_regeneration`, `governance.r7_residual_python` and the feature regex of SC-001 through the build token; confirm `git diff --stat main -- src include tools` is empty (FR-018) and that no committed file under tests/r6/e63, e57, e52, e31, e03, e64 contains the holdout path text (FR-004, `@HOLDOUT@` token only) (done: governance.r7_test_oracle_allowlist, r7_tests_no_holdout_names, r7_fixture_regeneration, r7_residual_python and temp_leak passed in the targeted run, and so did every feature program (research.r6_eNN and _dry_run); git diff --stat main -- src include tools is empty; no holdout path text and no user path in the branch's additions (evidence/targeted-tests.txt, evidence/block8-check.txt))
- [x] T032 Record per-entry time spent against FR-019 in specs/977-.../evidence/predecessors.md; if the feature passes 3 h, split the remainder into MG-977b (E52 first, rule 7) and report (done: evidence/predecessors.md (time note; no split))
- [x] T033 `git merge main`, full Release ctest through the build token, report per feature (done: git merge main (fcc9bc4e4) done; per the lead (owner rule 2026-12-07) targeted tests ran instead of the full ctest: 520 tests (research.r6_e*, research.r7_equiv_e*, governance.*, docs.*), -j 8 --timeout 900, through the test token. 7 failed (governance.r6_pin_manifest: block-8 pins unclassified; research.r7_equiv_e42/e47/e51 plus _failing_verdict: the M4 harness reads the old E42/E47/E51 tests); fixed in 737f94a7c and c2e5f1663; the rerun of all 7 passed. The full suite is the lead's batch gate (evidence/targeted-tests.txt))

## Dependencies

- Phase 1 -> Phase 2 -> US1 (T006-T011 before T012-T017; T018-T020 after T012-T017) -> US2, US3, US4 in parallel -> US5 (T026-T030 last; T030 only after T028 and T029 pass) -> Phase 8.
- T026, T027 and T030 land in one commit together with the proof of T028 and T029 (FR-013).
- Entries are independent of each other: the [P] tasks of different entries touch disjoint folders. E03 and E64 wait only on M3 (MG-938); E63, E57, E52 and E31 can start once M2 is merged.

## Parallel example

T006-T011 together (six fixture folders); then T012-T017 together (six programs); then T021, T022 and T024 together.

## Implementation strategy

MVP: E52 (largest, residual file, T3) end to end first (T008, T014, its blocks, residual, map, mutation, delete), then the
other five in the same pattern; one map set, one mutation run and one props comparison for the group at the end.

## Update 2026-12-08

T034-T036 follow the spec divergence note and the Session 2026-12-08 clarifications: planted run folders are built at
test time (T012-T017 build them with entry_run.h rather than committing captured run folders; real-shaped D fixtures stay
those already under tests/evidence/entries/*/real), residual files only for sites describe or a shaped input cannot
express (T024), and T030 deletes only old files no equivalence harness imports (T036 keeps the others).

## Phase 9: Convergence

- [x] T037 Convert old tests/r6/e63/test_e63.py line 156 (FR-008 file-text check) to a C++ check in tests/r6/e63/test_e63.cpp, or declare it residual with its reason in evidence/test_e63.assertion-map.md per FR-005 (done: check E63-FR008 in tests/r6/e63/test_e63.cpp reads the analyze output, prompts.json and derangement.json for the marker text)
