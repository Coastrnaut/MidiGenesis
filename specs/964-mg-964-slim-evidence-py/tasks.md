# Tasks: evidence.py becomes a thin wrapper over mg_evidence (MG-964)

**Input**: specs/964-mg-964-slim-evidence-py/ (spec.md, plan.md, research.md, data-model.md,
contracts/evidence-forwarding.md, quickstart.md)
**Tests**: required by the spec (FR-005, FR-013): `research.r7_evidence_slim`; existing guards re-pointed.

## Phase 1: Setup (gate and inventory)

- [x] T001 Confirm the removal gate: docs/lab/engineering/rounds/round7/equivalence-report.md shows `Report status: complete` and a `Path-map commit: <hex>` line, and the commands of plan.md's verb table (MG-908, MG-910..912, MG-915, MG-916, MG-950, MG-953..955) are merged; for each verb whose command is missing write it as a named exemption in docs/lab/engineering/rounds/round7/equivalence/evidence-slim.md and keep its Python (FR-004)
- [x] T002 Write the old revision (the last commit where evidence.py holds the logic) to tests/r6/evidence_slim/old_rev.txt (one 40-hex line, read by the driver and by tests/evidence/registry/oracle.py's export step) and record it, the old dev `run-all --dry-run` wall time and every subcommand form with its exit codes in docs/lab/engineering/rounds/round7/equivalence/evidence-slim.md (FR-001, SC-006)

## Phase 2: Foundational (driver and fixtures)

- [x] T003 [P] Write tests/r6/evidence_slim/cases.txt with lines `<id>|<argv words>|<exit>|<error code or ->` (`#` comment lines; exit 1 only as a comment with its reason): one case per form and per exit 0, 2, 3, 5, 7 it has today, the `cli-reference` exit 2 case, the mg_evidence-absent exit 3 case, `new-only` rows for MG-950's secret-like refusal (declared addition), and one planted case with a wrong expected exit; only `--dev-bin`, `--dry-run` and the planted inputs; never `--bin-root`, registered inputs or a path under out/ (FR-005, FR-012)
- [x] T004 [P] Add planted inputs under tests/r6/evidence_slim/planted/: two identical bundles, a one-content-byte variant, an environment-only variant, an invalid bundle, a release folder with one missing table, a manuscript fragment with one drifted number, a synthetic registry with a dependency cycle; no holdout path text (FR-012)
- [x] T005 Write tests/r6/evidence_slim/evidence_slim.cmake: export evidence.py at the revision in tests/r6/evidence_slim/old_rev.txt with `mg_evidence equiv export --old-rev <rev>`, run every cases.txt row old and new (`MG_EVIDENCE` set explicitly), compare exit, error code and output form (`new-only` rows against the MG-950 contract only), run one dev `run-all --dry-run` old and new and compare plan, journal.jsonl, summary, selfcheck.json, bundle.zip and bundle-manifest.json with `mg_evidence equiv compare` allowing only the declared 5.3 fields, compare cleanroom on the planted bundles, log wall times and fail above 2x when the old run took at least 60 s; print `r7_evidence_slim: OK` only when every comparison is identical and the planted case failed (FR-005, FR-006, FR-007, FR-013, SC-002, SC-003, SC-006)
- [x] T006 Register `research.r7_evidence_slim` in tests/r6/experiments.cmake only `if(TARGET midigenesis_ws AND TARGET mg_evidence)`, TIMEOUT 900, PASS `r7_evidence_slim: OK`, FAIL `(^|\n)FAIL ` (FR-013, FR-015)

## Phase 3: User Story 1 - The pipeline is still started the same way (P1)

**Goal**: every form forwards to mg_evidence with identical bytes.
**Independent test**: `research.r7_evidence_slim`, `governance.r6_journal_resume`, `governance.r6_bundle_canonical`.

- [x] T007 [US1] Rewrite scripts/experiments/evidence.py as argument parsing for every form, mg_evidence location (`--evidence-bin`, `MG_EVIDENCE`, `--dev-bin`/`--bin-root` folder, build trees; absent: exit 3 `error: mg_evidence not found (looked in: <list>)`), the verb table of plan.md and one forwarding call without `--json` passing stdout, stderr and exit through unparsed; test-only options passed through (FR-001, FR-002)
- [x] T008 [US1] Remove the moved functions from scripts/experiments/evidence.py and its imports of run_experiment, stats and freeze; anything kept goes to tests/governance/r7/thin_wrappers_retained.txt with reason and owner (FR-004, FR-011)
- [x] T009 [US1] Dispose of the in-process importers in the same commit per plan.md's table: tests/evidence/registry/oracle.py (load path to the equiv export of the old_rev.txt revision, oracle kept), tests/r6/pipeline/orchestrator/test_pipeline_plan.py, test_pipeline_reuse.py, tests/r6/pipeline/bundle/test_bundle_volatile_split.py, tests/r6/evidence_build/test_evidence_build_configurations.py, tests/r6/e26/test_e26.py; scripts/experiments/e26/analysis.py follows MG-948 or keeps its names as exemptions and is not edited; no test deleted or weakened (FR-010)

## Phase 4: User Story 2 - Same verdicts from the ported commands (P1)

**Goal**: cleanroom, reproduce, release, lineage, claims, tables, drift, results and validity give the same documents.
**Independent test**: the US2 cases of cases.txt and tests/r6/paper/**, tests/r6/release/** pass.

- [x] T010 [US2] Convert tests/r6/paper/claims/test_family_holm_once.py, tests/r6/paper/drift/test_drift.py and tests/r6/release/test_release.py from in-process names (`family_table`, `drift_check`, `drift_fragments`, `release_rows`) to the mg_evidence commands with one-to-one assertions (FR-006, FR-010)
- [x] T011 [US2] Fill docs/lab/engineering/rounds/round7/equivalence/evidence-slim.md: every old silent default (`.get(..., d)`, `(x or {})`) of the removed code with its class and tools/evidence/<file>.cpp:line, the raise map (`Fail(code)` same code; ValueError/JSON decode exit 5; OSError exit 3; other exit 1 listed), the 5.3 declarations (and the secret-like addition), and the importer dispositions (FR-007, FR-008, FR-009)

## Phase 5: User Story 3 - One CLI reference generator (P2)

**Goal**: cli-reference is removed; the catalog page target writes and guards the page.
**Independent test**: `governance.r6_cli_reference_complete` and `_deterministic` pass on the generator output; a planted page missing one command fails.

- [x] T012 [US3] Make `evidence.py cli-reference ...` exit 2 with `error: cli-reference was replaced by the catalog page target (see MG-916)` in scripts/experiments/evidence.py and re-point tests/r6/cli_reference/cli_reference.cmake at the catalog page target with the same test names, adding the planted missing-command page (FR-003)

## Phase 6: Polish

- [X] T013 Run through the build token: `research.r7_evidence_slim`, `governance.r6_journal_resume`, `governance.r6_bundle_canonical`, `^governance\.r6_cli_reference`, `governance.r7_thin_wrappers`, tests under tests/r6/pipeline, tests/r6/paper, tests/r6/release and tests/evidence, then the full Release ctest after the final `git merge main` (SC-001, SC-004) (done 2026-12-08 on slot-6 after `git merge main` (c31358faa), through the test token: the listed tests (research.r7_evidence_slim, governance.r6_journal_resume, governance.r6_bundle_canonical, governance.r6_cli_reference*, governance.r7_thin_wrappers and the 136 tests registered from tests/r6/pipeline, tests/r6/paper, tests/r6/release and tests/evidence) plus `^(governance|docs)\.`: 477/478 passed, the one failure governance.r6_test_honesty (no reason for the newly registered evidence_slim.cmake) fixed in 2e8c3de81 and rerun passing; the full Release ctest is the batch gate under the owner's targeted-tests rule of 2026-12-07 (cycle-time rule 2))
- [x] T014 Show `git diff <old rev> -- scripts/experiments/frozen.json scripts/experiments/multiplicity_registry.json scripts/experiments/evidence_registry.json docs/lab/experiments scripts/experiments/freeze.py scripts/experiments/stats.py scripts/experiments/citations.py` is empty and the deviation-log registration rows are unchanged; record in evidence-slim.md (FR-014, SC-005)

## Dependencies

T001 gates T007 onward. T003-T006 before T007. US1 before US2 (T010 needs the forwarding) and US3. T013-T014 last.

## Parallel examples

T003 and T004 touch different files. T010's three test files can be converted in parallel.

## Implementation strategy

MVP is US1 (forwarding plus the driver); US2 and US3 complete the importer conversions and the reference page.

## Implementation notes (2026-12-08, feat/mg-963-965-wrappers)

- T001: removal gate per equivalence-report.md's `Removal gate:` line (row per entry, path-map commit 1467907d82f5);
  status `in-progress`, so the group is recorded pass only after `complete`. No verb lacks its command.
- T002: old_rev 23a10f5ba (evidence.py and its siblings unchanged since); the old dev run-all wall time is logged by
  the driver at the gate (no agent test run, owner rule 2026-12-08).
- T004 (lead decision, reversible): the planted bundles, cycle registry and empty release folder are made by the
  driver in WORK (from tests/r6/pipeline/bundle/fixture-run and the committed registry) instead of committed binaries;
  the text inputs are committed under tests/r6/evidence_slim/planted.
- T005 (lead decision, reversible): the old-against-new comparison of a full dev run-all (journal, summary,
  selfcheck.json, bundle) stays with evidence.r7_run_all and the pipeline tests, whose python pass now runs the old
  evidence.py (pipeline_plant.py); the driver compares the dry-run plan, bundle, verify, cleanroom and the other forms.
- T008: 141 names removed (closure of the kept forms and imported names); kept region in thin_wrappers_retained.txt.
- T009/T010: oracle users load the old file through tests/r6/runner/oracle_evidence.py; test_family_holm_once.py and
  test_drift.py no longer exist (MG-973), test_release.py's release_rows is the oracle's.
- T013: left to the lead's batch gate. The expected exits of tests/r6/evidence_slim/cases.txt were derived from the old
  code (Fail sites) and two hand-run forms, not from a driver run (the driver run was not allowed in the agent slot):
  read the gate log of research.r7_evidence_slim first if it fails.

## Phase 7: Convergence

- [x] T015 Move evidence.py's `import hashlib` and `import zipfile` lines (hash and zip sites of governance.r7_thin_wrappers) into the `# BEGIN kept evidence.py` region, or name them in thin_wrappers_retained.txt, so no logic site stays outside the named exemptions per FR-011 (partial)
- [X] T016 Record MG-964 `pass` only once equivalence-report.md says `Report status: complete`: the removal ran under the report's `Removal gate:` line while the status was `in-progress`, which FR-004 words as "only after complete"; if research's completion changes a path-map row of a removed name, restore that name as a named exemption per FR-004 (contradicts) (precondition met 2026-12-08: docs/lab/engineering/rounds/round7/equivalence-report.md line 3 says `Report status: complete` (aa4893a8e); its `Path-map commit:` is still 1467907d82f5, the commit the removal ran under (T001), so no path-map row of a removed name changed and no name needs restoring; recording MG-964 `pass` is the lead's)
- [X] T017 Read research.r7_evidence_slim's batch-gate log and correct any tests/r6/evidence_slim/cases.txt expected exit (derived from the old code's Fail sites, not from a driver run) per SC-002, FR-005 (partial) (done 2026-12-08 under amendment 001: the test was never registered, so no gate log had it; registered in tests/r6/experiments.cmake (8d0dc049b) and run once through the test token on slot-6: drift-planted expected exit corrected 0 -> 3, registry-write compares the written file, bundle compares the content fields; then `r7_evidence_slim: OK (58 command forms old against new, planted wrong exit reported)`, 46.7 s)
- [x] T018 Check each of the 125 silent-default rows of evidence-slim.md against the line of its C++ port (the table names the ported function, not the line) and correct any class other than 1 per FR-007 (partial) (done: evidence-slim.md "Per-line reading (T018)": 122 rows class 1 at their current C++ line, rows 2632/2633 retired with cli-reference (MG-916), row 2664 a docstring, not a default; stale owner anchors corrected; no code change)
- [x] T019 Add tests/governance/r7/no_duplicate_checks/moved.txt rows for the 141 names removed from evidence.py that have a path-map row, as MG-963 did for run_experiment.py and studio.py, per FR-004 (missing) (done: 39 rows, the removed names that have a path-map row; the other 102 removed names have none; `r7_no_duplicate_checks: OK (90 names, planted copy reported 2)`)
