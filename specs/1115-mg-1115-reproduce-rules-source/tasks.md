# Tasks: MG-1115 Reproduce rules source (F43-D1)

**Input**: specs/1115-mg-1115-reproduce-rules-source/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: after the experiments end; MG-1099 and MG-1113 recorded.

## Phase 1: Setup

- [X] T001 On the base commit run `evidence.r7_reproduce_tracks` on the dev fixtures and record `rules.sha256` as a constant in tests/r6/r7/repro_harness.cpp; note the last commit that changed docs/lab/paper/v2/reproduction-rules.md (the pin commit) _[pin 01c45bfe0c:docs/lab/paper/v2/reproduction-rules.md, sha256 5291a33c...; harness constant kRulesSha; evidence.r7_reproduce_tracks passed 2026-12-22]_

## Phase 2: Foundational

- [x] T002 Tests first: in tests/r6/r7/repro_harness.cpp (`--tracks`) add cases: `--rules-file` with the pinned bytes passes and reports `rules: { path, commit, sha256 }` under schema `midigenesis.r7.reproduce_track.v2`; mismatched bytes fail with exit `kExitValidation` and code `evidence.validation.rules_pin`; working-tree rules file absent passes; absent commit object fails with the same code; sha256 equals the T001 constant
- [x] T003 [P] Tests first: add `governance.r8_reproduce_rules_readers` (C++ `mg_repo_check reproduce-rules-readers`; reader rows `{ file, line, kind: "open" | "cite" }`, any `open` fails; `out/r6-holdout` pruned and holdout-named paths dropped) with a planted `open` case

## Phase 3: User Story 1 - Same rules hash (P1)

- [x] T004 [US1] In tools/evidence/reproduce_track.h add `kReproductionRulesCommit` (40 lowercase hex) and `kReproductionRulesSha256` (64 lowercase hex) beside `kReproductionRules`; set `kReproduceTrackSchema` to `midigenesis.r7.reproduce_track.v2`
- [x] T005 [US1] In tools/evidence/reproduce_track.cpp read the rules bytes from `--rules-file FILE` or `git -C <root> show <commit>:<path>`, verify sha256, write `rules.commit`; never fall back to the working-tree file
- [X] T006 [US1] Run `evidence.r7_reproduce` and `evidence.r7_reproduce_tracks` -> pass _[passed 2026-12-22, slot-1]_

## Phase 4: User Story 2 - No working-tree read (P1)

- [X] T007 [US2] Implement tools/repo_check/checks/reproduce_rules_readers.cpp and register it; run `governance.r8_reproduce_rules_readers` -> pass (0 open rows; cite-only list matches the spec's Context list) _[passed 2026-12-22: 2 pins, 0 defects; selftest OK]_

## Phase 5: User Story 3 - Cite-only readers (P2)

- [X] T008 [US3] Leave frozen and pinned files (tests/fixtures/pins-manifest.json, tests/fixtures/runtime-pins/**) byte-unchanged; run `docs.track_b_runbook` -> pass; note for research that the runbook link changes with its merge _[docs.r7_track_b_runbook passed 2026-12-22; no pinned or frozen file changed]_

## Phase 6: Polish

- [X] T009 Targeted tests: feature tests, `^(governance|docs)\.`, tests/evidence and tests/repo_check suites; tell research the file may now merge into topic 3 _[feature tests and evidence.reproduce_labels passed 2026-12-22; ^(governance|docs) not run by agents (owner decision 96, the gate runs the product guards); research note in the hand-back]_

## Dependencies

T001 -> T002, T003 -> US1 (T004-T006) -> US2 (T007) -> US3 (T008) -> T009. T002 and T003 run in parallel.

## Implementation strategy

MVP: US1 (pinned read with the same hash); US2 adds the guard; US3 confirms cite-only readers.

## Second reader fix (2026-12-12)

- `mg_evidence reproduce label` accepts track documents v1 and v2, and the JSON schema describes both, because old
  documents stay valid. New planted cases of evidence.reproduce_labels: `track-v2` and `track-unknown-schema` (refused,
  exit 7). Written, not run.

## Phase 7: Convergence

- [X] T010 Register `governance.r8_reproduce_rules_readers` and `governance.r8_reproduce_rules_readers_selftest` again (tests/repo_check/batches/mg-1115.cmake; the check code tools/repo_check/checks/reproduce_rules_readers.cpp is still built, its registration was retired by Phase 2 D3 cf1b87619f while the feature was pending) per SC-003, US2/AC1 (missing) _[tests/repo_check/batches/mg-1115.cmake; both names added to MG_GATE_GOVERNANCE in tests/gate_scope.cmake]_
- [X] T011 Register the Track B runbook check again as `docs.r7_track_b_runbook` (tests/governance/portability/track_b_runbook_test.cmake is still present, its registration was retired by cf1b87619f) per SC-004, US3/AC2 (missing) _[registered in tests/repo_check/batches/mg-1115.cmake; name added to MG_GATE_DOCS]_
