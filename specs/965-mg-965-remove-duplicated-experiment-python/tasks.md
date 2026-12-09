# Tasks: Remove the duplicated experiment Python and add the script-size check (MG-965)

**Input**: specs/965-mg-965-remove-duplicated-experiment-python/ (spec.md, plan.md, research.md, data-model.md,
contracts/experiment-scripts-check.md, quickstart.md)
**Tests**: required by the spec (FR-005, FR-006): `governance.r7_experiment_scripts` and the enforce switch.

## Phase 1: Setup (gate and inventory)

- [x] T001 Confirm the proof gate for each row of plan.md's deletion map: owner feature merged, a passing row in docs/lab/engineering/rounds/round7/equivalence-report.md and a path-map row; MG-905 re-binding done and `governance.r6_stats_parity` covering every method id in scripts/experiments/validated_methods.json; record the outcome per row (delete or exemption) and the pre-removal revision in docs/lab/engineering/rounds/round7/equivalence/removal.md (FR-004, FR-007)
- [x] T002 Record the sha256 of every FR-011 protected file and of E48's `load_stored` source, corpus.py and stored_subset in docs/lab/engineering/rounds/round7/equivalence/removal.md before any edit (FR-011)

## Phase 2: Foundational (the check)

- [x] T003 [P] Write tests/governance/r7/experiment_scripts_exemptions.txt with lines `<file>|<name or *>|<reason>|<owner MG id>` (reason non-empty): E48 `load_stored` (research row: stays Python, unchanged by hash), e26/analysis.py `subprocess` unless MG-948 removed it, every entry whose size or `realise` variant is kept by T001 (FR-005, Edge Cases)
- [x] T004 [P] Add planted copies tests/governance/r7/experiment_scripts/planted_long.py.txt (121 lines), planted_imports_stats.py.txt (`import stats`) and planted_mde_at.py.txt (`def mde_at`) with no holdout path text (FR-005, SC-006)
- [x] T005 Write tests/governance/r7/experiment_scripts_test.cmake per contracts/experiment-scripts-check.md: physical line count 50..120 inclusive per scripts/experiments/e*/analysis.py; no import of smf, stats, validity, subprocess; no `def clean|mde_at|one_sided|write`; no `.mid` byte writing; studio work only through the runner context or the generated client; exemption rows honoured; each planted copy must give its FAIL internally; print `FAIL <file>: <rule> (<detail>)` per violation and `r7_experiment_scripts: OK (<n> scripts, <m> exemptions)` only on a clean pass; no Python, git or network (FR-005, FR-014)
- [x] T006 Register `governance.r7_experiment_scripts` in tests/governance/CMakeLists.txt through the r7 foreach (PASS `r7_experiment_scripts: OK`, FAIL `(^|\n)FAIL `), no target dependency (FR-005, FR-014)

## Phase 3: User Story 1 - Each piece of logic in one place (P1)

**Goal**: the duplicated Python is gone and the checks enforce it.
**Independent test**: `governance.r7_experiment_scripts` and `governance.r7_thin_wrappers` (enforce) pass and fail on planted copies.

