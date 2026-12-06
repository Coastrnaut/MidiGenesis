# Tasks: Paper v2 evidence pack assembly (MG-826, R6-090)

**Input**: spec.md, plan.md (D1-D7), data-model.md, contracts/release-cli.md, quickstart.md
**Tests**: named tests first: governance.r6_release_complete, governance.r6_release_verify, governance.r6_release_reuse
(`tests/r6/release/test_release.py <case> --midigenesis EXE --studio-core EXE`, planted pipeline root E81/E82 from
tests/r6/pipeline/orchestrator/pipeline_plant.py, never of record).

## Phase 1: Setup

- [x] T001 Create tests/r6/release/release.cmake registering governance.r6_release_{complete,verify,reuse} (LABELS governance, TIMEOUT 900, PASS_REGULAR_EXPRESSION "r6_release_<case>: OK", the slot binaries as arguments) and include it from tests/r6/experiments.cmake after cli_reference.cmake
- [x] T002 Create tests/r6/release/test_release.py with the case dispatcher, Checks and a planted root helper (run-all once with --bin-root on the planted evidence build, commit the results as of record, planted inventory and table spec, as in tests/r6/pipeline/reproduce/test_reproduce.py)

## Phase 2: Foundational

- [x] T003 Add the `release` dispatch and argument parsing (`assemble`, `check`; exactly one of --bin-root, --dev-bin, --run; --reproduce-build, --manuscript, --root, --out, --release, --bundle, --registry) to scripts/experiments/evidence.py, exit 2 on usage errors, and a step helper that calls an existing `*_main` in-process and captures its JSON summary and exit code

## Phase 3: User Story 1 - One command assembles a complete evidence pack (P1)

**Independent test**: governance.r6_release_complete

- [x] T004 [US1] Write case `complete` in tests/r6/release/test_release.py: assemble with --run from the planted run; every registry entry exactly once with id, weight, family, p_raw, adjusted_p, round_adjusted_p, outcome, result, reason; README links claim-table.md, the reproduce command and cli.md; docs/lab/paper/ unchanged; an entry removed from the manifest -> check `incomplete` naming it; not_run family member counted with p = 1 and named in holm.families; outcome `run_failed` for a run without a bundle; exit 2 with two run sources; `of_record` false for --run (FR-011); evidence.py imports no network module (FR-010, AST check)
- [x] T005 [US1] Implement `release_assemble` in scripts/experiments/evidence.py: run-all with reuse for --bin-root/--dev-bin into out/r6-release/<UTC stamp>/pipeline, or take --run; `run_failed` (exit 0, no manifest) when no bundle.zip; then verify, claims holm, claims table, tables, lineage write (tables/ -> lineage/), reproduce (D2), cli-reference write (midigenesis_ws from the bin root, else none), drift-check (drift.json), citations.py as a child process (citations.json), each step recorded with exit code and outcome
- [x] T006 [US1] Implement the release manifest (schema midigenesis.r6.release_manifest.v1: of_record, evidence, run, bundle, selfcheck, entries, holm, steps, reproduce, e26, drift, citations, outputs) and README.md (links, source commit, content root, of_record) in scripts/experiments/evidence.py; entry rows "exactly one per registry entry, registry order"; adjusted p "null for entries without a contrast family" (D5)

## Phase 4: User Story 2 - The release verifies (P1)

**Independent test**: governance.r6_release_verify

- [x] T007 [US2] Write case `verify` in tests/r6/release/test_release.py: intact release -> `verified`; one changed bundle byte -> `hash_mismatch`; a manifest content root changed -> `hash_mismatch`; selfcheck outcome fail -> `selfcheck_failed`; claim-table.json with a reason flipped to newly backed -> `claim_status_mismatch` naming it; family-table adjusted p changed -> `holm_mismatch`; drift present -> still `verified` with the drift finding; a manifest reproduce outcome `differs` -> `reproduce_differs`; check exits 0 for every verdict and 3 without a manifest
- [x] T008 [US2] Implement `release_check` in scripts/experiments/evidence.py with the six defect codes of D7 and findings (drift, citations, claim statuses)

## Phase 5: User Story 3 - Reuse only on the full reuse key (P1)

**Independent test**: governance.r6_release_reuse

- [x] T009 [US3] Write case `reuse` in tests/r6/release/test_release.py: committed results of record; one manifest with a different binary sha256 -> `reused`; source commit, a non-ancestor driving commit, scripts sha256 and runner version each changed -> `re-run` with the field named in the reason; assemble with --bin-root and check the manifest rows
- [x] T010 [US3] Map run-all summary statuses to the manifest row `result` (`reused`, `re-run`, `not_run`) with the reuse reason in scripts/experiments/evidence.py

## Phase 6: Polish

- [x] T011 [P] Add the release command to the evidence.py docstring and one row to scripts/experiments/README.md
- [ ] T012 Build and run the three named tests through the build token; count check gives Total Tests: 3
- [ ] T013 Full Release ctest after the final merge of main (group branch)

## Phase 7: Release of record (HELD: MG-769 and every predecessor, E26 last)

Divergence note (2026-12-06): pre-built on planted roots only. T014-T015 need the R6-230 evidence build (MG-769) and a
committed result for every predecessor entry, E26 last; they run once, then the lead records the feature.

- [ ] T014 Run `evidence.py release assemble --bin-root <main>/out/r6-evidence/<commit>` on the evidence build and commit evidence-release/ (release-manifest.json, README.md and the step outputs)
- [ ] T015 Run `evidence.py release check`, copy the report to .autonomy/evidence/MG-826/release-selfcheck.json (not committed) and report the findings to the research lead

## Dependencies

T001-T003 before every story; US1 (T005-T006) before US2 (T008 reads the manifest) and US3 (T010 extends rows);
T012-T013 after T001-T011; Phase 7 held.

## Parallel examples

T011 alongside T007-T010 (different files). Test cases T004, T007, T009 are in one file: sequential.

## Implementation strategy

MVP = US1 (assemble + manifest + README). Then US2 (check) and US3 (reuse rows). The release of record is a separate,
held step.

## Phase 8: Convergence

- [ ] T016 Assert in the reuse case of tests/r6/release/test_release.py that a --bin-root assembly on the planted evidence build is `of_record` true and that the re-run E82 result files in results/ equal the run folder's per FR-011 (partial)
- [ ] T017 Replace the root path with `<root>` in the step error lines recorded in release-manifest.json (scripts/experiments/evidence.py) per FR-008 (partial)
