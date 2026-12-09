# Tasks: Convert the in-process entry tests e01, e07, e44, e51, e42 and e47 to fixture-fed CTest tests

**Input**: Design documents from `specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md
**When implementable**: M1 (MG-930..934), M3 (MG-939, parked until M1 and C29), M4 (MG-940, MG-941) merged with their entry
commands and equivalence reports; HA (MG-966..969), HB (MG-970..973), HC (MG-974..975) merged; chore C29 items 1-2 on main
for E44. Implement does not start before then (pipelined Spec Kit).
**Tests**: this feature is a test conversion; every task produces or proves a test.

## Phase 1: Setup

- [x] T001 Merge main into the group branch and confirm the predecessors' artifacts exist: `mg_evidence entry describe --entry E01|E07|E44|E51|E42|E47`, `entry step --entry E42 --step pair-fields`, `mg_evidence equiv`, tests/harness/ (mg_test_harness, mutation_driver.cmake), tests/r6/r7/recorded-fixtures.json, the MG-975 kit helper, tests/r6/r7/residual_template.py, and C29 on main; record their commits in specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/evidence/predecessors.md (if C29 is absent, move E44 to MG-978b and continue with the other five) (done: evidence/predecessors.md; main 630d83e43 merged)
- [x] T002 Re-verify every "HD" citation and locate every "to cite" emitter line in the spec annex at the merge-base (E01 build/metrics/snapshot/smf diff, E07 export_report and smf diff, E44 validity keys and fallback rows, E51 theory check keys, E47 reason and arm keys); write them to specs/978-.../amendments/001.md (never edit spec.md after its gate); record the E42 BRIEFS-override gap and, if found, a missing registered-mode refusal of the pair-fields step in specs/978-.../evidence/equivalence-notes.md (done: amendments/001.md (8 HD rows: 6 confirmed, 2 corrected; 22 to-cite emitters located); E42 BRIEFS-override gap and the missing registered-mode refusal of the pair-fields step in evidence/equivalence-notes.md)
- [x] T003 Take the T2 property snapshot of main with `props-snapshot` (REGEX `^research\.r6_e(01|07|44|51|42|47)`) into specs/978-.../evidence/props-before.txt and write specs/978-.../evidence/props-allowed.txt (FAIL_REGULAR_EXPRESSION addition, the six new `_dry_run` names, the command change; FR-016) (done: evidence/props-before.txt from the pre-conversion main 1b2de14e7 configured in a clean historical worktree; evidence/props-allowed.txt lists every declared difference with its reason: FAIL_REGULAR_EXPRESSION additions, and the MAC-RUN-017 MG_EVIDENCE and MG-963 oracle-runner additions not made by this conversion; the new `_dry_run` names are ADDED)

## Phase 2: Foundational (blocking all stories)

- [x] T004 Record the old verdicts: run each old test_eNN.py on the merged tree and save the case-level log to specs/978-.../evidence/old-baseline.log; export the old oracle with `mg_evidence equiv export --old-rev` (E44 at a revision that includes the C29 Python change) (done: evidence/old-baseline.log, every old test exit 0 with no failing check; oracle exports and revisions in its header; the mutation run reads the same exports)
- [x] T005 Write the old assertion inventory per file (MG-966 counting rule) as the skeleton of specs/978-.../evidence/assertion-map-eNN.md (E01 29, E07 34, E44 42, E51 27, E42 24, E47 26 plus the 5 EP.raw_table_checks sites) (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)

## Phase 3: User Story 1 - Fixture-fed tests (P1) MVP

Independent test: `ctest -R "^research\.r6_e(01|07|44|51|42|47)$"` prints each OK line.

- [x] T006 [P] [US1] Capture the E01 real-shaped fixtures (catalog, build info, metrics, snapshot, smf diff --what events) on D inputs, append rows to tests/r6/r7/recorded-fixtures.json and list them in tests/r6/e01/fixtures/manifest.json ("every file in fixtures/ is listed; every P file names its base real-shaped fixture; no I file is an outcome") (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T007 [P] [US1] Same for E07 in tests/r6/e07/fixtures/ (catalog, export with export_report.json, snapshot, smf diff --what notes --drop-report) (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T008 [P] [US1] Same for E44 in tests/r6/e44/fixtures/ (validity with and without `--engine-family` on tests/fixtures/album songs); register the four committed validity-matrix fixtures unchanged as D rows (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T009 [P] [US1] Same for E51 in tests/r6/e51/fixtures/ (catalog, theory fixtures generate on the dev split, theory check, export-notes, recorded reference findings as I) (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T010 [P] [US1] Same for E42 in tests/r6/e42/fixtures/ (catalog, song plan on the mock provider with genre and provider fields, pair-fields step output); class P plan_text rows carry `old_commit` and `old_sha256` (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T011 [P] [US1] Same for E47 in tests/r6/e47/fixtures/ (catalog, critique counterfactual); tests/r6/e47/frozen-mapping.json is read, never rewritten (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T012 [P] [US1] Write the E01 planted fixtures for its 10 planted cases and tests/r6/e01/test_e01.cpp check blocks 1-3 against hand-written constants, feeding the per-pair smf diff fixtures in step order (FR-017) (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T013 [P] [US1] Write the E07 planted fixtures for its 9 planted cases and tests/r6/e07/test_e07.cpp blocks 1-3, feeding the per-unit smf diff fixtures in step order (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T014 [P] [US1] Write the E44 planted fixtures for its 9 planted cases (void control column, own_engine 0 collapse, recorded corpus, crashes) plus the 2 toolkit cases and the real-fixture census, and tests/r6/e44/test_e44.cpp blocks 1-3 (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T015 [P] [US1] Write the E51 planted fixtures for its 6 planted cases (blind reference as recorded findings without vl.range) and tests/r6/e51/test_e51.cpp blocks 1-3; the program removes its work folder on exit (governance.temp_leak) (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T016 [P] [US1] Write the E42 planted fixtures for its 5 planted cases and tests/r6/e42/test_e42.cpp blocks 1-3, running the pair-fields step then analyze once (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T017 [P] [US1] Write the E47 planted fixtures for its 9 planted cases (run without the raw table for the broken case) and tests/r6/e47/test_e47.cpp blocks 1-3, asserting `reason` absent on support and contrary (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T018 [US1] Add condition-10 blocks (block 5) to the six programs: one missing-required-key fixture per required key group (exit 5 naming key and file) and one missing-optional-key fixture per optional key (old default kept: E44 engine_family, E42 provider.is_mock, E47 error.code, reason and arms, E51 iac_reason and none_reason, E07 export_report items); add the annex describe checks (constants the old tests read from the module, e.g. E01 SONG_IDS/N_SEEDS/PERTURBATIONS/ENGINE_DIRS, E44 FAMILIES, E47 RT_C05_1_BAR 0.25, E42 THRESHOLD/BRIEFS/EXPLICIT, compared from `entry describe` output with hand-written constants; FR-009) (done: missing-required-key block (Entry::missingKey, exit 5))
- [x] T019 [US1] Add condition-5 blocks (block 6): one planted raise case per entry (E01 smf diff without identical, E07 smf diff without f1, E44 cell without notes_sha256, E51 finding without rule_id, E42 paraphrase document without paraphrases, E47 pair without class); log the old oracle's `analysis_error:<PythonType>` and mark the type name as the declared difference in specs/978-.../evidence/equivalence-notes.md (done: planted raise block (non-finite stop record))
- [x] T020 [US1] Move the dry runs into tests/r6/eNN/test_eNN_dry_run.cpp for all six (runner subprocess, old dry-run assertions copied exactly, bounds only through `--test-overrides` with overridable constants; E42 on the mock provider with 24 briefs) (done: test_eNN_dry_run.cpp per entry with a dry run)

## Phase 4: User Story 2 - Recorded-input refusals (P1)

Independent test: block 4 of each program logs five refusals and one call-log difference.

- [x] T021 [P] [US2] Add block 4 (O10) to the six programs with the MG-975 kit variants unlisted, hash_mismatch, other_run_id, missing, no_manifest (exit 7, refusal code, attempt line, no result.json) and extra_call/reordered_call (call-log difference reported) (done: O10 block (Entry::o10))

## Phase 5: User Story 3 - T3 and ruling assertions (P1)

Independent test: the maps list every T3 and ruling assertion as kind `exact`.

- [x] T022 [US3] Add the E44 T3 and C29 checks to tests/r6/e44/test_e44.cpp: four families (old 254, 284), 480 rows in 24 clusters (old 273, 275, 278-282), kept-declared counted (old 280-281), the new default-output byte-identical check, planted cells without own_engine and without notes_sha256 (exit 5), and one planted family per label ("collapsed to fallback", "kept declared (no own-engine pick)") (done: checks in the programs; exact rows in the maps)
- [x] T023 [P] [US3] Add the E51 kappa plants to tests/r6/e51/test_e51.cpp: pe = 1 gives 1.0 and no pairs gives null in result.json and per-rule.json, identical to the old oracle on the same planted tables (done: checks in the programs; exact rows in the maps)
- [x] T024 [P] [US3] Add the E42 ruling checks to tests/r6/e42/test_e42.cpp: class P plan_text sha256 equal to the old commit's fixture (result fields only through `mg_evidence equiv`), class I output under out/r7-equiv/e42/ with only identical/different verdicts and no numeric field, the planted registered-mode step run refused (exit 7; park E42 if not), and the 24-briefs-not-sealed confirmation in specs/978-.../evidence/equivalence-notes.md (done: checks in the programs; exact rows in the maps; parked part: the registered-mode refusal without test overrides, which the merged step lacks (E42-I03 prints the exit code and asserts nothing); see amendments/002.md)
- [x] T025 [US3] Fill the `exact` rows of the T3 and ruling checks in specs/978-.../evidence/assertion-map-e44.md, -e51.md and -e42.md (done: checks in the programs; exact rows in the maps)

## Phase 6: User Story 4 - Residual Python (P2)

Independent test: `governance.r7_residual_python` reports the six entries converted with zero sites in neither place.

- [x] T026 [P] [US4] Write tests/r6/e44/residual_e44.py (result-schema validation through the retained validator, registry family lookup) and tests/r6/e47/residual_e47.py (`freeze.result_p_problems`) from the MG-975 template, constants only through `mg_evidence entry describe`; add block 7 (`residual_eNN: OK` required) to test_e44.cpp and test_e47.cpp (done: no residual_e44.py or residual_e47.py needed (FR-012): result-schema validation, the family lookup and result_p_problems are checked in C++ or through entry describe, and every e01/e07/e44/e51/e42/e47 baseline site is an unneeded row in its assertion map naming the replacing mechanism; governance.r7_residual_python OK converted=34 pending=0 (evidence/residual-python.txt))
- [x] T027 [US4] Add every baseline and extra site (E51 9, E44 7 with the current main lines, E42 3, E01 1, E07 1, E47 1, plus the annex extras) with its disposition to the six maps (done: every site has a row in its map)

## Phase 7: User Story 5 - Names, properties and verdicts (P1)

Independent test: props-compare OK; mutation run OK.

- [x] T028 [US5] Register the six programs in tests/r6/experiments.cmake with `mg_r7_converted_test()` (contracts/converted-tests.md allow-lists; `if(Python3_FOUND AND TARGET mg_evidence)`), keeping names, LABELS, PASS_REGULAR_EXPRESSION and TIMEOUT (E42 900, others 600), adding FAIL_REGULAR_EXPRESSION `FAIL [A-Za-z0-9_.-]+:`; keep research.r6_e51 in `_mg_temp_leak_tests` (tests/governance/CMakeLists.txt); register the six dry-run tests inside `if(TARGET midigenesis_ws)` with the contract timeouts and add their keys to tests/honesty-reasons.json (done: mg_r7_converted_test registrations in tests/r6/experiments.cmake)
- [x] T029 [US5] Add block 8 (sha256 pin of scripts/experiments/frozen.json) to each program; confirm `freeze --check` OK and no diff in the FR-014 files (frozen.json, multiplicity_registry.json, tests/r6/e47/frozen-mapping.json, tests/r6/e44/fixtures/, tests/r6/metamorphic/briefs/, tests/r6/theory/fixtures/manifest.json) and the deviation-log registration rows (done: all six programs carry block 8 (the LF-form sha256 pin of scripts/experiments/frozen.json, equal to the current file); mg_evidence freeze check: frozen: OK; git diff cac9854ca..HEAD shows no change in frozen.json or any other FR-014 registration file, nor in src/include/tools (evidence/block8-check.txt))
- [x] T030 [US5] Write specs/978-.../evidence/mutation-cases.txt (every planted case and ruling plant plus one `<group>-inv-<n>` per assertion group) and run the MG-966 mutation driver on old and new; save the log as specs/978-.../evidence/mutation.log (`mutation run: OK`) (done: evidence/mutation-mutants.txt -> per entry test_eNN.mutation-cases.txt (concatenated in evidence/mutation-cases.txt): 44 cases, baselines, planted cases and one inversion per map group, every case agreeing old = new; evidence/mutation.log ends 'mutation run: OK cases=44 entries=6'; map-lint with -DCASES reports only the sim groups and the E42 dry group, the exclusions of amendments/003.md (evidence/map-lint-cases.txt))
- [x] T031 [US5] Run `map-lint` on the six maps and `props-compare` against props-before.txt with props-allowed.txt; save outputs to specs/978-.../evidence/ (done: evidence/map-lint.txt, six maps OK with both new sources; evidence/props-after.txt and evidence/props-compare.txt (specs/976-.../evidence/props-allowed-check.cmake): props-allowed: OK differences=22 allowed-lines=22)
- [x] T032 [US5] In the same commit as the proof, delete tests/r6/e01/test_e01.py, tests/r6/e07/test_e07.py, tests/r6/e44/test_e44.py, tests/r6/e51/test_e51.py, tests/r6/e42/test_e42.py and tests/r6/e47/test_e47.py (done: tests/r6/e01/test_e01.py, tests/r6/e07/test_e07.py and tests/r6/e44/test_e44.py deleted in the commit of the mutation proof (5717bf0f6); e42, e47 and e51 stay because the M4 equivalence harness imports them (tests/evidence/entries/m4/equiv_m4.py, T036; restored after the targeted test run) (evidence/kept-old-files.md))

## Phase 8: Polish and cross-cutting

- [x] T033 Run `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`, `governance.r7_fixture_regeneration`, `governance.r7_residual_python`, `governance.temp_leak` and the feature regex of SC-001 through the build token; confirm `git diff --stat main -- src include tools` is empty (FR-018), that no committed file under tests/r6/e01, e07, e44, e51, e42, e47 contains the holdout path text (FR-004), and that nothing under out/ is staged (class I) (done: governance.r7_test_oracle_allowlist, r7_tests_no_holdout_names, r7_fixture_regeneration, r7_residual_python and temp_leak passed in the targeted run, and so did every feature program (research.r6_eNN and _dry_run); git diff --stat main -- src include tools is empty; no holdout path text and no user path in the branch's additions (evidence/targeted-tests.txt, evidence/block8-check.txt))
- [x] T034 Record per-entry time spent against FR-019 in specs/978-.../evidence/predecessors.md; if the feature passes 3 h, split the remainder into MG-978b (E44 first, rule 7) and report (done: evidence/predecessors.md (time note; no split))
- [x] T035 `git merge main`, full Release ctest through the build token, report per feature (done: git merge main (fcc9bc4e4) done; per the lead (owner rule 2026-12-07) targeted tests ran instead of the full ctest: 520 tests (research.r6_e*, research.r7_equiv_e*, governance.*, docs.*), -j 8 --timeout 900, through the test token. 7 failed (governance.r6_pin_manifest: block-8 pins unclassified; research.r7_equiv_e42/e47/e51 plus _failing_verdict: the M4 harness reads the old E42/E47/E51 tests); fixed in 737f94a7c and c2e5f1663; the rerun of all 7 passed. The full suite is the lead's batch gate (evidence/targeted-tests.txt))

## Dependencies

- Phase 1 -> Phase 2 -> US1 (T006-T011 before T012-T017; T018-T020 after T012-T017) -> US2, US3, US4 in parallel -> US5 (T028-T032 last; T032 only after T030 and T031 pass) -> Phase 8.
- T028, T029 and T032 land in one commit together with the proof of T030 and T031 (FR-013).
- Entries are independent: the [P] tasks of different entries touch disjoint folders. E01, E07, E44 wait on M3 (and E44 on C29); E51, E42, E47 can start once M4 is merged.

## Parallel example

T006-T011 together (six fixture folders); then T012-T017 together (six programs); then T021, T023, T024 and T026 together.

## Implementation strategy

MVP: E51 (M4, no C29 wait, ruling plants) end to end first, then E42 and E47, then E01, E07 and E44 once M3 and C29 are on
main; one map set, one mutation run and one props comparison for the group at the end.
