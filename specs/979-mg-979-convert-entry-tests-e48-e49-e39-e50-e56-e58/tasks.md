# Tasks: Convert the in-process entry tests e48, e49, e39, e50, e56 and e58 to fixture-fed CTest tests

**Input**: Design documents from `specs/979-mg-979-convert-entry-tests-e48-e49-e39-e50-e56-e58/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md
**When implementable**: M1 (MG-930..934), M4 (MG-940) and M5 (MG-942, MG-943, MG-944) merged with their entry commands and
equivalence reports; HA (MG-966..969), HB (MG-970..973), HC (MG-974..975) merged; chores C29 item 3 and C35 on main for
E39. Implement does not start before then (pipelined Spec Kit).
**Tests**: this feature is a test conversion; every task produces or proves a test.

## Phase 1: Setup

- [x] T001 Merge main into the group branch and confirm the predecessors' artifacts exist: `mg_evidence entry describe --entry E48|E49|E39|E50|E56|E58`, `entry step --entry E48 --step stage1`, `entry analyze` with `--stage`/`--root`/`--code`, the MG-942 R8 test-mode throw hook, tests/harness/ (mg_test_harness, mutation_driver.cmake), tests/r6/r7/recorded-fixtures.json, the MG-975 kit helper, tests/r6/r7/residual_template.py, C29 item 3 and C35; record their commits in specs/979-mg-979-convert-entry-tests-e48-e49-e39-e50-e56-e58/evidence/predecessors.md (if C29 item 3 or C35 is absent, move E39 to MG-979b and continue with the other five) (done: evidence/predecessors.md; main 630d83e43 merged)
- [x] T002 Re-verify every "HD" citation and locate every "to cite" emitter line in the spec annex at the merge-base (E48 critique keys, E50 diagnostic census and validate keys, E56 refinement inner keys, E58 metrics values, E39 raw_tables manifest writer); write them to specs/979-.../amendments/001.md (never edit spec.md after its gate); record the E49 SEED0/registered-list overlap and the E50 McNemar no-overflow finding in specs/979-.../evidence/equivalence-notes.md (done 2026-12-08: amendments/001.md (40 annex rows: 17 confirmed, 8 corrected, 15 located); evidence/equivalence-notes.md (E49 SEED0 overlap, fixed by the D16 remedy of amendments/002.md; E50 McNemar: no overflow for any natural n); evidence/residual-census.md)
- [x] T003 Take the T2 property snapshot of main with `props-snapshot` (REGEX `^research\.r6_e(48|49|39|50|56|58)`) into specs/979-.../evidence/props-before.txt and write specs/979-.../evidence/props-allowed.txt (FAIL_REGULAR_EXPRESSION addition, the five new `_dry_run` names, the command change; FR-016) (done 2026-12-08: evidence/props-before.txt from main 7a6d2e0c6 configured in a clean worktree, the revision before the conversion merge 76f6a20f9; evidence/props-allowed.txt)

## Phase 2: Foundational (blocking all stories)

- [ ] T004 Record the old verdicts: run each old test_eNN.py on the merged tree and save the case-level log to specs/979-.../evidence/old-baseline.log; export the old oracle with `mg_evidence equiv export --old-rev` (E39 at a revision that includes the C29 and C35 Python changes) (open: runs in the post-merge combined gate round, owner 2026-12-08; prepared: evidence/old-verdicts.cmake; a run on the slot build before the owner's direction is in evidence/old-baseline.log, 6 of 6 pass with their OK lines; oracle exports: the evidence.r7_oracle_* setup tests)
- [x] T005 Write the old assertion inventory per file (MG-966 counting rule) as the skeleton of specs/979-.../evidence/assertion-map-eNN.md (E48 23, E49 33, E39 25, E50 30, E56 27, E58 25) (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)

## Phase 3: User Story 1 - Fixture-fed tests (P1) MVP

Independent test: `ctest -R "^research\.r6_e(48|49|39|50|56|58)$"` prints each OK line.

- [x] T006 [P] [US1] Capture the E48 real-shaped fixtures (catalog, critique check, critique run, critique consistency) on D inputs, append rows to tests/r6/r7/recorded-fixtures.json and list them in tests/r6/e48/fixtures/manifest.json ("every file in fixtures/ is listed; every P file names its base real-shaped fixture; no I file is an outcome") (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T007 [P] [US1] Same for E49 in tests/r6/e49/fixtures/ (catalog, mgl fuzz grammar/uniform/bytes, mgl roundtrip), each fuzz row with a `capture_seed` that "MUST NOT be in tests/fixtures/r6/manifest.json run_seeds (20261203..20261212)" (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T008 [P] [US1] Same for E39 in tests/r6/e39/fixtures/ (raw tables written by converted entries on D inputs as I rows); register tests/r6/e39/controls/robust.json and fragile.json unchanged as D rows (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T009 [P] [US1] Same for E50 in tests/r6/e50/fixtures/ (catalog, diagnostics --list, --explain, mgl validate, mgl repair) (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T010 [P] [US1] Same for E56 in tests/r6/e56/fixtures/ (snapshot --out, adherence --brief, critique-loop, recorded-corpus cells as I) (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T011 [P] [US1] Same for E58 in tests/r6/e58/fixtures/ (snapshot, metrics, adherence, recorded-corpus cells as I) (done: real-shaped inputs in tests/r6/eNN/recorded (cases + blobs, sha256 per file))
- [x] T012 [P] [US1] Write the E48 planted fixtures for its 9 planted cases and tests/r6/e48/test_e48.cpp check blocks 1-3, running `entry step --step stage1` then analyze (FR-017) (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T013 [P] [US1] Write the E49 planted fixtures for its 15 planted cases and tests/r6/e49/test_e49.cpp blocks 1-3 (block 1 refuses a registered capture seed); steps.json carries `seed_documents` (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T014 [P] [US1] Write the E39 planted fixtures for its 6 planted scenarios (main root with 11 primaries and 2 controls, swap, empty registry, raw_tables declared/none/listed) and tests/r6/e39/test_e39.cpp blocks 1-3 plus block 9, the runner block (runner subprocess on a planted root, no studio binary; old dry-run assertions) (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T015 [P] [US1] Write the E50 planted fixtures for its 10 planted cases (run without the raw table for the C13 scenario) and tests/r6/e50/test_e50.cpp blocks 1-3, feeding seed, reachable and full stages per code in step order (FR-017) (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T016 [P] [US1] Write the E56 planted fixtures for its 6 planted cases and tests/r6/e56/test_e56.cpp blocks 1-3 (plan and full stages) (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T017 [P] [US1] Write the E58 planted fixtures for its 6 planted cases (the variance_split drift cases as planted cells) and tests/r6/e58/test_e58.cpp blocks 1-3 (plan and full stages) (done: program blocks 1-3 written; single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T018 [US1] (FR-006) Add condition-10 blocks (block 5) to the six programs: one missing-required-key fixture per required key group (exit 5 naming key and file) and one missing-optional-key fixture per optional key (old default kept: E48 error.code, fact_id, finding bar/bars; E49 branch-only counts; E39 optional result and manifest keys; E50 stage, explain entry, fixes, reply_sha256; E56 shares_plan_with; E58 requests/repairs); add the annex describe checks (module constants the old tests read, compared from `entry describe` output with hand-written constants; FR-009) (done: missing-required-key block (Entry::missingKey, exit 5))
- [x] T019 [US1] (FR-007) Add condition-5 blocks (block 6): one planted raise case per entry (E48 consistency without totals, E49 roundtrip property without outcome, E39 control without frozen_estimate, E50 edit without end, E56 refinement without final, E58 cell without midi_sha256); log the old oracle's `analysis_error:<PythonType>` and mark the type name as the declared difference in specs/979-.../evidence/equivalence-notes.md (done: planted raise block (non-finite stop record))
- [x] T020 [US1] Move the dry runs into tests/r6/eNN/test_eNN_dry_run.cpp for E48, E49, E50, E56 and E58 (runner subprocess, old dry-run assertions copied exactly, bounds through `--test-overrides` with overridable constants; E58 through a one-seed runner seed list) (done: test_eNN_dry_run.cpp per entry with a dry run)

## Phase 4: User Story 2 - Recorded-input refusals (P1)

Independent test: block 4 of each program logs five refusals and one call-log difference.

- [x] T021 [P] [US2] (FR-002, SC-004) Add block 4 (O10) to the six programs with the MG-975 kit variants unlisted, hash_mismatch, other_run_id, missing, no_manifest (exit 7, refusal code, attempt line, no result.json) and extra_call/reordered_call (call-log difference reported) (done: O10 block (Entry::o10))

## Phase 5: User Story 3 - T3 and ruling assertions (P1)

Independent test: the maps list every T3 and ruling assertion as kind `exact`.

- [x] T022 [US3] Add the E39 T3 and ruling checks to tests/r6/e39/test_e39.cpp: raw.json with its sha in raw_tables (old 124-127), missing raw table gives mixed (old 126, 137-141), controls (old 118-121, 170-172), the 216 rule (old 105-109, 124-125, 131-132), the new 512-sampling and 8-of-17 coverage checks, zero_differences 3 on a planted table (C29 item 3), E32 with reason mixed and without reason not_run (C35), and the registered-mode override refusal plus the test-mode `overrides` block in result.json and the manifest (done: checks in the programs; exact rows in the maps)
- [x] T023 [P] [US3] Add the E50 M5 checks to tests/r6/e50/test_e50.cpp: the planted raising statistic (oracle-error record; old side OverflowError), registered-mode override refused (exit 7 `entry.refused.overrides_registered`, also for input seeds), test-mode override recorded in result.json and the run manifest (done: checks in the programs; exact rows in the maps)
- [x] T024 [P] [US3] Add the E49 n=300 reduced case (override file TARGET 300, MAX_CASES_PER_CALL 100; 2 dev documents plus 1 under the Round 5 path) to tests/r6/e49/test_e49.cpp and the registered-mode override refusals for E56 and E58 to their programs (done: checks in the programs; exact rows in the maps)
- [x] T025 [US3] (FR-011, SC-002) Fill the `exact` rows of the T3 and ruling checks in specs/979-.../evidence/assertion-map-e39.md, -e50.md, -e49.md, -e48.md, -e56.md and -e58.md (done: checks in the programs; exact rows in the maps)

## Phase 6: User Story 4 - Residual Python (P2)

Independent test: `governance.r7_residual_python` reports the six entries converted with zero sites in neither place.

- [ ] T026 [P] [US4] (FR-012) Write tests/r6/e48/residual_e48.py from the MG-975 template: the sha256 pin of the retained load_stored source, stored_facts, item_text and the stored-arm stand-in; constants only through `mg_evidence entry describe`; add block 7 (`residual_e48: OK` required) to test_e48.cpp and the residual-Python list with reasons to specs/979-.../evidence/equivalence-notes.md (open: lead decision; no residual_e48.py: stored_facts, item_text and the stored arm moved to C++ in MG-940 and the retained load_stored is pinned by source sha256 in C++ (E48-LS1); evidence/residual-census.md lists this and the other per-site findings (E48 FACT_MAP/STORED_DIR describe checks, E39 166-167 and the raw_tables/result_p extras, E50 TAXONOMY and raw-table rows, E56 key_met/brief_targets rows) for the lead)
- [x] T027 [US4] Add every baseline and extra site (E48 3, E49 2, E39 1 at main line 110, E50 1, E58 1, E56 0, plus the annex extras) with its disposition to the six maps (done: every site has a row in its map)

## Phase 7: User Story 5 - Names, properties and verdicts (P1)

Independent test: props-compare OK; mutation run OK.

- [x] T028 [US5] (FR-008, FR-009, FR-010, FR-015) Register the six programs in tests/r6/experiments.cmake with `mg_r7_converted_test()` (contracts/converted-tests.md allow-lists; `if(Python3_FOUND AND TARGET mg_evidence)`), keeping names, LABELS, PASS_REGULAR_EXPRESSION and TIMEOUT (E39 1800, E50 1800, E56 900, E48/E49/E58 600), adding FAIL_REGULAR_EXPRESSION `FAIL [A-Za-z0-9_.-]+:`; register the five dry-run tests inside `if(TARGET midigenesis_ws)` with the contract timeouts and add their keys to tests/honesty-reasons.json (done: mg_r7_converted_test registrations in tests/r6/experiments.cmake)
- [ ] T029 [US5] Add block 8 (sha256 pin of scripts/experiments/frozen.json) to each program; confirm `freeze --check` OK and no diff in the FR-014 files (frozen.json, multiplicity_registry.json, validated_methods.json, tests/r6/e39/controls/, tests/r6/e48/stored-fact-map.json, tests/fixtures/r6/manifest.json, tests/r6/mgl/taxonomy/taxonomy.json) and the deviation-log registration rows (open: runs in the post-merge combined gate round, owner 2026-12-08; prepared: evidence/freeze.txt, the registration files' diffs against cac9854ca are empty; freeze --check is the gate's)
- [ ] T030 [US5] (FR-008 planted failing cases, FR-013, SC-003) Write specs/979-.../evidence/mutation-cases.txt (every planted case and ruling plant plus one `<group>-inv-<n>` per assertion group) and run the MG-966 mutation driver on old and new; save the log as specs/979-.../evidence/mutation.log (`mutation run: OK`) (open: runs in the post-merge combined gate round, owner 2026-12-08; prepared: evidence/test_eNN.mutations.txt for all six (67 cases), evidence/mutation-cases.txt (coverage, cases not expressible) and evidence/mutation-run.cmake; earlier old+new logs of e48, e39, e50 (7 cases each) are superseded by that run)
- [x] T031 [US5] Run `map-lint` on the six maps and `props-compare` against props-before.txt with props-allowed.txt; save outputs to specs/979-.../evidence/ (done 2026-12-08: evidence/map-lint.txt, six maps OK; evidence/props-compare.log, only the declared FAIL_REGULAR_EXPRESSION and the five added dry-run names differ; evidence/map-coverage.md)
- [ ] T032 [US5] In the same commit as the proof, delete tests/r6/e48/test_e48.py, tests/r6/e49/test_e49.py, tests/r6/e39/test_e39.py, tests/r6/e50/test_e50.py, tests/r6/e56/test_e56.py and tests/r6/e58/test_e58.py (open: after the gate round's mutation run (T030) and the lead's T026 decision; evidence/kept-old-files.md)

## Phase 8: Polish and cross-cutting

- [ ] T033 Run `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`, `governance.r7_fixture_regeneration`, `governance.r7_residual_python` and the feature regex of SC-001 through the build token; confirm `git diff --stat main -- src include tools` is empty (FR-018), that no committed file under tests/r6/e48, e49, e39, e50, e56, e58 contains the holdout path text (FR-004), and that no E49 capture seed is in run_seeds (SC-006) (open: runs in the post-merge combined gate round, owner 2026-12-08; file parts done: evidence/freeze.txt (src/include/tools diff is only the D16 constant, amendments/002.md), evidence/no-peek.txt (no holdout text in converted files, no I-class fixture), no capture seed on run_seeds (equivalence-notes.md))
- [x] T034 Record per-entry time spent against FR-019 in specs/979-.../evidence/predecessors.md; if the feature passes 3 h, split the remainder into MG-979b (E39 first, rule 7) and report (done: evidence/predecessors.md (time note; no split))
- [ ] T035 `git merge main`, full Release ctest through the build token, report per feature (open: runs in the post-merge combined gate round, owner 2026-12-08; the branch merges main once at the end)

## Dependencies

- Phase 1 -> Phase 2 -> US1 (T006-T011 before T012-T017; T018-T020 after T012-T017) -> US2, US3, US4 in parallel -> US5 (T028-T032 last; T032 only after T030 and T031 pass) -> Phase 8.
- T028, T029 and T032 land in one commit together with the proof of T030 and T031 (FR-013).
- Entries are independent: the [P] tasks of different entries touch disjoint folders. E48 and E49 wait on M4; E39, E50, E56, E58 on M5 (E39 also on C29 item 3 and C35).

## Parallel example

T006-T011 together (six fixture folders); then T012-T017 together (six programs); then T021, T023, T024 and T026 together.

## Implementation strategy

MVP: E56 (converts whole, no residual) end to end first, then E58, E48 and E49, then E50 and E39 (rulings, runner block);
one map set, one mutation run and one props comparison for the group at the end.

## Phase 9: Convergence

- [x] T036 Add the fake-studio stub rows (`def check(self, *a)`, e56 old 107 and e58 old 81, kind equivalent, fake studio removed) to evidence/test_e56.assertion-map.md and test_e58.assertion-map.md with their retired ids in the programs, so the rows equal the MG-966 site count (evidence/map-coverage.md) per SC-002 (partial) (done 2026-12-08: rows old 107 -> E56-107 and old 81 -> E58-081 added, headers 27 and 25, the ids already in kRetired of test_e56.cpp and test_e58.cpp; lead decision 2026-12-08 (reversible): the stub is mapped as a retired site like E48-045, no real assertion count changes; map-lint re-runs in the post-merge combined gate round)
- [x] T037 Add `entry describe` checks for E48 FACT_MAP and STORED_DIR (hand-written constants) or state in the map why they are not checked per FR-009 (partial; evidence/residual-census.md item 3) (done 2026-12-08: E48-D01 FACT_MAP and E48-D02 STORED_DIR in settingsBlock of tests/r6/e48/test_e48.cpp, from `entry describe`, compared with the hand-written paths of the old analysis text at 92e93de18 lines 20-21; named in the map's new-checks list and an annex-extras line; lead decision 2026-12-08 (reversible): new ids without an old site, no table row, since old 134-135 are reads, not assertion sites; compiled and run in the post-merge combined gate round)
- [x] T038 Add the missing `site <line>: <name> unneeded: <reason>` rows: E39 166-167 (`mod.declaration`, `mod.zero_differences`, C29), the E39 Run.raw_tables and freeze.result_p_problems extras, E50 `EP.raw_table_checks` and TAXONOMY, E56 key_met/brief_targets (naming core.r7_lab_attributes for the false/null cases) per SC-005 (partial; evidence/residual-census.md items 4-8) (done 2026-12-08: rows in test_e39/e50/e56 assertion maps; E50 TAXONOMY describe check left for the lead, no build in this sweep)
- [x] T039 Capture one real-shaped E49 fixture on an S input (fuzz seed off every registered list, SEED_SHIFT 10000000) with a `capture_seed` row and its regeneration row in tests/r6/r7/recorded-fixtures.json per FR-003 and checklist condition 9 (missing; equivalence-notes.md E49 section; needs the real studio, post-merge round) (done 2026-12-08: tests/r6/e49/fixtures/recorded/real-1/call-0001.json, `studio mgl fuzz --mode grammar --cases 10 --seed 30261203 --json` from the slot Release build copied to a scratch folder, class S, capture_seed 30261203 in tests/r6/e49/fixtures/MANIFEST.json, regeneration row e49-fuzz-grammar-30261203 in the new tests/r6/r7/recorded-fixtures.json; lead decision 2026-12-08 (reversible): grammar mode as the S input (it reads no document), the fixture kept outside the class-P recorded/manifest.json so E49-S01 is unchanged; pins-manifest rows and the other call kinds follow in the post-merge combined gate round)
- [ ] T040 Express or declare the planted cases the mutation run cannot reach (E48 import ban, E39 raw_tables none and listed, the new-only ruling plants of E49, E50, E56, E58) in evidence/mutation-cases.txt with the reason and, where possible, a new-side alias or override per SC-003 (partial)
- [x] T041 Record in evidence/equivalence-notes.md the declared condition-10 difference for E50 pointer edits without start/end/replacement (fixits.cpp:479: new exit 5, old KeyError) and for E39 raw `failure_value` (read but never written) per FR-006 (partial; amendments/001.md) (done 2026-12-08: evidence/equivalence-notes.md section 'Declared condition-10 differences')
