# Tasks: Convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to fixture-fed CTest tests

**Input**: Design documents from `specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md
**When implementable**: M1 (MG-930..934) and M2 (MG-935) merged; HA (MG-966..969), HB (MG-970..973), HC (MG-974..975)
merged; chores C20, C21 and C29 item 5 on main. Implement does not start before then (pipelined Spec Kit).
**Tests**: this feature is a test conversion; every task produces or proves a test.

## Phase 1: Setup

- [x] T001 Merge main into the group branch and confirm the predecessors' artifacts exist: `mg_evidence entry describe --entry E02|E06|E17|E29|E59|E43`, `entry step` for E06/E17, tests/harness/ (mg_test_harness, mutation_driver.cmake), tests/r6/r7/recorded-fixtures.json, the MG-975 kit helper and tests/r6/r7/residual_template.py; record their commits in specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/evidence/predecessors.md (done: evidence/predecessors.md; main 630d83e43 merged)
- [x] T002 Re-verify every condition-10 citation marked "HD" in the spec annex at the merge-base; write corrections (if any) to specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/amendments/001.md (never edit spec.md after its gate) (done: amendments/001.md (44 rows: 39 confirmed, 5 corrected envelope lines in src/cli/studio_core.cpp, 0 reclassified); evidence/equivalence-notes.md (no gap))
- [x] T003 Take the T2 property snapshot of main with `props-snapshot` (REGEX `^research\.r6_e(02|06|17|29|59|43)`) into specs/976-.../evidence/props-before.txt and write the allowed-differences file specs/976-.../evidence/props-allowed.txt (FAIL_REGULAR_EXPRESSION addition, the four new `_dry_run` names, the command change; FR-016) (done: evidence/props-before.txt from the pre-conversion main 1b2de14e7 configured in a clean historical worktree; evidence/props-allowed.txt lists every declared difference with its reason: FAIL_REGULAR_EXPRESSION additions, and the MAC-RUN-017 MG_EVIDENCE and MG-963 oracle-runner additions not made by this conversion; the new `_dry_run` names are ADDED)

## Phase 2: Foundational (blocking all stories)

- [x] T034 Write tests/harness/entry_run.h (header only; standard library and tests/harness headers only): RunFolder (recorded calls in the runner's MG-909 listing form with sha256, run files, steps.json, mutations drop-line / change-after-listing / remove file / remove listing / other run id), analyze/step/describe subprocess runners with parsed JSON, and `at()` path helpers; shared by MG-976..MG-977 (and usable by MG-978..982) (done: tests/harness/entry_run.h)
- [x] T035 Per entry, register the converted program from a fragment tests/r6/eNN/eNN.cmake (mg_r7_converted_test with empty ALLOW_INCLUDES/ALLOW_LINKS) included by tests/r6/experiments.cmake in place of the old add_test's command; old CTest name, labels, timeout and pass pattern unchanged (done: registered from tests/r6/eNN/eNN.cmake or tests/r6/experiments.cmake with mg_r7_converted_test)
- [x] T036 For each old test file a research.r7_equiv_eNN harness imports (Sim class), keep the file on disk unregistered instead of deleting it (spec FR-013 exception), and list it in specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/evidence/kept-old-files.md (done: evidence/kept-old-files.md)

- [x] T004 Record the old verdicts: run each old test_eNN.py on the merged tree and save the case-level log (planted case names and verdicts) to specs/976-.../evidence/old-baseline.log; export the old oracle with `mg_evidence equiv export --old-rev` for the mutation run (done: evidence/old-baseline.log, every old test exit 0 with no failing check; oracle exports and revisions in its header; the mutation run reads the same exports)
- [x] T005 Write the old assertion inventory per file (counting rule: `expect(`, `assert`, `check(` sites; Sim `check` stub listed) as the skeleton of specs/976-.../evidence/assertion-map-eNN.md for the six entries (E02 36, E06 32, E17 73, E29 39, E59 35, E43 29) (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)

## Phase 3: User Story 1 - Fixture-fed tests (P1) MVP

Independent test: `ctest -R "^research\.r6_e(02|06|17|29|59|43)$"` prints each OK line.

- [x] T006 [P] [US1] Capture the E02 real-shaped fixtures (cards, reproduce, snapshot, form-score, adherence, metrics, lab perturb, mgl ablate) on D inputs, append rows to tests/r6/r7/recorded-fixtures.json and list them with sha256 and class in tests/r6/e02/fixtures/manifest.json ("every file in fixtures/ is listed; every P file names its base real-shaped fixture; no I file is an outcome") (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T007 [P] [US1] Same for E06 in tests/r6/e06/fixtures/ (help, info, snapshot file, lock add, edit apply, lab lock-cases, MCP read/propose/promote captured on a dev song) (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T008 [P] [US1] Same for E17 in tests/r6/e17/fixtures/ (help, snapshot, record step answers); register the existing seams-01_ignition.json unchanged as a D row (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T009 [P] [US1] Same for E29 in tests/r6/e29/fixtures/ (auto run, auto log, auto log --trace, auto curve, export record) (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T010 [P] [US1] Same for E59 in tests/r6/e59/fixtures/ (analyze --composite, metrics card --all, lab control) (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T011 [P] [US1] Same for E43 in tests/r6/e43/fixtures/ (validity levels on dev songs; stand-in holdout only) (done: per the 2026-12-08 update: real-shaped inputs are the D fixtures already under tests/ and recorded/ cases; planted run folders are built at test time)
- [x] T012 [P] [US1] Write the E02 planted fixtures for its 17 planted cases (MG-975 mapping) and tests/r6/e02/test_e02.cpp check blocks 1-3 (manifest, baseline, planted cases) against hand-written constants (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T013 [P] [US1] Write the E06 planted fixtures for its 9 planted cases (including run folders with case lists of the old SIZES and a tampered cases.json) and tests/r6/e06/test_e06.cpp blocks 1-3, feeding `entry step` plan, propose and row per case in case order (FR-017) (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T014 [P] [US1] Write the E17 planted fixtures for its 31 planted cases (planted modified variant set; committed variant set for the run case) and tests/r6/e17/test_e17.cpp blocks 1-3, feeding the record step per unit (FR-017) (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T015 [P] [US1] Write the E29 planted fixtures for its 11 planted cases and tests/r6/e29/test_e29.cpp blocks 1-3 (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T016 [P] [US1] Write the E59 planted fixtures for its 8 planted cases and tests/r6/e59/test_e59.cpp blocks 1-3, plus the new MG-895 composite parity check on a pinned fixture pair (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T017 [P] [US1] Write the E43 planted fixtures for its 12 planted cases (planted validity-levels fixture for the void control; planted `context.mode` for of_record) and tests/r6/e43/test_e43.cpp blocks 1-3 (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T018 [US1] Add condition-10 blocks (block 5) to the six programs: one missing-required-key fixture per required key group (exit 5 naming key and file) and one missing-optional-key fixture per optional key (old default kept), per the spec annex (done: missing-required-key block (exit 5 entry.validation.missing_key))
- [x] T019 [US1] Add condition-5 blocks (block 6): one planted raise case per entry with the new record; log the old oracle's `analysis_error:<PythonType>` and mark the type name as the declared difference in specs/976-.../evidence/equivalence-notes.md (done: planted raise block; analysis_error type name is the declared difference)
- [x] T020 [US1] Move the dry runs into tests/r6/eNN/test_eNN_dry_run.cpp for E02, E06, E59, E43 (runner subprocess, old dry-run assertions copied exactly) and convert the E29 dry run under its existing name (done: E02, E06, E29, E59 and E43 dry runs in test_eNN_dry_run.cpp; E43 old lines 208-240 are rows E43D-01..07 of evidence/test_e43.assertion-map.md; research.r6_e43_dry_run keeps its name)

## Phase 4: User Story 2 - Recorded-input refusals (P1)

Independent test: block 4 of each program logs five refusals and one call-log difference.

- [x] T021 [P] [US2] Add block 4 (O10) to the six programs with the MG-975 kit variants unlisted, hash_mismatch, other_run_id, missing, no_manifest (exit 7, refusal code, attempt line, no result.json) and extra_call/reordered_call (call-log difference reported) (done: O10 block (unlisted, hash_mismatch, other_run_id, missing, no_manifest, call-log differences))

## Phase 5: User Story 3 - T3 exact assertions (P1)

Independent test: the maps of E17, E29, E59, E43 list every T3 assertion as kind `exact`.

- [x] T022 [US3] Fill the E17 map with the nine pinned behaviours and the condition-9 key check as `exact` rows (old lines 249-255, 330-340, 283/358-365/385-399, 368-380/436-438, 405-408, 413-433, 284/459-487, 500-506) in specs/976-.../evidence/assertion-map-e17.md (done: E17 exact rows in evidence/test_e17.assertion-map.md)
- [x] T023 [P] [US3] Fill the E29 (census, ties, AUC trace), E59 (controls byte-identical, composite from studio only, MG-895 parity) and E43 (level_set_mismatch, v1 paths, H never before unseal) `exact` rows in their maps (done: E29, E59, E43 exact rows in their maps)

## Phase 6: User Story 4 - Residual Python (P2)

Independent test: `governance.r7_residual_python` reports the six entries converted with zero sites in neither place.

- [x] T024 [P] [US4] Write tests/r6/e02/residual_e02.py (brief_order), tests/r6/e17/residual_e17.py (VARIANT_SET_SHA256 describe check), tests/r6/e29/residual_e29.py (corpus selection, CASES), tests/r6/e59/residual_e59.py (HEADLINE, corpus), tests/r6/e43/residual_e43.py (THRESHOLD, LEVELS describe checks) and tests/r6/e06/residual_e06.py only if a site needs it, from the MG-975 template; constants only through `mg_evidence entry describe` (done: no residual file needed (spec FR-012: a residual file is written only for a site that cannot be expressed in C++ or describe). Every baseline site of e06/e17/e29/e59/e43 (e02 has none) is an unneeded row in its assertion map naming the replacing mechanism; the E43 line 163 void control is now planted through twelve hand-chosen song names (E43-VOID, test_e43.cpp kVoidNames), so no gap remains; governance.r7_residual_python OK converted=34 pending=0 (evidence/residual-python.txt))
- [x] T025 [US4] Add block 7 (residual subprocess, `residual_eNN: OK` required) to each program and add every baseline and extra site with its disposition (residual or `unneeded: <mechanism>`) to the maps (done: every baseline and extra site has a row or a listed gap in its map)

## Phase 7: User Story 5 - Names, properties and verdicts (P1)

Independent test: props-compare OK; mutation run OK.

- [x] T026 [US5] Register the six programs in tests/r6/experiments.cmake with `mg_r7_converted_test()` (contracts/converted-tests.md allow-lists; `if(Python3_FOUND AND TARGET mg_evidence)`), keeping add_test/set_tests_properties text, PASS_REGULAR_EXPRESSION and TIMEOUT, adding FAIL_REGULAR_EXPRESSION `FAIL [A-Za-z0-9_.-]+:`; register the dry-run tests inside `if(TARGET midigenesis_ws)` (E06 also `TARGET midigenesis_ws_mcp`) and add their keys to tests/honesty-reasons.json (done: mg_r7_converted_test registrations; dry-run tests listed in honesty-reasons.json)
- [x] T027 [US5] Add block 8 (sha256 pin of scripts/experiments/frozen.json) to each program; confirm `freeze --check` OK and no diff in frozen.json, multiplicity_registry.json, tests/r6/e17/fixtures and the deviation-log registration rows (done: all six programs carry block 8 (the LF-form sha256 pin of scripts/experiments/frozen.json, equal to the current file); mg_evidence freeze check: frozen: OK; git diff cac9854ca..HEAD shows no change in frozen.json or any other FR-014 registration file, nor in src/include/tools (evidence/block8-check.txt))
- [x] T028 [US5] Write specs/976-.../evidence/mutation-cases.txt (every planted case plus one `<group>-inv-<n>` per assertion group) and run the MG-966 mutation driver on old and new; save the log as specs/976-.../evidence/mutation.log (`mutation run: OK`) (done: evidence/mutation-mutants.txt -> per entry test_eNN.mutation-cases.txt (concatenated in evidence/mutation-cases.txt): 43 cases, baselines, planted cases and one inversion per map group, every case agreeing old = new (E59's old side from its last revision 1b2de14e7); evidence/mutation.log ends 'mutation run: OK cases=43 entries=6'; map-lint with -DCASES reports only the calls groups of E17 and E43, the exclusions of amendments/002.md (recorded-call config not checked by mg_evidence; gap reported) (evidence/map-lint-cases.txt))
- [x] T029 [US5] Run `map-lint` on the six maps and `props-compare` against props-before.txt with props-allowed.txt; save outputs to specs/976-.../evidence/ (done: evidence/map-lint.txt, six maps OK with both new sources; evidence/props-after.txt on this branch and evidence/props-compare.txt from evidence/props-allowed-check.cmake: props-allowed: OK differences=21 allowed-lines=21)
- [x] T030 [US5] In the same commit as the proof, delete tests/r6/e02/test_e02.py, tests/r6/e06/test_e06.py, tests/r6/e17/test_e17.py, tests/r6/e29/test_e29.py, tests/r6/e59/test_e59.py and tests/r6/e43/test_e43.py (done: tests/r6/e02/test_e02.py and tests/r6/e06/test_e06.py deleted in the commit of the mutation proof (E59's was already removed on main); e17, e29 and e43 stay because their equivalence harnesses import them (T036, evidence/kept-old-files.md))

## Phase 8: Polish and cross-cutting

- [x] T031 Run `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`, `governance.r7_fixture_regeneration`, `governance.r7_residual_python` and the feature regex of SC-001 through the build token; confirm `git diff --stat main -- src include tools` is empty (FR-018) and that no committed file under tests/r6/e02, e06, e17, e29, e59, e43 contains the holdout path text (FR-004, `@HOLDOUT@` token only) (done: governance.r7_test_oracle_allowlist, r7_tests_no_holdout_names, r7_fixture_regeneration, r7_residual_python and temp_leak passed in the targeted run, and so did every feature program (research.r6_eNN and _dry_run); git diff --stat main -- src include tools is empty; no holdout path text and no user path in the branch's additions (evidence/targeted-tests.txt, evidence/block8-check.txt))
- [x] T032 Record per-entry time spent against FR-019 in specs/976-.../evidence/predecessors.md; if any entry exceeds its share so that the feature passes 3 h, split the remainder into MG-976b (rule 7) and report (done: evidence/predecessors.md (time note; no split))
- [x] T033 `git merge main`, full Release ctest through the build token, report per feature (done: git merge main (fcc9bc4e4) done; per the lead (owner rule 2026-12-07) targeted tests ran instead of the full ctest: 520 tests (research.r6_e*, research.r7_equiv_e*, governance.*, docs.*), -j 8 --timeout 900, through the test token. 7 failed (governance.r6_pin_manifest: block-8 pins unclassified; research.r7_equiv_e42/e47/e51 plus _failing_verdict: the M4 harness reads the old E42/E47/E51 tests); fixed in 737f94a7c and c2e5f1663; the rerun of all 7 passed. The full suite is the lead's batch gate (evidence/targeted-tests.txt))

## Dependencies

- Phase 1 -> Phase 2 -> US1 (T006-T011 before T012-T017; T018-T020 after T012-T017) -> US2, US3, US4 in parallel -> US5 (T026-T030 last; T030 only after T028 and T029 pass) -> Phase 8.
- T026, T027 and T030 land in one commit together with the proof of T028 and T029 (FR-013: the old harness is removed only in the change that adds its replacement with the proof); until then the new programs run beside the old registration only through the mutation driver.
- Entries are independent of each other: the [P] tasks of different entries touch disjoint folders.

## Parallel example

T006-T011 together (six fixture folders); then T012-T017 together (six programs); then T021, T023 and T024 together.

## Implementation strategy

MVP: E17 (largest, T3-heavy) end to end first (T008, T014, its blocks, map, mutation, delete), then the other five in
the same pattern; one map, one mutation run and one props comparison for the group at the end.

## Update 2026-12-08

T034-T036 follow the spec divergence note and the Session 2026-12-08 clarifications: planted run folders are built at
test time (T012-T017 build them with entry_run.h rather than committing captured run folders; real-shaped D fixtures stay
those already under tests/evidence/entries/*/real), residual files only for sites describe or a shaped input cannot
express (T024), and T030 deletes only old files no equivalence harness imports (T036 keeps the others).

## Phase 9: Convergence

- [x] T037 Convert old tests/r6/e43/test_e43.py line 163 (US1-4 void control) to a C++ check: plant the void-control values (they come from PyRandom in src/analysis/level_summary.cpp controlValue, so a planted validity-levels fixture cannot reach them) or declare the site as residual with its reason in evidence/test_e43.assertion-map.md per FR-005 (done: case "void" in tests/r6/e43/test_e43.cpp, check E43-VOID: twelve planted song names whose control.random draws respond; mutation e43_void-inv-1 fails it)