- [X] T007 [US1] Delete scripts/experiments/smf.py and convert its importers (tests/r6/e02/test_e02.py, tests/r6/e59/test_e59.py, tests/r6/e64/test_e64.py, any remaining analysis.py) to `studio smf` or the oracle export in the same commit (FR-001, FR-010) (open: parked, lead decision: test_e02.py and test_e64.py are the kept OLD_HARNESS old side of the pending MG-976..978 mutation runs and test_e02_entry.py (research.r7_equiv_e02) imports smf; removal.md 'Why T007-T009 stay parked') (closed 2026-12-08, moved: MG-965 amendment 001 moves the smf.py removal to the post-runs Round 8 feature, queued as post-experiments sweep item 6 in docs/lab/engineering/rounds/post-experiments-sweep.md; smf.py stays a named residual, no byte changed before MG-769)
- [X] T008 [US1] Delete the moved sections of scripts/experiments/validity.py (theory fixtures, version 2, check/manifest/definitions, critique set, MG-713 paraphrases, MG-716 helpers) keeping thin forwards under the same command names; convert tests/r6/e41, e43, e44 test files and tests/r6/metamorphic/plan_path/robustness_cli.cmake users as needed (FR-002, FR-010) (open: parked: eight registered governance.r6_theory_*/critique/paraphrase/robustness tests run validity.py and the e41/e43/e44 old harnesses are kept for the mutation runs; named residual in thin_wrappers_retained.txt) (closed 2026-12-08, moved: MG-965 amendment 001 moves the validity.py section removal to the post-runs Round 8 feature, post-experiments sweep item 6; validity.py stays a named residual in tests/governance/r7/thin_wrappers_retained.txt)
- [x] T009 [US1] Delete the moved code of scripts/experiments/freeze.py (parser, check, write, registry) keeping RUNNER_VERSION, CONFIGURATIONS, EXPERIMENTS, RULES byte-identical in value and a thin `main` forwarding to `mg_evidence freeze`; convert importers that call `check`/`write` (tests/r6/runner/*, tests/r6/stats/*, tests/r6/paper/claims/claims_common.py, tests/r6/pipeline/orchestrator/pipeline_plant.py) (FR-002, FR-010) (open: parked, lead decision: freeze.py is an FR-011 protected file (T015 hash) and the subprocess script of the MG-972 runner harness; named residual) (closed: not applicable under FR-011, owner option A, amendment 002; removal moves to the post-runs Round 8 feature)
- [x] T010 [US1] Leave scripts/experiments/corpus.py byte-identical (E48 pin) and list it in tests/governance/r7/thin_wrappers_retained.txt; move only the in-repo callers of census, read and taxonomy that are not tests of corpus.py itself (analysis.py uses left after the waves) to `studio corpus`; tests/r6/corpus/* stay unchanged (FR-002, FR-010, FR-011)
- [x] T011 [US1] Remove the duplicated `clean` (e02, e43, e44, e47, e51, e52), `mde_at` (e02, e03, e43), `one_sided` (e02, e43) and `write` (e02, e43, e48, e63) copies from scripts/experiments/eNN/analysis.py in favour of the MG-909 helpers; remove each `realise` body (e01, e03, e17, e44, e58, e59, e63, e65) only where T001 found identical output (FR-003) (done: no clean, mde_at, one_sided or write copy is left in scripts/experiments/eNN/analysis.py (the migration waves removed them; e15 and e48 `def write` are named exemptions in experiment_scripts_exemptions.txt); the `realise` bodies left (e01, e02, e17, e58, e59, e63) stay, since no per-entry log shows identical output (FR-003); e03, e44, e65 have none left)
- [x] T012 [US1] Switch tests/governance/r7/thin_wrappers_test.cmake default MODE to `enforce`; add stats.py ("parity oracle, owner Q1 option A"), corpus.py, the freeze constants and the validity thin forwards to tests/governance/r7/thin_wrappers_retained.txt; the planted wrapper copy must fail (FR-006) (done: thin_wrappers_test.cmake default MODE and the registration in tests/governance/CMakeLists.txt are `enforce`; stats.py carries the reason "parity oracle, owner Q1 option A", corpus.py stays retained; freeze.py, validity.py, run_experiment.py and the whole of studio.py are named residuals (FR-007) while T007-T009 are parked; the planted wrapper is caught; `r7_thin_wrappers: OK (enforce, 0 sites)`)

## Phase 4: User Story 2 - Same results after removal (P1)

**Goal**: every entry test and the parity test pass.
**Independent test**: `^(research\.r7_equiv_|research\.r6_e)` and `governance.r6_stats_parity`.

- [X] T013 [US2] Fill docs/lab/engineering/rounds/round7/equivalence/removal.md with every old silent default (`.get(..., d)`, `(x or {})`) of the deleted Python with its class and the replacing C++ file:line, and the raise map (each raise to the replacing command's record and exit code) (FR-008, FR-009) (open: MG-965 has deleted no Python yet, so there is no silent default or raise to map; follows T007-T009) (closed 2026-12-08, moved: MG-965 amendment 001, the map follows T007-T009, which moved to the post-runs Round 8 feature, post-experiments sweep item 6; MG-965 deleted no Python, so there is no silent default or raise to map, recorded in removal.md)
- [x] T014 [US2] Run through the build token `research.r7_equiv_*`, `research.r6_e*`, `governance.r6_stats_parity` and theory_reference's own test; fix any conversion until all pass without weakening an assertion (SC-001, SC-004) (done: targeted run at 15e26532e through the test token: all 64 research.r7_equiv_* (e17 after main's aba8117d6 fix) and governance.r6_stats_parity pass; MG-965 touched no research.r6_eNN test, so none was rerun; no assertion changed)

## Phase 5: User Story 3 - Registration and pins intact (P1)

**Goal**: 0 bytes change in the protected files.
**Independent test**: hashes of T002 match; `mg_evidence freeze check` passes.

- [x] T015 [US3] Recompute the T002 hashes and run `mg_evidence freeze check`; record both in removal.md; any difference is reverted before merge (FR-011, FR-012, SC-005) (done: all T002 hashes equal except docs/lab/paper/deviations.md, changed on main by eb617db13 (research), 0 bytes changed by MG-965; load_stored hash equal; `mg_evidence freeze check`: frozen: OK; recorded in removal.md)

## Phase 6: Polish

- [x] T016 Rewrite the layout section of scripts/experiments/README.md: what stays Python and why (step scripts, thin wrappers, stats.py oracle, theory_reference, citations.py, named residuals) and where each moved piece lives (FR-015)
- [x] T017 Run `ctest -R "^(governance\.r7_experiment_scripts|governance\.r6_stats_parity|governance\.r7_thin_wrappers)$"` and the full Release ctest after the final `git merge main`, through the build token (SC-002, SC-003, SC-006) (done: governance.r7_experiment_scripts, governance.r6_stats_parity and governance.r7_thin_wrappers (enforce) pass after the final `git merge main`; of 346 ^(governance|docs)\. tests 342 pass, 2 skip (local evidence) and governance.r7_residual_python and governance.r6_pin_manifest fail on main's MG-976..982 recorded files, which this branch does not touch; open: full Release ctest: batch gate)

## Dependencies

T001-T002 before any deletion. T003-T006 before T007. T007-T012 in any order per module (each its own commit). US2 and
US3 after US1. T016-T017 last.

## Parallel examples

T003 and T004 touch different files. T007-T010 touch different modules and their importers.

## Implementation strategy

MVP is the check plus the helper-copy removal (T003-T006, T011); module deletions follow as each proof is confirmed.

## Implementation notes (2026-12-08, feat/mg-963-965-wrappers)

- T001, T002: removal.md (owners all pass in the ledger, report in-progress with the removal gate open; protected file
  hashes at 89c029fc1). T003-T006: governance.r7_experiment_scripts; only four scripts hit a rule today (e15 and e48
  `def write`, e51 and e52 `import validity`), each a named exemption. T010: corpus.py row in thin_wrappers_retained.txt.
  T016: README layout section.
- Open (lead decisions, reversible): T007, T008 and T011 convert importers in tests/r6/eNN, the slot-5 entry agent's
  area, so they wait for that group or a hand-over; T009 is parked because freeze.py is left byte-identical by the
  MG-963/964 registration diff and its check/write importers include tests/r6/eNN files; T012 (enforce mode) waits on
  T007-T009 and on moving evidence.py's `import hashlib`/`import zipfile` lines into its kept region (they are hash and
  zip sites outside it); T013-T015 follow the deletions; T014 and T017 are the batch gate's.

## Phase 7: Convergence

- [x] T018 Narrow the whole-file residuals of tests/governance/r7/thin_wrappers_retained.txt (studio.py back to the generated client region once sha256, canonical, ZERO, emit and the replay alias move; run_experiment.py once its logic sites move to mg_evidence run) so enforce mode guards them again per FR-006 (partial) (closed: moved to the post-runs Round 8 feature, owner option A, amendment 003; studio.py and run_experiment.py stay named whole-file residuals)
- [X] T019 Confirm from the batch gate log that `governance.r6_stats_parity` covers every method id of scripts/experiments/validated_methods.json and record it in docs/lab/engineering/rounds/round7/equivalence/removal.md per FR-004 (partial) (done 2026-12-08: gate 20261209T010437Z test-release.log line 273 `governance.r6_stats_parity` Passed; its coverage check fails on any uncovered validated id, so 20/20 ids covered; recorded in removal.md)
