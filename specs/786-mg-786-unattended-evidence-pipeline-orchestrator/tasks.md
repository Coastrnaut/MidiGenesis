# Tasks: Unattended evidence pipeline orchestrator (MG-786)

**Input**: spec.md, plan.md, data-model.md, contracts/evidence-cli.md, research.md, quickstart.md
**Tests**: required (preamble S5); each named test is written and seen failing before the code it guards.
Pre-built before MG-769: the pass run on the evidence build is Phase 8 (after MG-769).

## Phase 1: Setup

- [X] T001 Create tests/r6/pipeline/orchestrator/ with fixtures/entries.md (planted entries E81..E86 with `{Exx}` hash placeholders, Index Cost column) and fixtures/analyses/ (e81.py..e86.py, _common.py) calling the studio CLI `info`
- [X] T002 Create tests/r6/pipeline/orchestrator/pipeline_plant.py: planted root (reuses tests/r6/runner/plant.py with this fixtures folder), registry writer, helpers to run evidence.py and read JSON
- [X] T003 Create tests/r6/experiments.cmake (Round 6 experiment-pipeline ctest registrations) and include it from tests/governance/CMakeLists.txt

## Phase 2: Foundational

- [X] T004 Skeleton scripts/experiments/evidence.py: argument parsing for check | registry --write | run-all, R6-061 exit classes (0, 2, 3, 5), JSON output helpers, registry loading (exit 3 unreadable, exit 5 bad JSON/schema/cycle/unknown dependency)

## Phase 3: User Story 1 - registry lists every entry once (P1)

- [X] T005 [US1] Write tests/r6/pipeline/orchestrator/test_pipeline_plan.py (governance.r6_pipeline_plan): repository registry check `complete`; planted missing, duplicate, not-preregistered, cost-mismatch and `arms` registries -> `selfcheck_failed` naming the entry; stale entry_sha256 -> `entry_hash_mismatch`; registry regeneration equals the committed file; planted dry-run plan equals plan-golden.json and is byte-identical twice; exit 5 on a cycle, exit 3 on a missing registry, exit 2 on a bad option; seen failing
- [X] T006 [US1] Implement `check` and `registry --write` in scripts/experiments/evidence.py (Index rows, id-map R6->MG, `Studio steps (owning feature)` lines of docs/lab/round6/prompts.md, curated dependencies with reasons: E26 after all, E39 after every contrast entry, E63 after E57)
- [X] T007 [US1] Generate and commit scripts/experiments/evidence_registry.json (42 entries) with `registry --write`

## Phase 4: User Story 2 - deterministic dependency order (P1)

- [X] T008 [US2] Write tests/r6/pipeline/orchestrator/test_pipeline_order.py (governance.r6_pipeline_order): three-entry registry (E83 depends on E81, E82) runs E81, E82, E83 through the runner with `--dev-bin`, outcome `complete`, exit 0; shuffled registry gives the same plan; a failing entry (E84 analysis raises) gives `run_failed` with its dependant (E85) `blocked_by`, others still run; `--only E83` runs E81, E82, E83 only; `--jobs 5` exits 2; non-empty `--out` exits 3; run without binaries exits 2; the summary lists each entry's songs block (folder, index sha256, count) and plan/summary hold no home-directory path (FR-010, FR-012); seen failing
- [X] T009 [US2] Implement the plan (Kahn order with id-sorted ready set, decisions) and `run-all` execution (runner subprocess per entry, `--out <run>/E-NN`, status from runner exit and result outcome, songs block, summary.json, plan.json, run.log, run id `<short>-<n>`, `--jobs` waves up to 4) in scripts/experiments/evidence.py
- [X] T010 [US2] Write tests/r6/pipeline/orchestrator/plan-golden.json from the planted registry's dry-run plan

## Phase 5: User Story 3 - not offline is recorded, never attempted (P1)

- [X] T011 [US3] Write tests/r6/pipeline/orchestrator/test_pipeline_not_run.py (governance.r6_pipeline_not_run): planted entries with cost `paid` and `live-local` are `not_run` with `cost_class_<c>` reasons, their dependant `blocked_by`, no runner output folder or attempt exists for them, every entry has exactly one status, outcome `complete`; seen failing
- [X] T012 [US3] Implement cost-class decisions and the one-status-per-entry guarantee in scripts/experiments/evidence.py

## Phase 6: User Story 4 - reuse on exact manifest match (P2)

- [X] T013 [US4] Write tests/r6/pipeline/orchestrator/test_pipeline_reuse.py (governance.r6_pipeline_reuse): planted evidence-build record and bin root; a registered result committed for E81 is `reused` with matched key values and no new runner folder; a planted mismatch (scripts sha256) for E82 is re-run naming the field and the committed result stays byte-identical; `--rerun-all` re-runs both; dry-run plan states reuse decisions; seen failing
- [X] T014 [US4] Implement the reuse key comparison (ancestry rule for driving_commit) in scripts/experiments/evidence.py and the additive registered-mode `--out` in scripts/experiments/run_experiment.py

## Phase 7: Polish

- [X] T015 Add the evidence.py row to scripts/experiments/README.md
- [X] T016 Test-count check: `ctest --preset agent-ninja-release -N -R "^(governance\.r6_pipeline_plan|governance\.r6_pipeline_order|governance\.r6_pipeline_not_run|governance\.r6_pipeline_reuse)"` gives Total Tests: 4; run them; MG-666 runner tests stay green (`^governance\.r6_runner`)
- [X] T017 Write development evidence under .autonomy/evidence/MG-786/dev/ (command, exit code, log sha256, revision; never of record); checklists 0 unchecked

## Phase 8: After MG-769 (frozen-build run; not part of this pre-build)

- [ ] T018 On the evidence build: `run-all --dry-run` -> .autonomy/evidence/MG-786/pipeline-dry-run.json; core-release build and tests by the gate; final report

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 and US4 (US3 and US4 touch the same evidence.py, run sequentially) -> Polish
-> Phase 8 (after MG-769). Parallel: T001/T003 [P-able, different files]; test files T005/T008/T011/T013 are distinct.

## Implementation strategy

MVP is US1 + US2 (registry check and ordered runs); US3 and US4 complete the scope.

## Phase 9: Convergence

- [X] T019 Write the development evidence under .autonomy/evidence/MG-786/dev/ (ctest count check `-N` = 4, test log sha256, exit code, revision; never of record) per T016/T017 (partial)
